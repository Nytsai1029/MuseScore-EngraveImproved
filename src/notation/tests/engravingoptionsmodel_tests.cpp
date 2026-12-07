/*
 * SPDX-License-Identifier: GPL-3.0-only
 * MuseScore-CLA-applies
 *
 * MuseScore
 * Music Composition & Notation
 *
 * Copyright (C) 2026 MuseScore Limited and others
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License version 3 as
 * published by the Free Software Foundation.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program.  If not, see <https://www.gnu.org/licenses/>.
 */

#include <gtest/gtest.h>
#include <gmock/gmock.h>

#include <algorithm>
#include <map>
#include <memory>

#include <QQmlContext>
#include <QQmlEngine>
#include <QTemporaryDir>

#include "modularity/ioc.h"

#include "engraving/compat/scoreaccess.h"
#include "engraving/dom/masterscore.h"
#include "engraving/style/defaultstyle.h"
#include "engraving/style/textstyle.h"

#include "notation/view/engravingoptions/engravingoptionsmodel.h"
#include "notation/view/styledialog/styleitem.h"

#include "mocks/globalcontextmock.h"
#include "mocks/notationelementsmock.h"
#include "mocks/notationmock.h"
#include "mocks/notationstylemock.h"
#include "mocks/notationundostackmock.h"

using namespace mu;
using namespace mu::notation;
using namespace mu::engraving;
using namespace muse;

using ::testing::_;
using ::testing::ElementsAre;
using ::testing::NiceMock;
using ::testing::Return;

namespace {
//! NOTE A model, as QML makes it: an object of an engine, which is where it gets the injected services from
class ModelInEngine
{
public:
    ModelInEngine()
        : m_context(&m_engine), m_model(new EngravingOptionsModel())
    {
        QQmlEngine::setContextForObject(m_model, &m_context);
        QQmlEngine::setObjectOwnership(m_model, QQmlEngine::CppOwnership);
    }

    ~ModelInEngine() { delete m_model; }

    EngravingOptionsModel* get() const { return m_model; }

    void destroy()
    {
        delete m_model;
        m_model = nullptr;
    }

private:
    QQmlEngine m_engine;
    QQmlContext m_context;
    EngravingOptionsModel* m_model = nullptr;
};
}

class Notation_EngravingOptionsModelTests : public ::testing::Test, public async::Asyncable
{
protected:
    void SetUp() override
    {
        m_globalContext = std::make_shared<NiceMock<context::GlobalContextMock> >();
        m_notation = std::make_shared<NiceMock<NotationMock> >();
        m_style = std::make_shared<NiceMock<NotationStyleMock> >();
        m_undoStack = std::make_shared<NiceMock<NotationUndoStackMock> >();

        modularity::globalIoc()->registerExport<context::IGlobalContext>("utests", m_globalContext);

        ON_CALL(*m_globalContext, currentNotation()).WillByDefault(Return(m_notation));
        ON_CALL(*m_notation, style()).WillByDefault(Return(m_style));
        ON_CALL(*m_notation, undoStack()).WillByDefault(Return(m_undoStack));

        ON_CALL(*m_style, styleChanged()).WillByDefault(Return(m_styleChanged));
        ON_CALL(*m_style, defaultStyleValue(_)).WillByDefault([](const StyleId& id) {
            return DefaultStyle::defaultStyle().styleV(id);
        });
        ON_CALL(*m_style, styleValue(_)).WillByDefault([this](const StyleId& id) {
            auto found = m_values.find(id);
            return found != m_values.end() ? found->second : DefaultStyle::defaultStyle().styleV(id);
        });
        ON_CALL(*m_style, setStyleValue(_, _)).WillByDefault([this](const StyleId& id, const PropertyValue& value) {
            m_written.emplace_back(id, value);
        });
    }

    void TearDown() override
    {
        m_styleChanged.resetOnNotify(this);
        modularity::globalIoc()->unregister<context::IGlobalContext>("utests");
    }

    std::shared_ptr<NiceMock<context::GlobalContextMock> > m_globalContext;
    std::shared_ptr<NiceMock<NotationMock> > m_notation;
    std::shared_ptr<NiceMock<NotationStyleMock> > m_style;
    std::shared_ptr<NiceMock<NotationUndoStackMock> > m_undoStack;

