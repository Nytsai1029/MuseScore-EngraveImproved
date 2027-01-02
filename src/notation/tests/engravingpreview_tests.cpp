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

#include <algorithm>
#include <cmath>
#include <map>
#include <string>
#include <vector>

#include <QCoreApplication>
#include <QImage>
#include <QMouseEvent>
#include <QPainter>
#include <QQmlEngine>
#include <QQuickItem>
#include <QQuickWindow>
#include <QScopeGuard>
#include <QString>

#include "draw/painter.h"
#include "modularity/ioc.h"

#include "engraving/compat/scoreaccess.h"
#include "engraving/dom/masterscore.h"
#include "engraving/dom/mscore.h"
#include "engraving/style/style.h"
#include "engraving/style/textstyle.h"
#include "engraving/types/types.h"

#include "notation/view/engravingoptions/engravingpreview.h"
#include "notation/view/engravingoptions/engravingpreviewrenderer.h"

#include "mocks/globalcontextmock.h"
#include "mocks/notationelementsmock.h"
#include "mocks/notationmock.h"
#include "view/styledialog/styleuivalue.h"
#include "view/styledialog/textstylepagecodes.h"

#include "engravingoptionspagesource.h"

using namespace mu::notation;
using namespace mu::engraving;
using namespace mu::notation::tests;

namespace {
const QString TWO_MEASURES("c''2 d''4 e''8 f'' | g''2 a''2");

//! NOTE The style which a score gets when nothing is set, as the preview takes it from the current score
MStyle baseStyle()
{
    std::unique_ptr<MasterScore> score(compat::ScoreAccess::createMasterScoreWithBaseStyle(nullptr));
    return score->style();
}

int count(const std::vector<EngravingPreviewRenderer::Item>& items, ElementType type)
{
    return static_cast<int>(std::count_if(items.begin(), items.end(),
                                          [type](const EngravingPreviewRenderer::Item& item) {
        return item.type == type;
    }));
}

bool same(const std::vector<EngravingPreviewRenderer::Item>& a, const std::vector<EngravingPreviewRenderer::Item>& b)
{
    if (a.size() != b.size()) {
        return false;
    }

    for (size_t i = 0; i < a.size(); ++i) {
        if (a[i].type != b[i].type || a[i].track != b[i].track || a[i].tick != b[i].tick || a[i].box != b[i].box
            || a[i].curve != b[i].curve) {
            return false;
        }
    }

    return true;
}
}

class Notation_EngravingPreviewTests : public ::testing::Test
{
protected:
    //! NOTE The tests read as the application does, not with the reader of old files which test mode takes
    void SetUp() override
    {
        m_useRead302 = MScore::useRead302InTestMode;
        MScore::useRead302InTestMode = false;
    }

    void TearDown() override
    {
        MScore::useRead302InTestMode = m_useRead302;
    }

    //! A renderer which has the music, and has laid it out (on a whole page if `showsPage`)
    static std::unique_ptr<EngravingPreviewRenderer> laidOut(const QString& music, const MStyle& style,
                                                             const std::vector<EngravingPreviewRenderer::Override>&
                                                             overrides = {},
                                                             double systemWidthSp = 0.0, bool showsPage = false,
                                                             StyleId keptId = StyleId::NOSTYLE)
    {
        auto renderer = std::make_unique<EngravingPreviewRenderer>(nullptr);
        const muse::Ret ret = renderer->setMusic(music);
        EXPECT_TRUE(ret) << music.toStdString() << ": " << ret.text();
        if (!ret) {
            return nullptr;
        }

        renderer->setShowsPage(showsPage);
        renderer->layout(style, overrides, systemWidthSp, keptId);
        return renderer;
    }

    bool m_useRead302 = false;
};

TEST_F(Notation_EngravingPreviewTests, changingTargetDiscardsPreviousEffectBeforeQueuedLayout)
{
    using testing::NiceMock;
    using testing::Return;

    class ItemUnderTest : public EngravingPreview
    {
    public:
        using EngravingPreview::EngravingPreview;
        using EngravingPreview::componentComplete;
    };

    const std::unique_ptr<MasterScore> score(compat::ScoreAccess::createMasterScoreWithBaseStyle(nullptr));
    auto elements = std::make_shared<NiceMock<NotationElementsMock> >();
    EXPECT_CALL(*elements, msScore()).WillRepeatedly(Return(score.get()));
    auto notation = std::make_shared<NiceMock<NotationMock> >();
    EXPECT_CALL(*notation, elements()).WillRepeatedly(Return(elements));
    auto context = std::make_shared<NiceMock<mu::context::GlobalContextMock> >();
    EXPECT_CALL(*context, currentNotation()).WillRepeatedly(Return(notation));

    muse::modularity::globalIoc()->registerExport<mu::context::IGlobalContext>("utests", context);
    const auto unregisterContext = qScopeGuard([]() {
        muse::modularity::globalIoc()->unregister<mu::context::IGlobalContext>("utests");
    });

    QQmlEngine engine;
    QQuickWindow window;
    ItemUnderTest preview(window.contentItem());
    QQmlEngine::setContextForObject(&preview, engine.rootContext());
    preview.setMusic("\\parenthesize c''2 \\parenthesize e''2");
    preview.setActiveSid("parenthesisNoteHeightToThicknessRatio");
    preview.setProbeValue(60.0);
    preview.componentComplete();
    QCoreApplication::processEvents();
    ASSERT_TRUE(preview.hasHandle());
    ASSERT_TRUE(preview.activeProbeValue().isValid());
    EXPECT_DOUBLE_EQ(preview.activeProbeValue().toDouble(), 60.0);

    int sidChanges = 0;
    QObject::connect(&preview, &EngravingPreview::activeSidChanged, &preview, [&]() {
        ++sidChanges;
        EXPECT_FALSE(preview.activeProbeValue().isValid());
        EXPECT_FALSE(preview.hasEffect());
        EXPECT_FALSE(preview.hasHandle());
    });

    preview.setActiveSid("parenthesisNoteExtension");
    EXPECT_FALSE(preview.activeProbeValue().isValid());
    EXPECT_TRUE(preview.isValid());
    preview.setProbeValue(0.45);
    QCoreApplication::processEvents();
    ASSERT_TRUE(preview.hasEffect());
    ASSERT_TRUE(preview.activeProbeValue().isValid());
    EXPECT_DOUBLE_EQ(preview.activeProbeValue().toDouble(), 0.45);

    preview.setActiveSid("parenthesisNotePadding");
    preview.setProbeValue(1.0);
    QCoreApplication::processEvents();
    ASSERT_TRUE(preview.hasEffect());
    ASSERT_TRUE(preview.activeProbeValue().isValid());
    EXPECT_DOUBLE_EQ(preview.activeProbeValue().toDouble(), 1.0);

    preview.setActiveAxis("x");
    EXPECT_FALSE(preview.activeProbeValue().isValid());
    EXPECT_FALSE(preview.hasHandle());
    QCoreApplication::processEvents();
    ASSERT_TRUE(preview.activeProbeValue().isValid());

    preview.setActiveSid({});
    QCoreApplication::processEvents();
    EXPECT_FALSE(preview.activeProbeValue().isValid());
    EXPECT_FALSE(preview.hasEffect());
    EXPECT_EQ(sidChanges, 3);
}

namespace {
class PreviewItem : public EngravingPreview
{
public:
    using EngravingPreview::EngravingPreview;
    using EngravingPreview::componentComplete;

    QImage painted()
    {
        QImage image(size().toSize(), QImage::Format_ARGB32_Premultiplied);
        image.fill(Qt::white);
        QPainter painter(&image);
        paint(&painter);
        return image;
    }

    bool press(const QPointF& at)
    {
        QMouseEvent event(QEvent::MouseButtonPress, at, at, Qt::LeftButton, Qt::LeftButton, {});
        mousePressEvent(&event);
        return isDragging();
    }

    void move(const QPointF& to)
    {
        QMouseEvent event(QEvent::MouseMove, to, to, Qt::NoButton, Qt::LeftButton, {});
        mouseMoveEvent(&event);
    }

    void release(const QPointF& at)
    {
        QMouseEvent event(QEvent::MouseButtonRelease, at, at, Qt::LeftButton, Qt::NoButton, {});
        mouseReleaseEvent(&event);
    }
};

//! A preview in a window, of the style of a new score
struct PreviewInWindow {
    std::unique_ptr<MasterScore> score { compat::ScoreAccess::createMasterScoreWithBaseStyle(nullptr) };
    QQmlEngine engine;
    QQuickWindow window;
    std::unique_ptr<PreviewItem> preview;

    PreviewInWindow(const QString& music, const QString& sid, const QString& dimensionText)
    {
        using testing::NiceMock;
        using testing::Return;

        auto elements = std::make_shared<NiceMock<NotationElementsMock> >();
        ON_CALL(*elements, msScore()).WillByDefault(Return(score.get()));
        auto notation = std::make_shared<NiceMock<NotationMock> >();
        ON_CALL(*notation, elements()).WillByDefault(Return(elements));
        auto context = std::make_shared<NiceMock<mu::context::GlobalContextMock> >();
        ON_CALL(*context, currentNotation()).WillByDefault(Return(notation));
        muse::modularity::globalIoc()->registerExport<mu::context::IGlobalContext>("utests", context);

        preview = std::make_unique<PreviewItem>(window.contentItem());
        QQmlEngine::setContextForObject(preview.get(), engine.rootContext());
        preview->setSize(QSizeF(400.0, 200.0));
        preview->setMusic(music);
        preview->setActiveSid(sid);
        preview->setDimensionText(dimensionText);
        preview->componentComplete();
        QCoreApplication::processEvents();
    }

    ~PreviewInWindow()
    {
        preview.reset();
        muse::modularity::globalIoc()->unregister<mu::context::IGlobalContext>("utests");
    }
};
}

/**
 * @TEST_CASE demoPassesThroughTheValuesInBetween
 * @details On the way to the value a number is shown with, the picture shows the values in between; at the end it is
 *          the one of the real value again, and a change of the music ends it
 */
TEST_F(Notation_EngravingPreviewTests, demoPassesThroughTheValuesInBetween)
{
    PreviewInWindow shown("c''32[ c'' c'' c'']", "minNoteDistance", "0.35 sp");
    PreviewItem& preview = *shown.preview;
    ASSERT_TRUE(preview.hasEffect());
    ASSERT_TRUE(preview.hasDimension());
    EXPECT_TRUE(preview.isDimensionHorizontal());
    EXPECT_FALSE(preview.shownValue().isValid());

    const double current = shown.score->style().styleS(Sid::minNoteDistance).val();
    const double target = preview.activeProbeValue().toDouble();
    const QImage atRest = preview.painted();

    preview.setDemo(0.5);
    ASSERT_TRUE(preview.shownValue().isValid());
    EXPECT_DOUBLE_EQ(preview.shownValue().toDouble(), (current + target) / 2.0);
    EXPECT_NE(preview.painted(), atRest);

    preview.setDemo(0.0);
    EXPECT_FALSE(preview.shownValue().isValid());
    EXPECT_EQ(preview.painted(), atRest);

    int interruptions = 0;
    QObject::connect(&preview, &EngravingPreview::demoInterrupted, &preview, [&interruptions]() { ++interruptions; });
    preview.setDemo(1.0);
    preview.setMusic("c''16[ c'' c'' c'']");
    QCoreApplication::processEvents();
    EXPECT_EQ(interruptions, 1);
    EXPECT_DOUBLE_EQ(preview.demo(), 0.0);
}