    async::Notification m_styleChanged;
    std::map<StyleId, PropertyValue> m_values;
    std::vector<std::pair<StyleId, PropertyValue> > m_written;
};

/**
 * @TEST_CASE sessionIsOneUndoStep
 * @details A session prepares the changes once and commits them once when it is accepted, and is over then
 */
TEST_F(Notation_EngravingOptionsModelTests, sessionIsOneUndoStep)
{
    // [GIVEN] A loaded model
    ModelInEngine holder;
    EngravingOptionsModel* model = holder.get();

    int notified = 0;
    m_styleChanged.onNotify(this, [&notified]() { ++notified; });

    EXPECT_CALL(*m_undoStack, prepareChanges(_)).Times(1);
    EXPECT_CALL(*m_undoStack, commitChanges()).Times(1);
    EXPECT_CALL(*m_undoStack, rollbackChanges()).Times(0);

    model->load();
    ASSERT_TRUE(model->isLoaded());

    // [WHEN] Accepted
    model->accept();

    // [THEN] Over, and the style was told
    EXPECT_FALSE(model->isLoaded());
    EXPECT_EQ(notified, 1);

    // [THEN] Nothing happens the second time, or when the other end is called
    model->accept();
    model->reject();
    EXPECT_EQ(notified, 1);

    holder.destroy();
}

/**
 * @TEST_CASE rejectAndDestructionRollBack
 * @details What is not accepted is taken back
 */
TEST_F(Notation_EngravingOptionsModelTests, rejectAndDestructionRollBack)
{
    {
        ModelInEngine holder;

        EXPECT_CALL(*m_undoStack, prepareChanges(_)).Times(1);
        EXPECT_CALL(*m_undoStack, rollbackChanges()).Times(1);
        EXPECT_CALL(*m_undoStack, commitChanges()).Times(0);

        holder.get()->load();
        holder.get()->reject();
        EXPECT_FALSE(holder.get()->isLoaded());

        holder.get()->reject();
    }

    ::testing::Mock::VerifyAndClearExpectations(m_undoStack.get());

    {
        ModelInEngine holder;

        EXPECT_CALL(*m_undoStack, prepareChanges(_)).Times(1);
        EXPECT_CALL(*m_undoStack, rollbackChanges()).Times(1);
        EXPECT_CALL(*m_undoStack, commitChanges()).Times(0);

        holder.get()->load();
        ASSERT_TRUE(holder.get()->isLoaded());

        holder.destroy();
    }

    ::testing::Mock::VerifyAndClearExpectations(m_undoStack.get());
}

/**
 * @TEST_CASE itemReadsAndWritesByName
 * @details A style value is reached by its name: a distance is a plain number, a write goes to the style
 */
TEST_F(Notation_EngravingOptionsModelTests, itemReadsAndWritesByName)
{
    ModelInEngine holder;
    EngravingOptionsModel* model = holder.get();
    model->load();
    ASSERT_TRUE(model->isLoaded());

    // [THEN] The value of a distance is a number of staff spaces
    StyleItem* item = model->item("minNoteDistance");
    ASSERT_TRUE(item);
    EXPECT_EQ(item->value().typeId(), QMetaType::Double);
    EXPECT_DOUBLE_EQ(item->value().toDouble(), DefaultStyle::defaultStyle().styleS(Sid::minNoteDistance).val());
    EXPECT_DOUBLE_EQ(item->defaultValue().toDouble(), DefaultStyle::defaultStyle().styleS(Sid::minNoteDistance).val());

    // [THEN] The same item the second time
    EXPECT_EQ(model->item("minNoteDistance"), item);

    // [WHEN] The value is set
    EXPECT_CALL(*m_style, setStyleValue(Sid::minNoteDistance, _)).Times(1);
    item->modifyValue(0.75);

    // [THEN] The style got a distance of that many staff spaces
    ASSERT_EQ(m_written.size(), 1u);
    EXPECT_EQ(m_written.front().first, Sid::minNoteDistance);
    EXPECT_EQ(m_written.front().second.value<Spatium>().val(), 0.75);

    // [THEN] An alignment is the text of the score file, horizontal then vertical, and is written back as one
    StyleItem* align = model->item("ottavaTextAlignBelow");
    ASSERT_TRUE(align);
    EXPECT_EQ(align->value().toString(), QString("left,baseline"));
    EXPECT_CALL(*m_style, setStyleValue(Sid::ottavaTextAlignBelow, _)).Times(1);
    align->modifyValue(QString("center,top"));
    ASSERT_EQ(m_written.size(), 2u);
    EXPECT_EQ(m_written.back().second.value<Align>(), Align(AlignH::HCENTER, AlignV::TOP));

    // [THEN] A name which is not a style value gives nothing
    EXPECT_EQ(model->item("noSuchStyleValue"), nullptr);
    EXPECT_FALSE(model->contains("noSuchStyleValue"));
    EXPECT_TRUE(model->contains("minNoteDistance"));

    holder.destroy();
}