/**
 * @TEST_CASE theEndOfTheMeasuringLineIsDragged
 * @details The handle of a measured distance is the end of its line, also while a demonstration plays: dragged by a
 *          staff space to the right, the distance grows by one
 */
TEST_F(Notation_EngravingPreviewTests, theEndOfTheMeasuringLineIsDragged)
{
    PreviewInWindow shown("c''4 d''4", "systemHeaderDistance", "2.50 sp");
    PreviewItem& preview = *shown.preview;
    ASSERT_TRUE(preview.hasDimension());
    ASSERT_TRUE(preview.hasHandle());
    preview.setDragMinimum(0.0);
    preview.setDragMaximum(99.0);
    preview.setDragStep(0.05);
    preview.setZoom(2.5);
    QCoreApplication::processEvents();

    preview.setDemo(0.5);
    preview.painted();

    //! NOTE The line runs along the upper edge of the changed area or its lower one, with the text on the other side
    const QRectF area = preview.changeBox();
    QPointF grabbed;
    for (double y = area.top(); y <= area.bottom() && !preview.isDragging(); y += 2.0) {
        grabbed = QPointF(area.right(), y);
        preview.press(grabbed);
    }
    ASSERT_TRUE(preview.isDragging());
    EXPECT_DOUBLE_EQ(preview.demo(), 0.0);

    QVariant dropped;
    QObject::connect(&preview, &EngravingPreview::valueDropped, &preview,
                     [&dropped](const QVariant& value) { dropped = value; });
    const QPointF to = grabbed + QPointF(7.0 * preview.zoom(), 0.0);
    preview.move(to);
    QCoreApplication::processEvents();
    preview.release(to);

    ASSERT_TRUE(dropped.isValid());
    EXPECT_NEAR(dropped.toDouble(), shown.score->style().styleS(Sid::systemHeaderDistance).val() + 1.0, 0.051);
}

/**
 * @TEST_CASE musicIsLaidOut
 * @details Music of a size a preview can show, and the reason when the music is not valid
 */
TEST_F(Notation_EngravingPreviewTests, musicIsLaidOut)
{
    auto renderer = laidOut(TWO_MEASURES, baseStyle());
    ASSERT_TRUE(renderer);

    const muse::SizeF size = renderer->sizeInStaffSpaces();
    EXPECT_GE(size.width(), 6.0);
    EXPECT_LE(size.width(), 200.0);
    EXPECT_GE(size.height(), 4.0);
    EXPECT_LE(size.height(), 40.0);
    EXPECT_TRUE(renderer->error().isEmpty());

    EngravingPreviewRenderer broken(nullptr);
    EXPECT_FALSE(broken.setMusic("c'4 x"));
    EXPECT_FALSE(broken.isLoaded());
    EXPECT_FALSE(broken.error().isEmpty());
}

/**
 * @TEST_CASE aPageIsShownWhole
 * @details With showsPage the music is laid out on the page as the style has it, and the picture is the whole
 *          page: the size of the paper, with the music below the top margin, and the margins of the music on the
 *          page change it. Music of several pages shows them all, side by side, with the items of each
 */
TEST_F(Notation_EngravingPreviewTests, aPageIsShownWhole)
{
    const MStyle style = baseStyle();
    auto renderer = laidOut(TWO_MEASURES, style, {}, 0.0, true);
    ASSERT_TRUE(renderer);
    EXPECT_TRUE(renderer->showsPage());

    const double spatium = style.spatium();
    const muse::SizeF size = renderer->sizeInStaffSpaces();
    EXPECT_NEAR(size.width(), style.styleD(Sid::pageWidth) * DPI / spatium, 0.01);
    EXPECT_NEAR(size.height(), style.styleD(Sid::pageHeight) * DPI / spatium, 0.01);

    const std::vector<EngravingPreviewRenderer::Item> items = renderer->items();
    const auto staffLines = std::find_if(items.begin(), items.end(), [](const EngravingPreviewRenderer::Item& item) {
        return item.type == ElementType::STAFF_LINES;
    });
    ASSERT_NE(staffLines, items.end());
    EXPECT_GT(staffLines->box.top(), style.styleD(Sid::pageOddTopMargin) * DPI / spatium);
    EXPECT_GT(staffLines->box.left(), style.styleD(Sid::pageOddLeftMargin) * DPI / spatium - 0.01);

    EXPECT_FALSE(renderer->effectOf(style, {}, Sid::staffUpperBorder, PropertyValue(Spatium(10.0))).isEmpty());

    const std::vector<muse::RectF> pages = renderer->pagesInStaffSpaces();
    ASSERT_EQ(pages.size(), 1u);
    EXPECT_NEAR(pages.front().width(), size.width(), 0.01);

    auto alone = laidOut(TWO_MEASURES, style);
    ASSERT_TRUE(alone);
    EXPECT_LT(alone->sizeInStaffSpaces().height(), size.height() / 4.0);
    EXPECT_TRUE(alone->pagesInStaffSpaces().empty());

    auto twoPages = laidOut("c''1 \\pageBreak e''1", style, {}, 0.0, true);
    ASSERT_TRUE(twoPages);
    const std::vector<muse::RectF> both = twoPages->pagesInStaffSpaces();
    ASSERT_EQ(both.size(), 2u);
    EXPECT_GT(both[1].left(), both[0].right() - 0.01);
    EXPECT_NEAR(twoPages->sizeInStaffSpaces().width(), both[1].right() - both[0].left(), 0.01);
    EXPECT_EQ(count(twoPages->items(), ElementType::NOTE), 2);
}

/**
 * @TEST_CASE itemsAreTheNotesAndTheTie
 * @details The items of the first page have what the music has, in the same order whenever it is laid out
 */
TEST_F(Notation_EngravingPreviewTests, itemsAreTheNotesAndTheTie)
{
    auto renderer = laidOut("c''2~ c''2 e''4", baseStyle());
    ASSERT_TRUE(renderer);

    const std::vector<EngravingPreviewRenderer::Item> items = renderer->items();
    EXPECT_EQ(count(items, ElementType::NOTE), 3);
    EXPECT_EQ(count(items, ElementType::TIE_SEGMENT), 1);

    for (const EngravingPreviewRenderer::Item& item : items) {
        EXPECT_GE(item.box.left(), -0.01) << int(item.type);
        EXPECT_GE(item.box.top(), -0.01) << int(item.type);

        if (item.type == ElementType::TIE_SEGMENT) {
            EXPECT_EQ(item.curve.size(), 4u);
        } else {
            EXPECT_TRUE(item.curve.empty());
        }
    }

    for (size_t i = 1; i < items.size(); ++i) {
        EXPECT_FALSE(std::make_tuple(items[i].type, items[i].track, items[i].tick)
                     < std::make_tuple(items[i - 1].type, items[i - 1].track, items[i - 1].tick));
    }

    renderer->layout(baseStyle(), {});
    EXPECT_TRUE(same(items, renderer->items()));
}

/**
 * @TEST_CASE overrideChangesTheLayout
 * @details A value which the preview sets is the one the layout uses
 */
/**
 * @TEST_CASE theBracketOfAGrandStaffIsInThePicture
 * @details `\staves 2` gives the two staves a brace; the drawn bracket item is inside
 *          the picture's box — the picture contains everything which is drawn on the page
 */
TEST_F(Notation_EngravingPreviewTests, theBracketOfAGrandStaffIsInThePicture)
{
    auto renderer = laidOut("\\staves 2 c''1 | c''1", baseStyle());
    ASSERT_TRUE(renderer);

    const std::vector<EngravingPreviewRenderer::Item> items = renderer->items();
    EXPECT_GE(count(items, ElementType::BRACKET), 1);

    const muse::SizeF size = renderer->sizeInStaffSpaces();
    for (const auto& item : items) {
        if (item.type == ElementType::BRACKET) {
            EXPECT_GE(item.box.left(), -0.01);
            EXPECT_LE(item.box.right(), size.width() + 0.01);
        }
    }
}

TEST_F(Notation_EngravingPreviewTests, overrideChangesTheLayout)
{
    const MStyle style = baseStyle();

    auto plain = laidOut(TWO_MEASURES, style);
    auto wide = laidOut(TWO_MEASURES, style, { { Sid::minMeasureWidth, Spatium(40) } });
    ASSERT_TRUE(plain);
    ASSERT_TRUE(wide);

    EXPECT_GT(wide->sizeInStaffSpaces().width(), plain->sizeInStaffSpaces().width());
    EXPECT_GE(wide->sizeInStaffSpaces().width(), 80.0);
}

/**
 * @TEST_CASE sizeDoesNotDependOnTheStaffSize
 * @details The size in staff spaces is the same whatever the size of the staff space is
 */
TEST_F(Notation_EngravingPreviewTests, sizeDoesNotDependOnTheStaffSize)
{
    const MStyle style = baseStyle();
    MStyle doubled = style;
    doubled.set(Sid::spatium, style.spatium() * 2.0);

    auto normal = laidOut(TWO_MEASURES, style);
    auto large = laidOut(TWO_MEASURES, doubled);
    ASSERT_TRUE(normal);
    ASSERT_TRUE(large);

    const muse::SizeF a = normal->sizeInStaffSpaces();
    const muse::SizeF b = large->sizeInStaffSpaces();
    EXPECT_NEAR(a.width(), b.width(), a.width() * 0.02);
    EXPECT_NEAR(a.height(), b.height(), a.height() * 0.02);
}

/**
 * @TEST_CASE givenSystemWidthIsNotExceeded
 * @details With a width given, the systems are not wider
 */
TEST_F(Notation_EngravingPreviewTests, givenSystemWidthIsNotExceeded)
{
    auto renderer = laidOut(TWO_MEASURES + " | c''1 | d''1", baseStyle(), {}, 60.0);
    ASSERT_TRUE(renderer);

    EXPECT_LE(renderer->sizeInStaffSpaces().width(), 60.5);
    EXPECT_GT(renderer->sizeInStaffSpaces().width(), 0.0);
}

/**
 * @TEST_CASE twoSystemsHaveRoomInThePane
 * @details The system after a break stands close under the one before, whatever distance the style gives the systems
 *          of a page, so that a picture of two systems has room in the pane (20 staff spaces high)
 */
TEST_F(Notation_EngravingPreviewTests, twoSystemsHaveRoomInThePane)
{
    MStyle style = baseStyle();
    style.set(Sid::minSystemDistance, Spatium(12.0));
    style.set(Sid::maxSystemDistance, Spatium(20.0));

    auto renderer = laidOut("c''1 \\break c''1", style, {}, 16.0);
    ASSERT_TRUE(renderer);

    EXPECT_GT(renderer->sizeInStaffSpaces().height(), 8.0 + 5.0);
    EXPECT_LE(renderer->sizeInStaffSpaces().height(), 20.0);
}

/**
 * @TEST_CASE onlyWhatIsDrawnIsInThePicture
 * @details A time signature across the staves is drawn on the first staff only: the one which the second staff
 *          carries for it is neither an item of the picture nor in its size
 */
TEST_F(Notation_EngravingPreviewTests, onlyWhatIsDrawnIsInThePicture)
{
    auto renderer = laidOut("\\instruments 2 \\time 3/4 c''2.", baseStyle(),
                            { { Sid::timeSigPlacement, PropertyValue(TimeSigPlacement::ACROSS_STAVES) } });
    ASSERT_TRUE(renderer);

    size_t timeSigs = 0;
    for (const EngravingPreviewRenderer::Item& item : renderer->items()) {
        if (item.type == ElementType::TIMESIG) {
            ++timeSigs;
            EXPECT_EQ(item.track, 0);
        }
    }

    EXPECT_EQ(timeSigs, 1u);
    EXPECT_LE(renderer->sizeInStaffSpaces().height(), 20.0);
}

/**
 * @TEST_CASE paintsInk
 * @details The picture of the laid out music has the size it says, and ink in it
 */
TEST_F(Notation_EngravingPreviewTests, paintsInk)
{
    auto renderer = laidOut(TWO_MEASURES, baseStyle());
    ASSERT_TRUE(renderer);

    constexpr double PIXELS_PER_STAFF_SPACE = 7.0;
    const muse::SizeF size = renderer->sizeInStaffSpaces() * PIXELS_PER_STAFF_SPACE;
    const QSize imageSize(static_cast<int>(std::ceil(size.width())), static_cast<int>(std::ceil(size.height())));
    ASSERT_GT(imageSize.width(), 0);
    ASSERT_GT(imageSize.height(), 0);

    const QImage image = renderer->picture(PIXELS_PER_STAFF_SPACE);
    ASSERT_EQ(image.size(), imageSize);

    size_t inkPixels = 0;
    for (int y = 0; y < image.height(); ++y) {
        for (int x = 0; x < image.width(); ++x) {
            if (qAlpha(image.pixel(x, y)) == 255) {
                ++inkPixels;
            }
        }
    }

    EXPECT_GT(inkPixels, 100u);
}

/**
 * @TEST_CASE theMusicIsPaintedInsideItsPicture
 * @details The picture is painted from the box it is measured by, and the box has all that is printed: a layout
 *          break, which is not printed but stands above the first system, does not move the music down (the bottom
 *          of the second system was cut off), and the brace of a grand staff is in the picture
 */
TEST_F(Notation_EngravingPreviewTests, theMusicIsPaintedInsideItsPicture)
{
    constexpr double PIXELS_PER_STAFF_SPACE = 10.0;

    for (const char* music : { "c''1 \\cresc \\break d''2 e''2 \\!", "\\staves 2 c''1" }) {
        auto renderer = laidOut(music, baseStyle(), {}, 16.0);
        ASSERT_TRUE(renderer) << music;

        const QImage image = renderer->picture(PIXELS_PER_STAFF_SPACE);
        ASSERT_FALSE(image.isNull()) << music;

        QRect ink;
        for (int y = 0; y < image.height(); ++y) {
            for (int x = 0; x < image.width(); ++x) {
                if (qAlpha(image.pixel(x, y)) > 128) {
                    ink |= QRect(x, y, 1, 1);
                }
            }
        }

        //! NOTE The picture has a margin of half a staff space (5 pixels) around what is printed; boxes of text are a
        //! little taller than its ink
        EXPECT_GE(ink.left(), 2) << music;
        EXPECT_LE(ink.left(), 9) << music;
        EXPECT_GE(ink.top(), 2) << music;
        EXPECT_LE(ink.top(), 9) << music;
        EXPECT_GE(ink.right(), image.width() - 12) << music;
        EXPECT_LE(ink.right(), image.width() - 3) << music;
        EXPECT_GE(ink.bottom(), image.height() - 12) << music;
        EXPECT_LE(ink.bottom(), image.height() - 3) << music;
    }
}

/**
 * @TEST_CASE pictureMatchesTheItemsAtEveryScale
 * @details The regression of the glyph-size bug: the ink fills the boxes of the items at every scale and
 *          pixel ratio; the clef reaches above and below the staff, so a clef which a wrong DPI makes a
 *          different size of fails it
 */
TEST_F(Notation_EngravingPreviewTests, pictureMatchesTheItemsAtEveryScale)
{
    auto renderer = laidOut("b'1", baseStyle());
    ASSERT_TRUE(renderer);

    for (double pixelsPerStaffSpace : { 6.0, 10.0, 24.0 }) {
        for (double ratio : { 1.0, 2.0 }) {
            const QImage image = renderer->picture(pixelsPerStaffSpace, ratio);
            ASSERT_FALSE(image.isNull()) << pixelsPerStaffSpace << " @" << ratio;

            const double pixels = pixelsPerStaffSpace * ratio;

            QRectF expected;
            for (const EngravingPreviewRenderer::Item& item : renderer->items()) {
                const QRectF box(item.box.left() * pixels, item.box.top() * pixels,
                                 item.box.width() * pixels, item.box.height() * pixels);
                expected = expected.isNull() ? box : expected.united(box);
            }
            ASSERT_FALSE(expected.isNull());

            QRect ink;
            for (int y = 0; y < image.height(); ++y) {
                for (int x = 0; x < image.width(); ++x) {
                    if (qAlpha(image.pixel(x, y)) > 32) {
                        ink = ink.isNull() ? QRect(x, y, 1, 1) : ink.united(QRect(x, y, 1, 1));
                    }
                }
            }
            ASSERT_FALSE(ink.isNull());

            constexpr double WITHIN = 1.5;  // device pixels on each side
            EXPECT_NEAR(ink.left(), expected.left(), WITHIN) << pixelsPerStaffSpace << " @" << ratio;
            EXPECT_NEAR(ink.top(), expected.top(), WITHIN) << pixelsPerStaffSpace << " @" << ratio;
            EXPECT_NEAR(ink.right() + 1, expected.right(), WITHIN) << pixelsPerStaffSpace << " @" << ratio;
            EXPECT_NEAR(ink.bottom() + 1, expected.bottom(), WITHIN) << pixelsPerStaffSpace << " @" << ratio;
        }
    }
}

/**
 * @TEST_CASE spacingEffectHasAHorizontalHandle
 * @details A value which spreads the notes moves items sideways, and says how far for a unit of the value
 */
TEST_F(Notation_EngravingPreviewTests, spacingEffectHasAHorizontalHandle)
{
    const MStyle style = baseStyle();
    auto renderer = laidOut("c''8 d'' e'' f''", style);
    ASSERT_TRUE(renderer);

    const double current = style.styleS(Sid::minNoteDistance).val();
    const EngravingPreviewRenderer::Effect effect
        = renderer->effectOf(style, {}, Sid::minNoteDistance, PropertyValue(Spatium(current + 1.0)));

    EXPECT_FALSE(effect.isEmpty());
    ASSERT_TRUE(effect.hasHandle);
    EXPECT_DOUBLE_EQ(std::abs(effect.direction.x()), 1.0);
    EXPECT_DOUBLE_EQ(effect.direction.y(), 0.0);
    EXPECT_GT(effect.staffSpacesPerUnit, 0.2);
    EXPECT_LT(effect.staffSpacesPerUnit, 20.0);
}

/**
 * @TEST_CASE aScaleIsProbedInBothDimensions
 * @details The probe of a scale steps its width and its height alike, so that a scale whose two are kept the same
 *          stays so, and turns back below its maximum
 */
TEST_F(Notation_EngravingPreviewTests, aScaleIsProbedInBothDimensions)
{
    const MStyle style = baseStyle();
    const ScaleF current = style.styleV(Sid::timeSigNormalScale).value<ScaleF>();

    const std::optional<PropertyValue> up
        = EngravingPreviewRenderer::probeOf(style, {}, Sid::timeSigNormalScale, 10.0);
    ASSERT_TRUE(up);
    EXPECT_GT(up->value<ScaleF>().width(), current.width());
    EXPECT_DOUBLE_EQ(up->value<ScaleF>().width() - current.width(), up->value<ScaleF>().height() - current.height());

    const std::optional<PropertyValue> down
        = EngravingPreviewRenderer::probeOf(style, {}, Sid::timeSigNormalScale, current.width());
    ASSERT_TRUE(down);
    EXPECT_LT(down->value<ScaleF>().width(), current.width());
    EXPECT_LT(down->value<ScaleF>().height(), current.height());
}

/**
 * @TEST_CASE aPlainNumberIsProbedByAPartOfItself
 * @details A ratio of 30 changed by a quarter changes nothing which can be seen: a plain number is probed by half of
 *          itself, a small one still by a quarter, and a value in staff spaces by a quarter of one
 */
TEST_F(Notation_EngravingPreviewTests, aPlainNumberIsProbedByAPartOfItself)
{
    const MStyle style = baseStyle();

    const double ratio = style.styleD(Sid::parenthesisNoteHeightToThicknessRatio);
    const std::optional<PropertyValue> ratioProbe
        = EngravingPreviewRenderer::probeOf(style, {}, Sid::parenthesisNoteHeightToThicknessRatio, 1000.0);
    ASSERT_TRUE(ratioProbe);
    EXPECT_DOUBLE_EQ(ratioProbe->toReal(), ratio * 1.5);

    const std::optional<PropertyValue> smallProbe = EngravingPreviewRenderer::probeOf(
        style, { { Sid::parenthesisNoteHeightToThicknessRatio, PropertyValue(0.2) } },
        Sid::parenthesisNoteHeightToThicknessRatio, 1000.0);
    ASSERT_TRUE(smallProbe);
    EXPECT_DOUBLE_EQ(smallProbe->toReal(), 0.2 + 0.25);

    const Spatium distance = style.styleS(Sid::parenthesisNotePadding);
    const std::optional<PropertyValue> distanceProbe
        = EngravingPreviewRenderer::probeOf(style, {}, Sid::parenthesisNotePadding, 1000.0);
    ASSERT_TRUE(distanceProbe);
    EXPECT_DOUBLE_EQ(distanceProbe->value<Spatium>().val(), distance.val() + 0.25);
}

/**
 * @TEST_CASE effectOfATieValueIsTheTie
 * @details A value of the tie changes the tie and nothing else
 */
TEST_F(Notation_EngravingPreviewTests, effectOfATieValueIsTheTie)
{
    const MStyle style = baseStyle();
    auto renderer = laidOut("c''2~ c''2", style);
    ASSERT_TRUE(renderer);

    std::vector<muse::RectF> tieBoxes;
    for (const EngravingPreviewRenderer::Item& item : renderer->items()) {
        if (item.type == ElementType::TIE_SEGMENT) {
            tieBoxes.push_back(item.box);
        }
    }
    ASSERT_EQ(tieBoxes.size(), 1u);

    const double current = style.styleS(Sid::tieMidWidth).val();
    const EngravingPreviewRenderer::Effect effect
        = renderer->effectOf(style, {}, Sid::tieMidWidth, PropertyValue(Spatium(current + 0.25)));

    ASSERT_EQ(effect.changed.size(), 1u);
    EXPECT_EQ(effect.changed.front(), tieBoxes.front());
}

/**
 * @TEST_CASE effectOfAValueTheMusicDoesNotUseIsNothing
 * @details A value of lyrics changes nothing in music without lyrics
 */
TEST_F(Notation_EngravingPreviewTests, effectOfAValueTheMusicDoesNotUseIsNothing)
{
    const MStyle style = baseStyle();
    auto renderer = laidOut(TWO_MEASURES, style);
    ASSERT_TRUE(renderer);

    const double current = style.styleS(Sid::lyricsMinDistance).val();
    const EngravingPreviewRenderer::Effect effect
        = renderer->effectOf(style, {}, Sid::lyricsMinDistance, PropertyValue(Spatium(current + 1.0)));

    EXPECT_TRUE(effect.isEmpty());
    EXPECT_FALSE(effect.hasHandle);
}

/**
 * @TEST_CASE effectLeavesTheLayoutAsItWas
 * @details The picture after asking what a value does is the one of the real values
 */