/**
 * @TEST_CASE valueKinds
 * @details What a control is chosen by
 */
TEST_F(Notation_EngravingOptionsModelTests, valueKinds)
{
    ModelInEngine holder;
    EngravingOptionsModel* model = holder.get();

    // [THEN] Nothing is known before the session
    EXPECT_EQ(model->valueKind("minNoteDistance"), QString());

    model->load();
    ASSERT_TRUE(model->isLoaded());

    EXPECT_EQ(model->valueKind("minNoteDistance"), QString("spatium"));
    EXPECT_EQ(model->valueKind("measureSpacing"), QString("real"));
    EXPECT_EQ(model->valueKind("lyricsMaxDashCount"), QString("int"));
    EXPECT_EQ(model->valueKind("showHeader"), QString("bool"));
    EXPECT_EQ(model->valueKind("musicalSymbolFont"), QString("string"));
    EXPECT_EQ(model->valueKind("lyricsPosAbove"), QString("point"));
    EXPECT_EQ(model->valueKind("timeSigNormalScale"), QString("size"));
    EXPECT_EQ(model->valueKind("hairpinColor"), QString("color"));
    EXPECT_EQ(model->valueKind("ottavaTextAlignBelow"), QString("align"));
    EXPECT_EQ(model->valueKind("noSuchStyleValue"), QString());

    EXPECT_TRUE(model->isInStaffSpaces("minNoteDistance"));
    EXPECT_FALSE(model->isInStaffSpaces("measureSpacing"));

    holder.destroy();
}

/**
 * @TEST_CASE musicFontTakesDynamicsFontAlong
 * @details A new font of the musical symbols is the font of the dynamics, unless the dynamics have their own
 */
TEST_F(Notation_EngravingOptionsModelTests, musicFontTakesDynamicsFontAlong)
{
    ModelInEngine holder;
    EngravingOptionsModel* model = holder.get();
    model->load();
    ASSERT_TRUE(model->isLoaded());

    // [GIVEN] The values which the font recommends are not asked for
    model->setLoadsFontDefaults(false);

    StyleItem* item = model->item("musicalSymbolFont");
    ASSERT_TRUE(item);

    // [WHEN] The dynamics follow the font
    m_values[Sid::dynamicsOverrideFont] = false;
    item->modifyValue(QString("Bravura"));

    // [THEN] The font of the dynamics changes with it, and nothing else is written
    ASSERT_EQ(m_written.size(), 2u);
    EXPECT_EQ(m_written.at(0).first, Sid::dynamicsFont);
    EXPECT_EQ(m_written.at(0).second.value<String>(), String(u"Bravura"));
    EXPECT_EQ(m_written.at(1).first, Sid::musicalSymbolFont);
    EXPECT_EQ(m_written.at(1).second.value<String>(), String(u"Bravura"));

    // [WHEN] The dynamics have a font of their own
    m_written.clear();
    m_values[Sid::dynamicsOverrideFont] = true;
    item->modifyValue(QString("Petaluma"));

    // [THEN] Only the font of the symbols is written
    ASSERT_EQ(m_written.size(), 1u);
    EXPECT_EQ(m_written.front().first, Sid::musicalSymbolFont);
    EXPECT_EQ(m_written.front().second.value<String>(), String(u"Petaluma"));

    holder.destroy();
}

/**
 * @TEST_CASE textStylesAreAListOfChoices
 * @details The list of the text styles, for the text style of measure numbers and of their ranges: every text style
 *          by its name, with its number as the value
 */
TEST_F(Notation_EngravingOptionsModelTests, textStylesAreAListOfChoices)
{
    ModelInEngine holder;
    EngravingOptionsModel* model = holder.get();
    model->load();
    ASSERT_TRUE(model->isLoaded());

    const QVariantList choices = model->choices("textStyles");
    ASSERT_EQ(choices.size(), static_cast<int>(allTextStyles().size()));

    bool hasMeasureNumber = false;
    for (const QVariant& choice : choices) {
        const QVariantMap map = choice.toMap();
        EXPECT_FALSE(map.value("title").toString().isEmpty());
        hasMeasureNumber = hasMeasureNumber
                           || map.value("value").toInt() == static_cast<int>(TextStyleType::MEASURE_NUMBER);
    }
    EXPECT_TRUE(hasMeasureNumber);

    holder.destroy();
}

/**
 * @TEST_CASE oldStyleMultiMeasureRestsTakeTheWholeRestAlong
 * @details Switching old-style multimeasure rests on makes a single empty measure a whole rest, which is the only
 *          form an old-style rest of one measure has; switching them off changes nothing else
 */
TEST_F(Notation_EngravingOptionsModelTests, oldStyleMultiMeasureRestsTakeTheWholeRestAlong)
{
    ModelInEngine holder;
    EngravingOptionsModel* model = holder.get();
    model->load();
    ASSERT_TRUE(model->isLoaded());

    StyleItem* item = model->item("oldStyleMultiMeasureRests");
    ASSERT_TRUE(item);

    // [GIVEN] A single empty measure is an H-bar
    m_values[Sid::singleMeasureMMRestUseNormalRest] = false;

    // [WHEN] Old-style rests are switched on
    item->modifyValue(true);

    // [THEN] The old style is written, then the single measure becomes a whole rest
    ASSERT_EQ(m_written.size(), 2u);
    EXPECT_EQ(m_written.at(0).first, Sid::oldStyleMultiMeasureRests);
    EXPECT_TRUE(m_written.at(0).second.toBool());
    EXPECT_EQ(m_written.at(1).first, Sid::singleMeasureMMRestUseNormalRest);
    EXPECT_TRUE(m_written.at(1).second.toBool());

    // [WHEN] They are switched off again
    m_written.clear();
    item->modifyValue(false);

    // [THEN] Only the old style is written
    ASSERT_EQ(m_written.size(), 1u);
    EXPECT_EQ(m_written.front().first, Sid::oldStyleMultiMeasureRests);

    holder.destroy();
}

/**
 * @TEST_CASE chordSymbolPresetTakesItsFileAlong
 * @details A preset of the chord symbols is written, then its description file, so that the chord list is read
 *          again with the new preset; the legacy preset keeps the bass note on the line; a custom file is chosen by
 *          itself, so the custom preset writes nothing else; a reset of the preset brings the default file back
 */