TEST_F(Notation_EngravingPreviewTests, effectLeavesTheLayoutAsItWas)
{
    const MStyle style = baseStyle();
    auto renderer = laidOut(TWO_MEASURES, style);
    ASSERT_TRUE(renderer);

    const std::vector<EngravingPreviewRenderer::Item> before = renderer->items();
    const muse::SizeF sizeBefore = renderer->sizeInStaffSpaces();

    renderer->effectOf(style, {}, Sid::minMeasureWidth, PropertyValue(Spatium(40)));

    EXPECT_TRUE(same(before, renderer->items()));
    EXPECT_EQ(renderer->sizeInStaffSpaces(), sizeBefore);
}

namespace {
EngravingPreviewRenderer::Item itemAt(ElementType type, int track, int tick, double left, double top,
                                      double width = 1.0, double height = 1.0)
{
    EngravingPreviewRenderer::Item item;
    item.type = type;
    item.track = track;
    item.tick = tick;
    item.box = muse::RectF(left, top, width, height);
    return item;
}

std::vector<EngravingPreviewRenderer::Item> staffLinesAndNotes(int tick0)
{
    return {
        itemAt(ElementType::NOTE, 0, tick0, 0.0, 0.0),
        itemAt(ElementType::NOTE, 0, tick0 + 10, 4.0, 0.0),
        itemAt(ElementType::NOTE, 0, tick0 + 20, 8.0, 0.0),
        itemAt(ElementType::STAFF_LINES, -1, -1, 0.0, 0.0, 12.0, 4.0),
    };
}
}

/**
 * @TEST_CASE carriedAlongItemsAreNotMarked
 * @details Of a run of items which all moved by as much, only the first is marked; the ones which the
 *          change only carried along are not, and the staff lines are not
 */
TEST_F(Notation_EngravingPreviewTests, carriedAlongItemsAreNotMarked)
{
    const std::vector<EngravingPreviewRenderer::Item> before = staffLinesAndNotes(0);
    std::vector<EngravingPreviewRenderer::Item> after = staffLinesAndNotes(0);
    for (EngravingPreviewRenderer::Item& item : after) {
        if (item.type == ElementType::NOTE) {
            item.box.translate(2.0, 0.0);
        }
    }

    const EngravingPreviewRenderer::MarkedChanges marked
        = EngravingPreviewRenderer::markedChanges(before, after);

    ASSERT_EQ(marked.pairs.size(), 1u);
    EXPECT_DOUBLE_EQ(marked.pairs.front().first.box.left(), 0.0);
    EXPECT_TRUE(marked.boxes.empty());
}

/**
 * @TEST_CASE aVerticalMoveIsAlwaysMarked
 * @details An item which the change pushes down is marked however its neighbours moved
 */
TEST_F(Notation_EngravingPreviewTests, aVerticalMoveIsAlwaysMarked)
{
    const std::vector<EngravingPreviewRenderer::Item> before = staffLinesAndNotes(0);
    std::vector<EngravingPreviewRenderer::Item> after = before;
    after[1].box.translate(0.0, 1.0);

    const EngravingPreviewRenderer::MarkedChanges marked
        = EngravingPreviewRenderer::markedChanges(before, after);

    ASSERT_EQ(marked.pairs.size(), 1u);
    EXPECT_DOUBLE_EQ(marked.pairs.front().first.box.left(), 4.0);
}

/**
 * @TEST_CASE theFirstOfACarriedRunStaysMarked
 * @details An item whose neighbour to the left did not move with it is the one the change really moves
 */
TEST_F(Notation_EngravingPreviewTests, theFirstOfACarriedRunStaysMarked)
{
    const std::vector<EngravingPreviewRenderer::Item> before = staffLinesAndNotes(0);
    std::vector<EngravingPreviewRenderer::Item> after = before;
    after[1].box.translate(2.0, 0.0);
    after[2].box.translate(3.0, 0.0);    // a different dx: it is not carried by the first

    const EngravingPreviewRenderer::MarkedChanges marked
        = EngravingPreviewRenderer::markedChanges(before, after);

    ASSERT_EQ(marked.pairs.size(), 2u);
    EXPECT_DOUBLE_EQ(marked.pairs[0].first.box.left(), 4.0);
    EXPECT_DOUBLE_EQ(marked.pairs[1].first.box.left(), 8.0);
}

/**
 * @TEST_CASE staffLinesAreMarkedOnlyIfNothingElseIs
 * @details The staff lines are dropped when music is marked, kept when they alone changed
 */
TEST_F(Notation_EngravingPreviewTests, staffLinesAreMarkedOnlyIfNothingElseIs)
{
    std::vector<EngravingPreviewRenderer::Item> before = staffLinesAndNotes(0);
    std::vector<EngravingPreviewRenderer::Item> after = before;

    after[3].box.setHeight(4.5);    // the lines alone
    EngravingPreviewRenderer::MarkedChanges marked = EngravingPreviewRenderer::markedChanges(before, after);
    ASSERT_EQ(marked.pairs.size(), 1u);
    EXPECT_EQ(marked.pairs.front().first.type, ElementType::STAFF_LINES);

    after = before;
    after[1].box.translate(0.0, 1.0);
    after[3].box.setWidth(13.0);    // the lines too, as the staff is as long as its music, but a note changed
    marked = EngravingPreviewRenderer::markedChanges(before, after);
    ASSERT_EQ(marked.pairs.size(), 1u);
    EXPECT_EQ(marked.pairs.front().first.type, ElementType::NOTE);

    after[3].box.setHeight(4.5);    // thicker lines did change themselves
    marked = EngravingPreviewRenderer::markedChanges(before, after);
    EXPECT_EQ(marked.pairs.size(), 2u);
}

/**
 * @TEST_CASE aNoteIsMarkedWithItsStem
 * @details What stands at the same beat as the first item of a carried run is marked with it, so that a ghost shows
 *          whole notes; what stands at a later beat is not
 */
TEST_F(Notation_EngravingPreviewTests, aNoteIsMarkedWithItsStem)
{
    std::vector<EngravingPreviewRenderer::Item> before = {
        itemAt(ElementType::NOTE, 0, 0, 2.0, 0.0),
        itemAt(ElementType::NOTE, 0, 480, 6.0, 0.0),
        itemAt(ElementType::NOTE, 0, 960, 10.0, 0.0),
        itemAt(ElementType::STEM, 0, 480, 6.9, 0.0, 0.1, 3.5),
        itemAt(ElementType::STEM, 0, 960, 10.9, 0.0, 0.1, 3.5),
    };
    std::vector<EngravingPreviewRenderer::Item> after = before;
    for (size_t i = 1; i < after.size(); ++i) {
        after[i].box.translate(1.0, 0.0);
    }

    const EngravingPreviewRenderer::MarkedChanges marked = EngravingPreviewRenderer::markedChanges(before, after);

    ASSERT_EQ(marked.pairs.size(), 2u);
    for (const auto& pair : marked.pairs) {
        EXPECT_EQ(pair.first.tick, 480);
    }
}

namespace {
//! What the value `id` measures in the music, found as the pane does
std::optional<EngravingPreviewRenderer::Dimension> measuredIn(EngravingPreviewRenderer& renderer, const MStyle& style,
                                                              StyleId id,
                                                              const std::vector<EngravingPreviewRenderer::Override>&
                                                              overrides = {})
{
    EngravingPreviewRenderer::ProbeRange range;
    range.minimum = 0.0;
    std::optional<PropertyValue> probe;
    return renderer.clearEffectOf(style, overrides, id, range, 0.0, probe).dimension;
}
}

/**
 * @TEST_CASE aDistanceIsMeasuredBetweenItsItems
 * @details The two places which a distance is measured between are as far apart as the value says, and are those of
 *          the items it is about
 */
TEST_F(Notation_EngravingPreviewTests, aDistanceIsMeasuredBetweenItsItems)
{
    struct Case {
        const char* music;
        StyleId id;
        ElementType from;
        ElementType to;
        bool isHorizontal;
    };
    const Case cases[] = {
        { "c''32[ c'' c'' c'']", Sid::minNoteDistance, ElementType::NOTE, ElementType::NOTE, true },
        { "c''16 | \\time 3/4 c''16", Sid::timesigNoteDistance, ElementType::TIMESIG, ElementType::STEM, true },
        { "\\time 1/4 c''4 | c''4 | c''4", Sid::minMeasureWidth, ElementType::BAR_LINE, ElementType::BAR_LINE, true },
        { "c''2~ c''2", Sid::tieInsideInset, ElementType::NOTE, ElementType::TIE_SEGMENT, true },
        { "a4 \\f", Sid::dynamicsMinDistance, ElementType::NOTE, ElementType::DYNAMIC, false },
    };

    const MStyle style = baseStyle();
    for (const Case& c : cases) {
        const std::string name = MStyle::valueName(c.id);
        auto renderer = laidOut(QString::fromUtf8(c.music), style);
        ASSERT_TRUE(renderer) << name;

        const auto dimension = measuredIn(*renderer, style, c.id, { { Sid::tiePlacementSingleNote, TiePlacement::INSIDE } });
        ASSERT_TRUE(dimension) << name;
        EXPECT_EQ(dimension->isHorizontal, c.isHorizontal) << name;
        EXPECT_NEAR(std::abs(dimension->to - dimension->from), style.styleS(c.id).val(), 0.03) << name;
        EXPECT_EQ(dimension->fromType, c.from) << name;
        EXPECT_EQ(dimension->toType, c.to) << name;
    }
}

/**
 * @TEST_CASE aThicknessIsMeasuredAcrossTheLine
 * @details The one of the staff lines is measured on a line, not on the staff
 */
TEST_F(Notation_EngravingPreviewTests, aThicknessIsMeasuredAcrossTheLine)
{
    const MStyle style = baseStyle();
    auto renderer = laidOut("c''4 d''4", style);
    ASSERT_TRUE(renderer);

    for (StyleId id : { Sid::stemWidth, Sid::staffLineWidth }) {
        const auto dimension = measuredIn(*renderer, style, id);
        ASSERT_TRUE(dimension) << MStyle::valueName(id);
        EXPECT_NEAR(std::abs(dimension->to - dimension->from), style.styleS(id).val(), 0.01) << MStyle::valueName(id);
        EXPECT_EQ(dimension->fromType, dimension->toType) << MStyle::valueName(id);
    }
}

/**
 * @TEST_CASE aDistanceToASmallClefCountsLess
 * @details The distance beside a clef change is measured although the small clef makes it smaller than the value
 */
TEST_F(Notation_EngravingPreviewTests, aDistanceToASmallClefCountsLess)
{
    const MStyle style = baseStyle();
    auto renderer = laidOut("c''16[ \\clef bass e16]", style);
    ASSERT_TRUE(renderer);

    const auto dimension = measuredIn(*renderer, style, Sid::noteClefDistance,
                                      { { Sid::spacingDensity, PropertyValue(1.0) } });
    ASSERT_TRUE(dimension);
    EXPECT_EQ(dimension->fromType, ElementType::NOTE);
    EXPECT_EQ(dimension->toType, ElementType::CLEF);
    EXPECT_LT(dimension->scale, 1.0);
    EXPECT_NEAR(std::abs(dimension->to - dimension->from),
                style.styleS(Sid::noteClefDistance).val() * dimension->scale, 0.03);
}

/**
 * @TEST_CASE whatIsNoDistanceIsNotMeasured
 * @details A ratio, a switch and a distance which the music does not show have no dimension
 */
TEST_F(Notation_EngravingPreviewTests, whatIsNoDistanceIsNotMeasured)
{
    const MStyle style = baseStyle();
    auto renderer = laidOut("c''2 c''4 c''8 c''8", style);
    ASSERT_TRUE(renderer);

    for (StyleId id : { Sid::measureSpacing, Sid::beamNoSlope, Sid::lyricsMinDistance }) {
        EXPECT_FALSE(measuredIn(*renderer, style, id)) << MStyle::valueName(id);
    }
}