TEST_F(Notation_EngravingOptionsModelTests, chordSymbolPresetTakesItsFileAlong)
{
    ModelInEngine holder;
    EngravingOptionsModel* model = holder.get();
    model->load();
    ASSERT_TRUE(model->isLoaded());

    StyleItem* item = model->item("chordStyle");
    ASSERT_TRUE(item);

    // [WHEN] The jazz preset is chosen
    item->modifyValue(static_cast<int>(ChordStylePreset::JAZZ));

    // [THEN] The preset, then the jazz file
    ASSERT_EQ(m_written.size(), 2u);
    EXPECT_EQ(m_written.at(0).first, Sid::chordStyle);
    EXPECT_EQ(m_written.at(0).second.value<ChordStylePreset>(), ChordStylePreset::JAZZ);
    EXPECT_EQ(m_written.at(1).first, Sid::chordDescriptionFile);
    EXPECT_EQ(m_written.at(1).second.value<String>(), String(u"chords_jazz.xml"));

    // [WHEN] The legacy preset is chosen
    m_written.clear();
    item->modifyValue(static_cast<int>(ChordStylePreset::LEGACY));

    // [THEN] Its file, and the bass note on the line
    ASSERT_EQ(m_written.size(), 3u);
    EXPECT_EQ(m_written.at(1).second.value<String>(), String(u"chords_legacy.xml"));
    EXPECT_EQ(m_written.at(2).first, Sid::chordBassNoteStagger);
    EXPECT_FALSE(m_written.at(2).second.toBool());

    // [WHEN] The custom preset is chosen
    m_written.clear();
    item->modifyValue(static_cast<int>(ChordStylePreset::CUSTOM));

    // [THEN] Only the preset
    ASSERT_EQ(m_written.size(), 1u);
    EXPECT_EQ(m_written.front().first, Sid::chordStyle);

    // [WHEN] The preset is reset
    m_written.clear();
    model->resetValues({ "chordStyle" });

    // [THEN] The file of the default preset comes back with it
    ASSERT_EQ(m_written.size(), 1u);
    EXPECT_EQ(m_written.front().first, Sid::chordDescriptionFile);
    EXPECT_EQ(m_written.front().second.value<String>(), String(u"chords_std.xml"));

    holder.destroy();
}

/**
 * @TEST_CASE textStylesAndTheirValues
 * @details The text styles which can be edited are listed with the codes by which they are asked for from outside
 *          and their names (a user style by the name the score gives it); the values of a style are given by name
 */
TEST_F(Notation_EngravingOptionsModelTests, textStylesAndTheirValues)
{
    ModelInEngine holder;
    EngravingOptionsModel* model = holder.get();
    m_values[Sid::user2Name] = String(u"Comments");
    model->load();
    ASSERT_TRUE(model->isLoaded());

    const QVariantList styles = model->textStyles();
    ASSERT_EQ(styles.size(), static_cast<qsizetype>(editableTextStyles().size()));

    const auto styleWithCode = [&styles](const QString& code) {
        for (const QVariant& style : styles) {
            if (style.toMap().value("code").toString() == code) {
                return style.toMap();
            }
        }
        return QVariantMap();
    };

    const QVariantMap staff = styleWithCode("staff");
    EXPECT_EQ(staff.value("type").toInt(), static_cast<int>(TextStyleType::STAFF));
    EXPECT_EQ(staff.value("name").toString(), QString("Staff"));
    EXPECT_TRUE(staff.value("nameSid").toString().isEmpty());

    EXPECT_EQ(styleWithCode("lyrics-odd-lines").value("type").toInt(), static_cast<int>(TextStyleType::LYRICS_ODD));
    EXPECT_EQ(styleWithCode("user1").value("name").toString(), QString("User-1"));
    EXPECT_EQ(styleWithCode("user2").value("name").toString(), QString("Comments"));
    EXPECT_EQ(styleWithCode("user2").value("nameSid").toString(), QString("user2Name"));

    const QVariantList properties = model->textStyleProperties(static_cast<int>(TextStyleType::STAFF));
    QStringList pairs;
    for (const QVariant& property : properties) {
        pairs << property.toMap().value("property").toString() + "=" + property.toMap().value("sid").toString();
    }
    EXPECT_TRUE(pairs.contains("fontFace=staffTextFontFace"));
    EXPECT_TRUE(pairs.contains("frameType=staffTextFrameType"));
    EXPECT_TRUE(pairs.contains("offset=staffTextPosAbove"));
    EXPECT_FALSE(pairs.join(' ').contains("musicalSymbolsScale"));

    const QVariantList tuplet = model->textStyleProperties(static_cast<int>(TextStyleType::TUPLET));
    EXPECT_TRUE(std::any_of(tuplet.cbegin(), tuplet.cend(), [](const QVariant& property) {
        return property.toMap().value("sid").toString() == "tupletMusicalSymbolsScale";
    }));

    holder.destroy();
}

/**
 * @TEST_CASE countsAndResetsByName
 * @details The values which differ from their defaults are counted, names of no value are left out
 */
TEST_F(Notation_EngravingOptionsModelTests, countsAndResetsByName)
{
    ModelInEngine holder;
    EngravingOptionsModel* model = holder.get();

    // [THEN] Nothing counts before the session
    EXPECT_EQ(model->modifiedCount({ "minNoteDistance" }), 0);

    model->load();
    ASSERT_TRUE(model->isLoaded());

    const QStringList names { "minNoteDistance", "noSuchStyleValue", "showHeader", "measureSpacing" };
    EXPECT_EQ(model->modifiedCount(names), 0);

    // [WHEN] Two of them are changed
    m_values[Sid::minNoteDistance] = Spatium(1.25);
    m_values[Sid::showHeader] = !DefaultStyle::defaultStyle().styleB(Sid::showHeader);

    // [THEN] Both are counted
    EXPECT_EQ(model->modifiedCount(names), 2);
    EXPECT_EQ(model->modifiedCount({ "noSuchStyleValue" }), 0);

    // [THEN] Exactly the known ones are reset
    EXPECT_CALL(*m_style, resetStyleValues(ElementsAre(Sid::minNoteDistance, Sid::showHeader, Sid::measureSpacing))).Times(1);
    model->resetValues(names);

    holder.destroy();
}

/**
 * @TEST_CASE metaTagsListTheScores
 * @details The tags of the score are listed, the master's first for an excerpt, "-" for an empty value
 */
TEST_F(Notation_EngravingOptionsModelTests, metaTagsListTheScores)
{
    ModelInEngine holder;
    EngravingOptionsModel* model = holder.get();

    // [THEN] No notation: nothing
    EXPECT_TRUE(model->metaTags().isEmpty());

    auto elements = std::make_shared<NiceMock<NotationElementsMock> >();
    ON_CALL(*m_notation, elements()).WillByDefault(Return(elements));

    // [GIVEN] A master score with tags, one of them empty
    std::unique_ptr<engraving::MasterScore> master(engraving::compat::ScoreAccess::createMasterScore(nullptr));
    ASSERT_TRUE(master);
    master->setMetaTags({ { u"workTitle", u"The Piece" }, { u"source", u"" } });
    ON_CALL(*elements, msScore()).WillByDefault(Return(master.get()));

    // [THEN] Its tags only, "-" for the empty one (the map keeps them by name)
    QVariantList tags = model->metaTags();
    ASSERT_EQ(tags.size(), 2);
    EXPECT_EQ(tags.at(0).toMap().value("tag").toString(), QString("source"));
    EXPECT_EQ(tags.at(0).toMap().value("value").toString(), QString("-"));
    EXPECT_EQ(tags.at(1).toMap().value("tag").toString(), QString("workTitle"));
    EXPECT_EQ(tags.at(1).toMap().value("value").toString(), QString("The Piece"));

    // [GIVEN] An excerpt with a tag of its own
    std::unique_ptr<engraving::Score> excerpt(master->createScore());
    excerpt->setMetaTags({ { u"arranger", u"Me" } });
    ON_CALL(*elements, msScore()).WillByDefault(Return(excerpt.get()));

    // [THEN] The tags of the master first, then its own
    tags = model->metaTags();
    ASSERT_EQ(tags.size(), 3);
    EXPECT_EQ(tags.at(0).toMap().value("tag").toString(), QString("source"));
    EXPECT_EQ(tags.at(1).toMap().value("tag").toString(), QString("workTitle"));
    EXPECT_EQ(tags.at(2).toMap().value("tag").toString(), QString("arranger"));
    EXPECT_EQ(tags.at(2).toMap().value("value").toString(), QString("Me"));

    holder.destroy();
}

/**
 * @TEST_CASE styleChangeRefreshesItems
 * @details What changes the style outside the dialog (the undo of a step, a reset) shows in the items
 */