/**
 * @TEST_CASE aChangeIsMadeLargeEnoughToBeSeen
 * @details The step is made larger until something moves by a good part of a staff space, within the range of the
 *          control; if more of a value does nothing, less of it is tried
 */
TEST_F(Notation_EngravingPreviewTests, aChangeIsMadeLargeEnoughToBeSeen)
{
    const MStyle style = baseStyle();
    auto renderer = laidOut("\\time 2/4 c''4 d''4", style);
    ASSERT_TRUE(renderer);

    const double current = style.styleS(Sid::systemHeaderTimeSigDistance).val();
    EngravingPreviewRenderer::ProbeRange range;
    std::optional<PropertyValue> probe;
    EngravingPreviewRenderer::Effect effect
        = renderer->clearEffectOf(style, {}, Sid::systemHeaderTimeSigDistance, range, 0.0, probe);
    ASSERT_TRUE(probe);
    EXPECT_GE(effect.shift, EngravingPreviewRenderer::CLEAR_SHIFT);
    EXPECT_GE(probe->value<Spatium>().val(), current + EngravingPreviewRenderer::CLEAR_SHIFT);

    range.maximum = current + 0.25;
    range.minimum = current;
    renderer->clearEffectOf(style, {}, Sid::systemHeaderTimeSigDistance, range, 0.0, probe);
    ASSERT_TRUE(probe);
    EXPECT_DOUBLE_EQ(probe->value<Spatium>().val(), current + 0.25);

    //! NOTE The last system is stretched already: a higher threshold than its fill changes nothing below 100 %
    auto pinned = laidOut("c''1 | \\break c''1", style);
    ASSERT_TRUE(pinned);
    const std::vector<EngravingPreviewRenderer::Override> overrides {
        { Sid::minMeasureWidth, PropertyValue(Spatium(30.0)) }
    };
    range = EngravingPreviewRenderer::ProbeRange();
    range.maximum = 30.0;
    range.minimum = 2.0;
    effect = pinned->clearEffectOf(style, overrides, Sid::minMeasureWidth, range, 0.0, probe);
    ASSERT_TRUE(probe);
    EXPECT_FALSE(effect.isEmpty());
    EXPECT_LT(probe->value<Spatium>().val(), 30.0);
}

/**
 * @TEST_CASE valueBetweenIsOnTheWay
 * @details Numbers, distances, points and scales have values in between; a switch has none
 */
TEST_F(Notation_EngravingPreviewTests, valueBetweenIsOnTheWay)
{
    const auto distance = EngravingPreviewRenderer::valueBetween(Spatium(1.0), Spatium(3.0), 0.25);
    ASSERT_TRUE(distance);
    EXPECT_DOUBLE_EQ(distance->value<Spatium>().val(), 1.5);

    const auto point = EngravingPreviewRenderer::valueBetween(muse::PointF(0.0, 2.0), muse::PointF(1.0, 4.0), 0.5);
    ASSERT_TRUE(point);
    EXPECT_EQ(point->value<muse::PointF>(), muse::PointF(0.5, 3.0));

    EXPECT_FALSE(EngravingPreviewRenderer::valueBetween(false, true, 0.5));
}

/**
 * @TEST_CASE onlyTheDotIsMarked
 * @details The distance of the dot marks the dot: the notes it pushes are carried along, the staff lines
 *          are not marked
 */
TEST_F(Notation_EngravingPreviewTests, onlyTheDotIsMarked)
{
    const MStyle style = baseStyle();
    auto renderer = laidOut("c''4. d''8 e''8", style);
    ASSERT_TRUE(renderer);

    const std::vector<EngravingPreviewRenderer::Item> before = renderer->items();
    const double current = style.styleS(Sid::dotNoteDistance).val();
    renderer->layout(style, { { Sid::dotNoteDistance, Spatium(current + 0.6) } });
    const std::vector<EngravingPreviewRenderer::Item> after = renderer->items();

    const EngravingPreviewRenderer::MarkedChanges marked
        = EngravingPreviewRenderer::markedChanges(before, after);

    EXPECT_TRUE(marked.boxes.empty());
    ASSERT_FALSE(marked.pairs.empty());
    for (const auto& pair : marked.pairs) {
        EXPECT_EQ(pair.first.type, ElementType::NOTEDOT);
    }
}

/**
 * @TEST_CASE theStaffLinesAreMarked
 * @details An option of the lines themselves marks them: nothing else differs. The bar lines share the
 *          width of the staff lines, and only their box has the width in it (the box of the staff lines
 *          is the staff, not the strokes)
 */
TEST_F(Notation_EngravingPreviewTests, theStaffLinesAreMarked)
{
    const MStyle style = baseStyle();
    auto renderer = laidOut(TWO_MEASURES, style);
    ASSERT_TRUE(renderer);

    const std::vector<EngravingPreviewRenderer::Item> before = renderer->items();
    renderer->layout(style, { { Sid::staffLineWidth, Spatium(style.styleS(Sid::staffLineWidth).val() * 3.0) } });
    const std::vector<EngravingPreviewRenderer::Item> after = renderer->items();

    const EngravingPreviewRenderer::MarkedChanges marked
        = EngravingPreviewRenderer::markedChanges(before, after);

    EXPECT_TRUE(marked.boxes.empty());
    ASSERT_FALSE(marked.pairs.empty());
    for (const auto& pair : marked.pairs) {
        EXPECT_TRUE(pair.first.type == ElementType::STAFF_LINES || pair.first.type == ElementType::BAR_LINE)
            << int(pair.first.type);
    }
}

namespace {
//! The pages whose every option is meant to show what it does
const char* const EFFECT_TEST_PAGES[] = {
    "ScorePage", "VerticalSpacingPage", "SpacingPage", "SizesPage", "SystemPage", "HeaderAndFooterPage",
    "MeasureNumberPage",
    "NotesPage", "AccidentalsPage", "StemsPage", "BeamsPage", "TremolosPage",
    "RestsPage", "TupletsPage", "ArpeggiosPage", "TiesPage", "SlursPage",
    "BarlinesPage", "RepeatsPage", "VoltasPage", "ClefsKeyAndTimeSignaturesPage", "ArticulationsAndOrnamentsPage",
    "FermatasPage", "DynamicsHairpinsPage", "FingeringPage", "ParenthesesPage", "LyricsPage",
    "LinesPage", "OttavaPage", "PedalPage", "TrillPage", "GlissandoNoteLinePage",
    "TextLinePage", "LetRingAndPalmMutePage", "BendPage",
    "HammerOnsPullOffsAndTappingPage", "StaffTextPage", "TempoTextPage", "RehearsalMarksPage",
    "ChordSymbolsPage", "FretboardDiagramsPage", "FiguredBassPage", "TablaturePage"
};

//! NOTE The options whose music cannot fit 44 × 20 staff spaces, each with the reason. The systems of a picture stand
//! 5 staff spaces apart, but two systems of a grand staff are still about 37 staff spaces high. This list must only
//! shrink: an option whose music fits fails the test as a stale entry
const std::map<QString, const char*>& optionsWhichMusicCannotFitThePane()
{
    static const std::map<QString, const char*> OPTIONS {
        { "dividerLeft",                    "two systems of a grand staff after a \\break" },
        { "dividerLeftSym",                 "two systems of a grand staff after a \\break" },
        { "dividerLeftX",                   "two systems of a grand staff after a \\break" },
        { "dividerLeftY",                   "two systems of a grand staff after a \\break" },
        { "dividerRight",                   "two systems of a grand staff after a \\break" },
        { "dividerRightSym",                "two systems of a grand staff after a \\break" },
        { "dividerRightX",                  "two systems of a grand staff after a \\break" },
        { "dividerRightY",                  "two systems of a grand staff after a \\break" },
        { "hideTabClefAfterFirst",          "two systems of a six-line tablature staff after a \\break" },
        { "timeSigVSMarginCentered",        "two systems after a \\break, each with a time signature above" },
        { "timeSigVSMarginNonCentered",     "two systems after a \\break, each with a time signature above" },
    };

    return OPTIONS;
}

//! The style values which the music of an option sets: those of the page, the section and the option,
//! the nearer one wins
std::vector<EngravingPreviewRenderer::Override> musicStyleOf(const SourceBlock& option, const SourceBlock* grid,
                                                             const SourceBlock& section, const SourceBlock& page)
{
    std::map<QString, QString> merged;
    for (const SourceBlock* block : { &page, &section, grid, &option }) {
        if (!block) {
            continue;
        }
        for (const auto& [name, value] : block->musicStyle()) {
            merged[name] = value;
        }
    }

    std::vector<EngravingPreviewRenderer::Override> overrides;
    for (const auto& [name, text] : merged) {
        const StyleId id = MStyle::styleIdx(muse::String::fromQString(name));
        EXPECT_NE(id, StyleId::NOSTYLE) << name.toStdString();

        const QVariant plain = text == "true" || text == "false" ? QVariant(text == "true")
                               : text.startsWith('"') ? QVariant(SourceBlock::unquoted(text))
                               : text.contains('.') ? QVariant(text.toDouble()) : QVariant(text.toInt());
        const PropertyValue value = styleValueFromUi(id, plain);

        overrides.push_back({ id, value });
    }

    return overrides;
}

//! The upper bound the pane gives the probe and the handle: `max`, in engine units (percents are hundredths)
//! The value a choice option is probed with, as the pane does: the choice after the current one, wrapping
std::optional<PropertyValue> choiceProbeOf(const SourceBlock& option, const MStyle& style,
                                           const std::vector<EngravingPreviewRenderer::Override>& overrides, StyleId id)
{
    const QStringList values = option.choiceValues();
    if (values.size() < 2) {
        return std::nullopt;
    }

    //! NOTE A value is the current one if it is written so, or if both are numbers and equal: a word as `true` is no
    //! number (its toDouble() would be 0, as false is)
    const QVariant current = styleValueToUi(id, EngravingPreviewRenderer::valueOf(style, overrides, id));
    int index = 0;
    for (int i = 0; i < values.size(); ++i) {
        bool isNumber = false;
        const double number = values[i].toDouble(&isNumber);
        if (values[i] == current.toString() || (isNumber && number == current.toDouble())) {
            index = i;
            break;
        }
    }

    const QString text = values[(index + 1) % values.size()];
    const QVariant plain = text == "true" || text == "false" ? QVariant(text == "true")
                           : QVariant(text).toString().contains('"') ? QVariant(SourceBlock::unquoted(text))
                           : text.contains('.') ? QVariant(text.toDouble()) : QVariant(text.toInt());
    return styleValueFromUi(id, plain);
}

//! The value a text option is shown with: its text with a sample added, as EoMusic.probeValueOf has it
PropertyValue textProbeOf(const MStyle& style, const std::vector<EngravingPreviewRenderer::Override>& overrides,
                          StyleId id)
{
    static const QString TEXT_PROBE_SAMPLE = "Text";
    const QVariant current = styleValueToUi(id, EngravingPreviewRenderer::valueOf(style, overrides, id));
    return styleValueFromUi(id, current.toString() + TEXT_PROBE_SAMPLE);
}

//! The value of a number option at one end of its range, in engine units; a point changes along the axis of the option
PropertyValue limitValueOf(StyleId id, const PropertyValue& current, double limit, const QString& axis)
{
    switch (MStyle::valueType(id)) {
    case P_TYPE::INT:
        return PropertyValue(static_cast<int>(std::lround(limit)));
    case P_TYPE::REAL:
        return PropertyValue(limit);
    case P_TYPE::SPATIUM:
        return PropertyValue(Spatium(limit));
    case P_TYPE::POINT: {
        const muse::PointF point = current.value<muse::PointF>();
        return PropertyValue(axis == "x" ? muse::PointF(limit, point.y()) : muse::PointF(point.x(), limit));
    }
    case P_TYPE::SCALE:
        return PropertyValue(ScaleF(limit, limit));
    default:
        break;
    }

    ADD_FAILURE() << "No limits for the type of " << MStyle::valueName(id);
    return current;
}
}