TEST_F(Notation_EngravingOptionsModelTests, styleChangeRefreshesItems)
{
    ModelInEngine holder;
    EngravingOptionsModel* model = holder.get();
    model->load();
    ASSERT_TRUE(model->isLoaded());

    StyleItem* distance = model->item("minNoteDistance");
    StyleItem* header = model->item("showHeader");
    ASSERT_TRUE(distance);
    ASSERT_TRUE(header);

    const int revision = model->revision();
    EXPECT_TRUE(distance->isDefault());

    // [WHEN] The style changes
    m_values[Sid::minNoteDistance] = Spatium(1.5);
    m_values[Sid::showHeader] = false;
    m_styleChanged.notify();

    // [THEN] The items which exist have the new values
    EXPECT_DOUBLE_EQ(distance->value().toDouble(), 1.5);
    EXPECT_FALSE(distance->isDefault());
    EXPECT_EQ(header->value().toBool(), false);
    EXPECT_GT(model->revision(), revision);

    EXPECT_EQ(model->item("minNoteDistance"), distance);

    holder.destroy();
}

/**
 * @TEST_CASE textStyleSidsAndResettableModifiedCount
 * @details textStyleSids covers every editable text style; textStyles reports per-style modifiedCount;
 *          resettableModifiedCount ignores values kept by resetAllValues (such as concertPitch) and counts
 *          changes anywhere in the style including text styles
 */
TEST_F(Notation_EngravingOptionsModelTests, textStyleSidsAndResettableModifiedCount)
{
    ModelInEngine holder;
    EngravingOptionsModel* model = holder.get();

    const QStringList textSids = model->textStyleSids();
    EXPECT_GT(textSids.size(), 100);
    EXPECT_TRUE(textSids.contains("titleFontSize"));
    EXPECT_TRUE(textSids.contains("user1Name"));
    EXPECT_TRUE(textSids.contains("tupletUseSymbols"));
    EXPECT_FALSE(textSids.contains("dummyMusicalSymbolsScale"));
    EXPECT_FALSE(textSids.contains("pageWidth"));

    EXPECT_EQ(model->resettableModifiedCount(), 0);

    model->load();
    ASSERT_TRUE(model->isLoaded());
    EXPECT_EQ(model->resettableModifiedCount(), 0);

    // [WHEN] Only pageWidth changes (e.g. A4 score): uninitialized TextStyle array slots (Sid(0) == pageWidth)
    // must not mark any text style as modified
    m_values[Sid::pageWidth] = 8.268;
    EXPECT_EQ(model->modifiedCount(textSids), 0);
    for (const QVariant& entry : model->textStyles()) {
        const QVariantMap map = entry.toMap();
        EXPECT_EQ(map.value("modifiedCount").toInt(), 0) << map.value("code").toString().toStdString();
    }

    // [WHEN] Only a value kept by resetAllValues changes (concertPitch)
    m_values[Sid::concertPitch] = !DefaultStyle::defaultStyle().styleB(Sid::concertPitch);
    EXPECT_EQ(model->resettableModifiedCount(), 0);

    // [WHEN] A text style property changes
    m_values[Sid::titleFontSize] = DefaultStyle::defaultStyle().styleD(Sid::titleFontSize) + 2.0;
    EXPECT_EQ(model->resettableModifiedCount(), 1);
    EXPECT_EQ(model->modifiedCount(textSids), 1);

    int titleModified = -1;
    int subtitleModified = -1;
    for (const QVariant& entry : model->textStyles()) {
        const QVariantMap map = entry.toMap();
        if (map.value("code").toString() == "title") {
            titleModified = map.value("modifiedCount").toInt();
        } else if (map.value("code").toString() == "subtitle") {
            subtitleModified = map.value("modifiedCount").toInt();
        }
    }
    EXPECT_EQ(titleModified, 1);
    EXPECT_EQ(subtitleModified, 0);

    holder.destroy();
}

/**
 * @TEST_CASE liveScoreSyncPausedBuffersAndFlushesOnResumeOrAccept
 * @details Pausing liveScoreSync buffers edits without touching the score until resumed or accepted,
 *          while StyleItem, modifiedCount, and pendingOverrides reflect the buffered edits immediately
 */
TEST_F(Notation_EngravingOptionsModelTests, liveScoreSyncPausedBuffersAndFlushesOnResumeOrAccept)
{
    ModelInEngine holder;
    EngravingOptionsModel* model = holder.get();
    model->load();
    ASSERT_TRUE(model->isLoaded());
    EXPECT_TRUE(model->liveScoreSync());

    // [WHEN] Live score sync is paused and two values are edited
    model->setLiveScoreSync(false);
    StyleItem* dist = model->item("minNoteDistance");
    StyleItem* header = model->item("showHeader");
    ASSERT_TRUE(dist);
    ASSERT_TRUE(header);

    const bool nextHeader = !DefaultStyle::defaultStyle().styleB(Sid::showHeader);
    dist->modifyValue(1.35);
    header->modifyValue(nextHeader);

    // [THEN] Nothing is written to the score yet, but pending state & modifiedCount reflect both edits
    EXPECT_TRUE(m_written.empty());
    EXPECT_EQ(model->pendingChangesCount(), 2);
    EXPECT_DOUBLE_EQ(model->pendingOverrides().value("minNoteDistance").toDouble(), 1.35);
    EXPECT_EQ(model->pendingOverrides().value("showHeader").toBool(), nextHeader);
    EXPECT_EQ(model->modifiedCount({ "minNoteDistance", "showHeader" }), 2);

    // [WHEN] Live score sync is resumed
    model->setLiveScoreSync(true);

    // [THEN] Buffered edits are flushed in order and pending overrides clear
    EXPECT_EQ(model->pendingChangesCount(), 0);
    EXPECT_TRUE(model->pendingOverrides().isEmpty());
    ASSERT_EQ(m_written.size(), 2u);
    EXPECT_EQ(m_written.at(0).first, Sid::minNoteDistance);
    EXPECT_DOUBLE_EQ(m_written.at(0).second.value<Spatium>().val(), 1.35);
    EXPECT_EQ(m_written.at(1).first, Sid::showHeader);
    EXPECT_EQ(m_written.at(1).second.toBool(), nextHeader);

    // [WHEN] Paused again and rejected
    m_written.clear();
    model->setLiveScoreSync(false);
    dist->modifyValue(2.0);
    EXPECT_EQ(model->pendingChangesCount(), 1);

    EXPECT_CALL(*m_undoStack, rollbackChanges()).Times(1);
    model->reject();

    // [THEN] Pending edits are discarded without writing to the score
    EXPECT_TRUE(m_written.empty());
    EXPECT_EQ(model->pendingChangesCount(), 0);

    holder.destroy();
}

/**
 * @TEST_CASE sessionSafeStyleSaveAndLoad
 * @details saveStyleToPath writes effective values (including buffered edits) and loadStyleFromPath loads them
 *          into the active session without triggering nested undo transactions
 */
TEST_F(Notation_EngravingOptionsModelTests, sessionSafeStyleSaveAndLoad)
{
    QTemporaryDir tempDir;
    ASSERT_TRUE(tempDir.isValid());
    const QString stylePath = tempDir.filePath("studio-test.mss");

    ModelInEngine holder;
    EngravingOptionsModel* model = holder.get();

    EXPECT_CALL(*m_undoStack, prepareChanges(_)).Times(1);
    EXPECT_CALL(*m_undoStack, commitChanges()).Times(0);
    EXPECT_CALL(*m_undoStack, rollbackChanges()).Times(1);

    model->load();
    ASSERT_TRUE(model->isLoaded());

    // [WHEN] Editing while paused and saving to .mss
    model->setLiveScoreSync(false);
    StyleItem* dist = model->item("minNoteDistance");
    ASSERT_TRUE(dist);
    dist->modifyValue(1.42);
    ASSERT_TRUE(model->saveStyleToPath(stylePath));

    // [WHEN] Changing to another value and reloading the saved .mss while paused
    dist->modifyValue(0.85);
    EXPECT_DOUBLE_EQ(dist->value().toDouble(), 0.85);

    ASSERT_TRUE(model->loadStyleFromPath(stylePath, true));
    EXPECT_NEAR(dist->value().toDouble(), 1.42, 1e-4);

    // [THEN] Figured bass font choices always expose at least MScoreBC
    const QVariantList fbFonts = model->choices("figuredBassFonts");
    EXPECT_FALSE(fbFonts.isEmpty());

    model->reject();
    holder.destroy();
}