/**
 * @TEST_CASE previewShowsWhatTheOptionDoes
 * @details For every option with music, changing the value as the preview does changes the picture
 */
TEST_F(Notation_EngravingPreviewTests, previewShowsWhatTheOptionDoes)
{
    const MStyle style = baseStyle();
    const QString pagesDir = QString::fromUtf8(ENGRAVING_OPTIONS_QML_DIR) + "/pages/";

    //! NOTE EO_EFFECT_ONLY=<sid> checks that option only: a quick loop while its music is being written
    const QString only = qEnvironmentVariable("EO_EFFECT_ONLY");

    size_t checked = 0;
    for (const char* name : EFFECT_TEST_PAGES) {
        const SourceBlock page = readPageSource(pagesDir + name + ".qml");
        ASSERT_EQ(page.type, QString("EoPage")) << name;

        for (const SourceBlock& section : page.children) {
            for (const auto& entry : optionsOf(section)) {
                const SourceBlock& option = *entry.first;
                const SourceBlock* grid = entry.second;

                // EoCurveSet defines multiple reference-span curves (each with span/height/distance sids);
                // check every sid against the matching context choice of the section with reference spans enabled.
                if (option.type == "EoCurveSet") {
                    const std::optional<QString> curvesExpr = option.property("curves");
                    const std::optional<QString> sectionMusic = section.property("music");
                    if (!curvesExpr || !sectionMusic) {
                        continue;
                    }
                    const QString previewCtxId = option.property("previewContext").value_or(QString()).trimmed();
                    QStringList ctxValues;
                    for (const SourceBlock& child : section.children) {
                        if (child.type == "EoContext"
                            && child.property("id").value_or(QString()).trimmed() == previewCtxId) {
                            for (const QString& rawVal : child.choiceValues()) {
                                const QString unq = SourceBlock::unquoted(rawVal);
                                ctxValues << (unq.isEmpty() ? rawVal : unq);
                            }
                        }
                    }

                    static const QRegularExpression CURVE_ENTRY(
                        R"re(spanSid:\s*"([^"]+)"[^}]*heightSid:\s*"([^"]+)"[^}]*distanceSid:\s*"([^"]+)")re");
                    QRegularExpressionMatchIterator it = CURVE_ENTRY.globalMatch(*curvesExpr);
                    int curveIndex = 0;
                    while (it.hasNext()) {
                        const QRegularExpressionMatch match = it.next();
                        QMap<QString, QString> ctxMap = contextsOf(section);
                        if (!previewCtxId.isEmpty() && curveIndex < ctxValues.size()) {
                            ctxMap[previewCtxId] = ctxValues[curveIndex];
                        }
                        const QString curveMusic = musicResolved(*sectionMusic, ctxMap);
                        ++curveIndex;
                        if (curveMusic.isEmpty()) {
                            continue;
                        }

                        std::vector<EngravingPreviewRenderer::Override> curveOverrides
                            = musicStyleOf(option, grid, section, page);
                        curveOverrides.push_back({ Sid::tieCurveByReferenceSpans, PropertyValue(true) });

                        for (int cap = 1; cap <= 3; ++cap) {
                            const QString curveSid = match.captured(cap);
                            if (!only.isEmpty() && curveSid != only) {
                                continue;
                            }
                            const StyleId cid = MStyle::styleIdx(muse::String::fromQString(curveSid));
                            const std::optional<PropertyValue> cprobe
                                = EngravingPreviewRenderer::probeOf(style, curveOverrides, cid, 30.0);
                            if (!cprobe) {
                                continue;
                            }
                            auto crenderer = laidOut(curveMusic, style, curveOverrides, 0.0, false);
                            ASSERT_NE(crenderer, nullptr) << name << ": " << curveSid.toStdString();
                            ++checked;
                            EXPECT_FALSE(crenderer->effectOf(style, curveOverrides, cid, *cprobe, 0.0).isEmpty())
                                << name << ": the music of " << curveSid.toStdString()
                                << " does not show it: " << curveMusic.toStdString();
                        }
                    }
                    continue;
                }

                const QString sid = option.sid();
                const bool isNonVisual = option.property("playbackOnly").value_or(QString()).trimmed() == "true"
                                         || option.property("noPreviewReason").has_value();
                const auto [music, systemWidth, showsPage] = musicInfoOf(option, grid, section, page);
                if (sid.isEmpty() || isNonVisual || music.isEmpty() || (!only.isEmpty() && sid != only)) {
                    continue;
                }

                const StyleId id = MStyle::styleIdx(muse::String::fromQString(sid));
                const std::vector<EngravingPreviewRenderer::Override> overrides
                    = musicStyleOf(option, grid, section, page);
                const std::optional<PropertyValue> choiceProbe
                    = option.type == "EoChoice" ? choiceProbeOf(option, style, overrides, id) : std::nullopt;
                //! NOTE As the pane does: a choice and a text have a value they are shown with, anything else is
                //! changed by as much as is seen
                std::optional<PropertyValue> probe
                    = choiceProbe ? choiceProbe
                      : option.type == "EoText" ? std::optional<PropertyValue>(textProbeOf(style, overrides, id))
                      : EngravingPreviewRenderer::probeOf(style, overrides, id, dragMaximumOf(option),
                                                          dragMinimumOf(option), dragStepOf(option), axisOf(option));
                if (!probe) {
                    continue;
                }

                auto renderer = laidOut(music, style, overrides, systemWidth, showsPage);
                if (!renderer) {
                    ADD_FAILURE() << name << ": the music of " << sid.toStdString() << " is not valid: "
                                  << music.toStdString();
                    continue;
                }

                ++checked;
                const EngravingPreviewRenderer::ProbeRange range { dragMaximumOf(option), dragMinimumOf(option),
                                                                   dragStepOf(option), axisOf(option) };
                const EngravingPreviewRenderer::Effect effect
                    = choiceProbe || option.type == "EoText"
                      ? renderer->effectOf(style, overrides, id, *probe, systemWidth)
                      : renderer->clearEffectOf(style, overrides, id, range, systemWidth, probe);
                EXPECT_FALSE(effect.isEmpty())
                    << name << ": the music of " << sid.toStdString() << " does not show it: " << music.toStdString();
            }
        }
    }

    EXPECT_GT(checked, 0u);
}

/**
 * @TEST_CASE musicIsLaidOutAtTheLimitsOfEveryNumber
 * @details With a number option at either end of its range, everything in the music of the option has a place
 */
TEST_F(Notation_EngravingPreviewTests, musicIsLaidOutAtTheLimitsOfEveryNumber)
{
    static constexpr double FAR_AWAY = 1e5; // staff spaces
    static constexpr double DEFAULT_MAXIMUM = 99.99; // of EoNumber.qml

    const MStyle style = baseStyle();
    const QString pagesDir = QString::fromUtf8(ENGRAVING_OPTIONS_QML_DIR) + "/pages/";

    size_t checked = 0;
    for (const char* name : EFFECT_TEST_PAGES) {
        const SourceBlock page = readPageSource(pagesDir + name + ".qml");

        for (const SourceBlock& section : page.children) {
            for (const auto& [option, grid] : optionsOf(section)) {
                const MusicInfo info = musicInfoOf(*option, grid, section, page);
                if (option->type != "EoNumber" || option->sid().isEmpty() || info.music.isEmpty()) {
                    continue;
                }

                const StyleId id = MStyle::styleIdx(muse::String::fromQString(option->sid()));
                const std::vector<EngravingPreviewRenderer::Override> overrides
                    = musicStyleOf(*option, grid, section, page);
                const PropertyValue current = EngravingPreviewRenderer::valueOf(style, overrides, id);

                const double maximum = option->property("max") ? dragMaximumOf(*option) : DEFAULT_MAXIMUM;

                for (double limit : { dragMinimumOf(*option), maximum }) {
                    std::vector<EngravingPreviewRenderer::Override> atLimit = overrides;
                    atLimit.push_back({ id, limitValueOf(id, current, limit, axisOf(*option)) });
                    SCOPED_TRACE(option->sid().toStdString() + " = " + std::to_string(limit));

                    const auto renderer = laidOut(info.music, style, atLimit, info.systemWidth, info.showsPage);
                    ASSERT_NE(renderer, nullptr);
                    ++checked;

                    for (const EngravingPreviewRenderer::Item& item : renderer->items()) {
                        const double farthest = std::max({ std::abs(item.box.left()), std::abs(item.box.right()),
                                                           std::abs(item.box.top()), std::abs(item.box.bottom()) });
                        EXPECT_LT(farthest, FAR_AWAY) << "item of type " << int(item.type);
                    }
                }
            }
        }
    }

    EXPECT_GT(checked, 800u);
}

/**
 * @TEST_CASE theMusicOfEveryOptionFitsThePane
 * @details For every option with a sid on a page with music, the picture its music lays out — with its
 *          musicStyle and the first value of its contexts — fits the pane: at most 44 staff spaces wide
 *          and 20 high; an option on the list of those which cannot fit does not
 */
TEST_F(Notation_EngravingPreviewTests, theMusicOfEveryOptionFitsThePane)
{
    const MStyle style = baseStyle();
    const QString pagesDir = QString::fromUtf8(ENGRAVING_OPTIONS_QML_DIR) + "/pages/";

    size_t checked = 0;
    for (const char* name : EFFECT_TEST_PAGES) {
        const SourceBlock page = readPageSource(pagesDir + name + ".qml");
        ASSERT_EQ(page.type, QString("EoPage")) << name;

        for (const SourceBlock& section : page.children) {
            for (const auto& entry : optionsOf(section)) {
                const SourceBlock& option = *entry.first;
                const SourceBlock* grid = entry.second;
                const QString sid = option.sid();
                const auto [music, systemWidth, showsPage] = musicInfoOf(option, grid, section, page);
                //! NOTE A whole page is fitted to the pane, whatever its size
                if (sid.isEmpty() || music.isEmpty() || showsPage) {
                    continue;
                }

                const StyleId id = MStyle::styleIdx(muse::String::fromQString(sid));
                auto renderer = laidOut(music, style, musicStyleOf(option, grid, section, page),
                                        systemWidth, false, id);
                if (!renderer) {
                    ADD_FAILURE() << name << ": the music of " << sid.toStdString() << " is not valid: "
                                  << music.toStdString();
                    continue;
                }

                ++checked;
                const muse::SizeF size = renderer->sizeInStaffSpaces();
                if (optionsWhichMusicCannotFitThePane().count(sid)) {
                    EXPECT_TRUE(size.width() > 44.0 + 0.01 || size.height() > 20.0 + 0.01)
                        << name << ": " << sid.toStdString() << " fits the pane — take it off the list of the "
                        << "options whose music cannot fit";
                    continue;
                }

                EXPECT_LE(size.width(), 44.0 + 0.01) << name << ": " << sid.toStdString()
                                                     << " is " << size.width() << " staff spaces wide: "
                                                        << music.toStdString();
                EXPECT_LE(size.height(), 20.0 + 0.01) << name << ": " << sid.toStdString()
                                                      << " is " << size.height() << " staff spaces high: "
                                                         << music.toStdString();
            }
        }
    }

    EXPECT_GT(checked, 0u);
}

//! Whether every box a change marks is the box of an item of the type — nothing else is marked (as it is
//! when the pictures of the two layouts have a different origin)
bool marksOnly(const EngravingPreviewRenderer& renderer, const EngravingPreviewRenderer::Effect& effect,
               ElementType type)
{
    const std::vector<EngravingPreviewRenderer::Item> items = renderer.items();
    for (const muse::RectF& box : effect.changed) {
        const bool found = std::any_of(items.begin(), items.end(),
                                       [&box, type](const EngravingPreviewRenderer::Item& item) {
            return item.box == box && item.type == type;
        });
        if (!found) {
            return false;
        }
    }

    return true;
}

/**
 * @TEST_CASE theEdgesOfAPictureDoNotMarkItems
 * @details A change which moves the top edge of the picture (the slur's width moves the top of the slur,
 *          hence the top of the page) marks only the slur — not the clef, the stems or the barline, as it
 *          did when the items of the two layouts were compared in their own picture frames
 */
TEST_F(Notation_EngravingPreviewTests, theEdgesOfAPictureDoNotMarkItems)
{
    const MStyle style = baseStyle();
    auto renderer = laidOut("c''4( d'' e'' f'')", style);
    ASSERT_TRUE(renderer);

    const double current = style.styleS(Sid::slurEndWidth).val();
    const EngravingPreviewRenderer::Effect effect = renderer->effectOf(style, {}, Sid::slurEndWidth,
                                                                       PropertyValue(Spatium(current + 0.2)));

    ASSERT_FALSE(effect.changed.empty());
    EXPECT_TRUE(marksOnly(*renderer, effect, ElementType::SLUR_SEGMENT))
        << "an item is marked which a wider slur cannot move";
}

/**
 * @TEST_CASE aNumberAboveTheStaffMarksOnlyItself
 * @details Moving the number of a multi-measure rest moves the top edge of the picture; only the rest is
 *          marked — the number is drawn inside it — and its handle is on the moved edge, where the
 *          number is (the other items did not move on the page)
 */
TEST_F(Notation_EngravingPreviewTests, aNumberAboveTheStaffMarksOnlyItself)
{
    const MStyle style = baseStyle();

    //! NOTE the H-bar is not broken around the number, so only the number moves
    const std::vector<EngravingPreviewRenderer::Override> overrides {
        { Sid::createMultiMeasureRests, true },
        { Sid::mmRestNumberMaskHBar, false },
    };
    auto renderer = laidOut("R1 | R1 | R1 | R1 | c''1", style, overrides);
    ASSERT_TRUE(renderer);

    const double current = style.styleS(Sid::mmRestNumberPos).val();
    const EngravingPreviewRenderer::Effect effect = renderer->effectOf(style, overrides, Sid::mmRestNumberPos,
                                                                       PropertyValue(Spatium(current - 1.0)));

    ASSERT_FALSE(effect.changed.empty());
    EXPECT_TRUE(marksOnly(*renderer, effect, ElementType::MMREST))
        << "an item is marked which the position of the number cannot move";

    ASSERT_TRUE(effect.hasHandle);
    const muse::PointF anchor = effect.anchor;
    for (const EngravingPreviewRenderer::Item& item : renderer->items()) {
        if (item.type == ElementType::MMREST && item.box.contains(anchor)) {
            EXPECT_LE(anchor.y(), item.box.top() + 1.0) << "the handle is not at the number's edge";
            SUCCEED();
            return;
        }
    }

    FAIL() << "the handle is not on the rest";
}

/**
 * @TEST_CASE aSignHighAboveTheStaffMovesAlone
 * @details A time signature above the staff reaches higher than the first system usually stands below the top of
 *          the page; when its position changes, the system stays where it is, and only the time signature is marked
 */
TEST_F(Notation_EngravingPreviewTests, aSignHighAboveTheStaffMovesAlone)
{
    const MStyle style = baseStyle();
    const std::vector<EngravingPreviewRenderer::Override> overrides {
        { Sid::timeSigPlacement, PropertyValue(TimeSigPlacement::ABOVE_STAVES) },
    };
    auto renderer = laidOut("\\time 3/4 c''2.", style, overrides);
    ASSERT_TRUE(renderer);

    const double current = style.styleS(Sid::timeSigAboveY).val();
    const EngravingPreviewRenderer::Effect effect = renderer->effectOf(style, overrides, Sid::timeSigAboveY,
                                                                       PropertyValue(Spatium(current + 0.25)));

    ASSERT_FALSE(effect.changed.empty());
    EXPECT_TRUE(marksOnly(*renderer, effect, ElementType::TIMESIG))
        << "an item is marked which the position of the time signature cannot move";
}

/**
 * @TEST_CASE aMusicWithABreakHasASystemWidth
 * @details A music which ends a system is laid out with a width in staff spaces, or the break makes the
 *          system as wide as the page can be — unless it is shown on a whole page, whose systems are as wide as it
 */
TEST_F(Notation_EngravingPreviewTests, aMusicWithABreakHasASystemWidth)
{
    const QString pagesDir = QString::fromUtf8(ENGRAVING_OPTIONS_QML_DIR) + "/pages/";

    for (const char* name : EFFECT_TEST_PAGES) {
        const SourceBlock page = readPageSource(pagesDir + name + ".qml");

        for (const SourceBlock& section : page.children) {
            for (const auto& entry : optionsOf(section)) {
                const SourceBlock& option = *entry.first;
                const auto [music, systemWidth, showsPage] = musicInfoOf(option, entry.second, section, page);
                //! NOTE The systems of a page are as wide as the page
                if (music.contains("\\break") && !showsPage) {
                    EXPECT_GT(systemWidth, 0.0) << name << ": " << option.sid().toStdString()
                                                << " has a \\break but no systemWidth";
                }
            }
        }
    }
}

/**
 * @TEST_CASE activePreviewStyleOptionFollowsTheScore
 * @details Preview style defaults (such as turning off last-system stretching) do not overwrite the option the
 *          preview is currently showing, so changing that option updates the preview live
 */
TEST_F(Notation_EngravingPreviewTests, activePreviewStyleOptionFollowsTheScore)
{
    MStyle stretchedStyle = baseStyle();
    stretchedStyle.set(Sid::lastSystemFillLimit, 0.3);

    MStyle unstretchedStyle = baseStyle();
    unstretchedStyle.set(Sid::lastSystemFillLimit, 0.8);

    auto stretched = laidOut("c''4 d''4 e''4", stretchedStyle, {}, 38.0, false, Sid::lastSystemFillLimit);
    auto unstretched = laidOut("c''4 d''4 e''4", unstretchedStyle, {}, 38.0, false, Sid::lastSystemFillLimit);
    ASSERT_TRUE(stretched);
    ASSERT_TRUE(unstretched);

    EXPECT_GT(stretched->sizeInStaffSpaces().width(), 35.0);
    EXPECT_LT(unstretched->sizeInStaffSpaces().width(), 25.0);
}

/**
 * @TEST_CASE aPointOffsetIsProbedWithoutAHandle
 * @details A two-dimensional offset (P_TYPE::POINT) gets a probe so its preview washes the moved item,
 *          without creating a one-dimensional drag handle
 */
TEST_F(Notation_EngravingPreviewTests, aPointOffsetIsProbedWithoutAHandle)
{
    const MStyle style = baseStyle();
    const std::vector<EngravingPreviewRenderer::Override> overrides = {
        { Sid::showMeasureNumber, true },
        { Sid::measureNumberSystem, false },
        { Sid::measureNumberInterval, 1 }
    };

    const std::optional<PropertyValue> probe
        = EngravingPreviewRenderer::probeOf(style, overrides, Sid::measureNumberPosAbove);
    ASSERT_TRUE(probe.has_value());

    auto renderer = laidOut("c''4 c''4 | c''2 | c''2", style, overrides);
    ASSERT_TRUE(renderer);

    const EngravingPreviewRenderer::Effect effect
        = renderer->effectOf(style, overrides, Sid::measureNumberPosAbove, *probe);
    EXPECT_FALSE(effect.changed.empty());
    EXPECT_FALSE(effect.hasHandle);
    EXPECT_TRUE(marksOnly(*renderer, effect, ElementType::MEASURE_NUMBER));
}

/**
 * @TEST_CASE aTextStyleChoiceIsProbed
 * @details A TextStyleType style value gets a probe so its preview washes the text it styles
 */
TEST_F(Notation_EngravingPreviewTests, aTextStyleChoiceIsProbed)
{
    const MStyle style = baseStyle();
    const std::vector<EngravingPreviewRenderer::Override> overrides = {
        { Sid::showMeasureNumber, true },
        { Sid::measureNumberSystem, false },
        { Sid::measureNumberInterval, 1 }
    };

    const std::optional<PropertyValue> probe
        = EngravingPreviewRenderer::probeOf(style, overrides, Sid::measureNumberTextStyle);
    ASSERT_TRUE(probe.has_value());

    auto renderer = laidOut("c''4 c''4 | c''2 | c''2", style, overrides);
    ASSERT_TRUE(renderer);

    const EngravingPreviewRenderer::Effect effect
        = renderer->effectOf(style, overrides, Sid::measureNumberTextStyle, *probe);
    EXPECT_FALSE(effect.changed.empty());
    EXPECT_TRUE(marksOnly(*renderer, effect, ElementType::MEASURE_NUMBER));
}

/**
 * @TEST_CASE markedChangesSeparatesSystems
 * @details Horizontal carry-along checks stay within the same system: an item on system 1 does not take an
 *          unmoved item on system 2 as its predecessor
 */
TEST_F(Notation_EngravingPreviewTests, markedChangesSeparatesSystems)
{
    const auto item = [](ElementType type, int tick, int system, double x) {
        EngravingPreviewRenderer::Item i;
        i.type = type;
        i.track = 0;
        i.tick = tick;
        i.system = system;
        i.box = muse::RectF(x, system * 10.0, 1.0, 1.0);
        return i;
    };

    const std::vector<EngravingPreviewRenderer::Item> before = {
        item(ElementType::CLEF, 0, 0, 1.0),
        item(ElementType::CLEF, 1920, 1, 1.5),
        item(ElementType::NOTE, 0, 0, 3.0),
    };
    const std::vector<EngravingPreviewRenderer::Item> after = {
        item(ElementType::CLEF, 0, 0, 2.0),
        item(ElementType::CLEF, 1920, 1, 1.5),
        item(ElementType::NOTE, 0, 0, 4.0),
    };

    const EngravingPreviewRenderer::MarkedChanges marked = EngravingPreviewRenderer::markedChanges(before, after);
    ASSERT_EQ(marked.pairs.size(), 1u);
    EXPECT_EQ(marked.pairs.front().first.type, ElementType::CLEF);
    EXPECT_EQ(marked.pairs.front().first.system, 0);
}

/**
 * @TEST_CASE showHeaderMarksEachPageHeaderSeparately
 * @details Page headers painted on pages 2 and 3 get separate washes, not one band spanning both pages
 */
TEST_F(Notation_EngravingPreviewTests, showHeaderMarksEachPageHeaderSeparately)
{
    const MStyle style = baseStyle();
    auto renderer = laidOut("\\title \"Sonata\" c''1 \\pageBreak c''1 \\pageBreak c''1", style, {}, 0.0, true);
    ASSERT_TRUE(renderer);

    const std::optional<PropertyValue> probe = EngravingPreviewRenderer::probeOf(style, {}, Sid::showHeader);
    ASSERT_TRUE(probe.has_value());

    const EngravingPreviewRenderer::Effect effect = renderer->effectOf(style, {}, Sid::showHeader, *probe);
    EXPECT_EQ(effect.changed.size(), 2u);
    const std::vector<muse::RectF> pages = renderer->pagesInStaffSpaces();
    ASSERT_GE(pages.size(), 3u);
    for (const muse::RectF& box : effect.changed) {
        EXPECT_LT(box.width(), pages[1].width() * 0.5);
    }
}

/**
 * @TEST_CASE effectReportsAfterChangedForFlippedAndAddedItems
 * @details Flipping a placement puts the destination box in afterChanged (outside before's changed box),
 *          and toggling an off-by-default sign puts the newly appearing sign's box in afterChanged
 */
TEST_F(Notation_EngravingPreviewTests, effectReportsAfterChangedForFlippedAndAddedItems)
{
    const MStyle style = baseStyle();

    // Flipping lyrics from below to above: afterChanged lands above before's changed box
    {
        auto renderer = laidOut("c''4_\"Glo-\" d''4_\"ri-\" e''2_\"a\"", style);
        ASSERT_TRUE(renderer);
        const EngravingPreviewRenderer::Effect effect
            = renderer->effectOf(style, {}, Sid::lyricsPlacement, PropertyValue(PlacementV::ABOVE));
        ASSERT_FALSE(effect.changed.empty());
        ASSERT_FALSE(effect.afterChanged.empty());

        double minBeforeY = 1e9;
        for (const muse::RectF& box : effect.changed) {
            minBeforeY = std::min(minBeforeY, box.top());
        }
        double minAfterY = 1e9;
        for (const muse::RectF& box : effect.afterChanged) {
            minAfterY = std::min(minAfterY, box.top());
        }
        EXPECT_LT(minAfterY, minBeforeY - 3.0);
    }

    // Enabling an off-by-default measure number 1 puts the new number in afterChanged
    {
        const std::vector<EngravingPreviewRenderer::Override> overrides = {
            { Sid::showMeasureNumber, true },
            { Sid::measureNumberSystem, false },
            { Sid::measureNumberInterval, 1 }
        };
        auto renderer = laidOut("c''4 c''4 | c''2 | c''2", style, overrides);
        ASSERT_TRUE(renderer);
        const EngravingPreviewRenderer::Effect effect
            = renderer->effectOf(style, overrides, Sid::showMeasureNumberOne, PropertyValue(true));
        EXPECT_FALSE(effect.changed.empty());
        EXPECT_FALSE(effect.afterChanged.empty());
    }
}

/**
 * @TEST_CASE pictureOriginShiftKeepsUnmovedItemsAnchored
 * @details When a style change raises the top edge of the cropped picture, shifting by the origin delta
 *          keeps unmoved staff lines at the exact same screen coordinates
 */
TEST_F(Notation_EngravingPreviewTests, pictureOriginShiftKeepsUnmovedItemsAnchored)
{
    const MStyle style = baseStyle();
    //! NOTE High notes so the tie above them sits above the treble clef and moves the cropped top edge
    auto renderer = laidOut("a''2~ a''2", style);
    ASSERT_TRUE(renderer);

    const auto staffTop = [](const EngravingPreviewRenderer& r) -> double {
        for (const EngravingPreviewRenderer::Item& item : r.items()) {
            if (item.type == ElementType::STAFF_LINES) {
                return item.box.top();
            }
        }
        return -1.0;
    };

    const muse::PointF originBefore = renderer->pictureOriginInStaffSpaces();
    const double staffTopBefore = staffTop(*renderer);
    ASSERT_GE(staffTopBefore, 0.0);

    // Raise the tie significantly so the cropped picture top edge moves up on the page
    renderer->layout(style, { { Sid::tieMinShoulderHeight, PropertyValue(Spatium(2.2)) },
                              { Sid::tieMaxShoulderHeight, PropertyValue(Spatium(3.0)) } });

    const muse::PointF originAfter = renderer->pictureOriginInStaffSpaces();
    const double staffTopAfter = staffTop(*renderer);
    EXPECT_LT(originAfter.y(), originBefore.y() - 0.5);

    // Applying the origin delta brings the unmoved staff back to the exact pre-drag Y position
    const double anchoredStaffTop = (originAfter.y() - originBefore.y()) + staffTopAfter;
    EXPECT_NEAR(anchoredStaffTop, staffTopBefore, 0.01);
}

/**
 * @TEST_CASE probeOfRespectsMinimumStepAndAxis
 * @details probeOf never leaves [minimum, maximum], scales large-step spatium probes, and probes only the given
 *          axis of a P_TYPE::POINT so single-axis controls get a 1D vertical/horizontal drag handle
 */
TEST_F(Notation_EngravingPreviewTests, probeOfRespectsMinimumStepAndAxis)
{
    const MStyle style = baseStyle();

    // Tight-range REAL value (tremoloBarHeightScale default 0.02, range [0.005, 0.1]) stays strictly positive
    const std::optional<PropertyValue> tremProbe
        = EngravingPreviewRenderer::probeOf(style, {}, Sid::tremoloBarHeightScale, 0.1, 0.005, 0.005);
    ASSERT_TRUE(tremProbe.has_value());
    EXPECT_GE(tremProbe->toReal(), 0.005);
    EXPECT_LE(tremProbe->toReal(), 0.1);
    EXPECT_GT(tremProbe->toReal(), 0.02);

    // Single-axis POINT probe moves only Y and creates a vertical handle
    const std::optional<PropertyValue> lyricsProbe
        = EngravingPreviewRenderer::probeOf(style, {}, Sid::lyricsPosBelow, 100.0, 0.0, 0.05, "y");
    ASSERT_TRUE(lyricsProbe.has_value());
    const muse::PointF beforePt = style.styleV(Sid::lyricsPosBelow).value<muse::PointF>();
    const muse::PointF afterPt = lyricsProbe->value<muse::PointF>();
    EXPECT_DOUBLE_EQ(afterPt.x(), beforePt.x());
    EXPECT_NE(afterPt.y(), beforePt.y());

    auto lyricsRenderer = laidOut("c''4_\"Glo-\" d''4_\"ri-\" e''2_\"a\"", style);
    ASSERT_TRUE(lyricsRenderer);
    const EngravingPreviewRenderer::Effect lyricsEffect
        = lyricsRenderer->effectOf(style, {}, Sid::lyricsPosBelow, *lyricsProbe);
    EXPECT_FALSE(lyricsEffect.isEmpty());
    EXPECT_TRUE(lyricsEffect.hasHandle);
    EXPECT_DOUBLE_EQ(lyricsEffect.direction.x(), 0.0);
    EXPECT_DOUBLE_EQ(std::abs(lyricsEffect.direction.y()), 1.0);

    // Large-step SPATIUM value (lyricsDashMaxDistance default 16, step 1) steps proportionally instead of by 0.25
    const std::optional<PropertyValue> dashProbe
        = EngravingPreviewRenderer::probeOf(style, {}, Sid::lyricsDashMaxDistance, 99.99, 0.0, 1.0);
    ASSERT_TRUE(dashProbe.has_value());
    EXPECT_GE(std::abs(dashProbe->value<Spatium>().val() - 16.0), 3.0);
}

/**
 * @TEST_CASE curveControlPointChangeGetsHandle
 * @details Adjusting tie shoulder width moves Bezier control points horizontally without changing outer bbox edges,
 *          and still produces a horizontal drag handle anchored on the control point
 */
TEST_F(Notation_EngravingPreviewTests, curveControlPointChangeGetsHandle)
{
    const MStyle style = baseStyle();
    const std::vector<EngravingPreviewRenderer::Override> overrides = {
        { Sid::tieCurveByReferenceSpans, false }
    };
    auto renderer = laidOut("c''2~ c''2", style, overrides);
    ASSERT_TRUE(renderer);

    const double current = style.styleD(Sid::tieShoulderWidth);
    const EngravingPreviewRenderer::Effect effect
        = renderer->effectOf(style, overrides, Sid::tieShoulderWidth, PropertyValue(current + 0.2));
    EXPECT_FALSE(effect.isEmpty());
    EXPECT_TRUE(effect.hasHandle);
    EXPECT_DOUBLE_EQ(std::abs(effect.direction.x()), 1.0);
}

/**
 * @TEST_CASE everyTextStylePreviewRespondsToItsStyle
 * @details Every editable text style (all 69) has preview music in TextStylesPage.qml whose rendered picture
 *          changes when that text style's font size is modified
 */
TEST_F(Notation_EngravingPreviewTests, everyTextStylePreviewRespondsToItsStyle)
{
    const MStyle style = baseStyle();
    const QString path = QString::fromUtf8(ENGRAVING_OPTIONS_QML_DIR) + "/pages/TextStylesPage.qml";
    const SourceBlock page = readPageSource(path);
    ASSERT_EQ(page.type, QString("EoPage"));

    const QStringList& codes = textStyleSubPageCodes();
    const std::vector<TextStyleType>& types = editableTextStyles();
    ASSERT_EQ(static_cast<size_t>(codes.size()), types.size());

    std::map<QString, TextStyleType> codeToType;
    for (size_t i = 0; i < types.size(); ++i) {
        codeToType[codes.at(static_cast<qsizetype>(i))] = types[i];
    }

    size_t checked = 0;
    for (const SourceBlock& block : page.children) {
        if (block.type != "EoTextStyleMusic") {
            continue;
        }
        const QString code = SourceBlock::unquoted(block.property("styleCode").value_or(QString()));
        const auto it = codeToType.find(code);
        ASSERT_NE(it, codeToType.end()) << code.toStdString();

        const TextStyle* ts = textStyle(it->second);
        ASSERT_NE(ts, nullptr) << code.toStdString();
        Sid fontSizeSid = Sid::NOSTYLE;
        Sid symbolsScaleSid = Sid::NOSTYLE;
        for (const TextStyleProperty& prop : *ts) {
            if (prop.type == TextStylePropertyType::FontSize) {
                fontSizeSid = prop.sid;
            } else if (prop.type == TextStylePropertyType::MusicalSymbolsScale
                       && prop.sid != Sid::dummyMusicalSymbolsScale) {
                symbolsScaleSid = prop.sid;
            }
        }
        ASSERT_NE(fontSizeSid, Sid::NOSTYLE) << code.toStdString();

        const auto [music, systemWidth, showsPage] = musicInfoOf(block, nullptr, page, page);
        const std::vector<EngravingPreviewRenderer::Override> overrides = musicStyleOf(block, nullptr, page, page);

        auto renderer = laidOut(music, style, overrides, systemWidth, showsPage);
        ASSERT_NE(renderer, nullptr) << code.toStdString() << ": " << music.toStdString();

        const double currentSize = EngravingPreviewRenderer::valueOf(style, overrides, fontSizeSid).toReal();
        bool responds = !renderer->effectOf(style, overrides, fontSizeSid,
                                            PropertyValue(currentSize + 4.0), systemWidth).isEmpty();
        if (!responds && symbolsScaleSid != Sid::NOSTYLE) {
            // SMuFL-symbol text styles (ottava, pedal, harp-pedal-diagram) scale via musicalSymbolsScale
            const double currentScale = EngravingPreviewRenderer::valueOf(style, overrides, symbolsScaleSid).toReal();
            responds = !renderer->effectOf(style, overrides, symbolsScaleSid,
                                           PropertyValue(currentScale + 0.5), systemWidth).isEmpty();
        }
        EXPECT_TRUE(responds) << code.toStdString() << " preview does not respond to size/scale change";
        ++checked;
    }

    EXPECT_EQ(checked, types.size());
}
