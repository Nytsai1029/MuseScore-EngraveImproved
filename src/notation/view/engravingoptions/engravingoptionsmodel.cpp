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
#include "engravingoptionsmodel.h"

#include <algorithm>
#include <array>
#include <cstdint>
#include <set>
#include <unordered_map>
#include <utility>

#include <QCoreApplication>
#include <QHash>
#include <QMetaObject>
#include <QQmlEngine>

#include "engraving/dom/figuredbass.h"
#include "engraving/dom/masterscore.h"
#include "engraving/dom/score.h"
#include "engraving/dom/undo.h"
#include "engraving/iengravingfont.h"
#include "engraving/style/defaultstyle.h"
#include "engraving/style/style.h"
#include "engraving/style/textstyle.h"
#include "engraving/types/symnames.h"
#include "engraving/types/typesconv.h"
#include "io/file.h"
#include "io/fileinfo.h"
#include "translation.h"
#include "types/translatablestring.h"

#include "notation/inotation.h"
#include "notation/inotationelements.h"
#include "notation/inotationstyle.h"
#include "notation/internal/inotationundostack.h"

#include "../styledialog/styleuivalue.h"
#include "../styledialog/textstylepagecodes.h"
#include "linkedstylevalues.h"

#include "log.h"

using namespace mu::notation;
using namespace mu::engraving;

//! NOTE The dialog asks for the values by their names all the time (counting the changed values of all the pages),
//! and the style finds a name by going through all of them
static StyleId styleIdByName(const QString& name)
{
    static const QHash<QString, StyleId> IDS_BY_NAMES = []() {
        QHash<QString, StyleId> result;
        for (int i = static_cast<int>(StyleId::NOSTYLE) + 1; i < static_cast<int>(StyleId::STYLES); ++i) {
            const StyleId id = static_cast<StyleId>(i);
            result.insert(QString::fromLatin1(MStyle::valueName(id)), id);
        }
        return result;
    }();

    return IDS_BY_NAMES.value(name, StyleId::NOSTYLE);
}

//! NOTE The ids of the names which are style values; the other names are reported
static std::vector<StyleId> styleIdsByNames(const QStringList& names)
{
    std::vector<StyleId> ids;
    ids.reserve(names.size());

    for (const QString& name : names) {
        const StyleId id = styleIdByName(name);
        if (id == StyleId::NOSTYLE) {
            LOGE() << "no style value with the name: " << name;
            continue;
        }

        ids.push_back(id);
    }

    return ids;
}

//! NOTE Values kept by resetAllValues() (page layout, staff size, and notation-altering switches)
static const StyleIdSet& resetAllKeptValues()
{
    static const StyleIdSet KEPT_VALUES {
        StyleId::pageWidth,
        StyleId::pageHeight,
        StyleId::pagePrintableWidth,
        StyleId::pageEvenTopMargin,
        StyleId::pageEvenBottomMargin,
        StyleId::pageEvenLeftMargin,
        StyleId::pageOddTopMargin,
        StyleId::pageOddBottomMargin,
        StyleId::pageOddLeftMargin,
        StyleId::pageTwosided,
        StyleId::spatium,
        StyleId::concertPitch,
        StyleId::createMultiMeasureRests
    };

    return KEPT_VALUES;
}

EngravingOptionsModel::EngravingOptionsModel(QObject* parent)
    : QObject(parent), muse::Injectable(muse::iocCtxForQmlObject(this))
{
}

EngravingOptionsModel::~EngravingOptionsModel()
{
    if (isLoaded()) {
        endSession(false);
    }
}

bool EngravingOptionsModel::isLoaded() const
{
    return m_notation != nullptr;
}

bool EngravingOptionsModel::canApplyToAllParts() const
{
    return isLoaded() && style()->canApplyToAllParts();
}

int EngravingOptionsModel::revision() const
{
    return m_revision;
}

QString EngravingOptionsModel::userStylesPath() const
{
    return configuration()->userStylesPath().toQString();
}

bool EngravingOptionsModel::loadsFontDefaults() const
{
    return m_loadsFontDefaults;
}

void EngravingOptionsModel::setLoadsFontDefaults(bool loads)
{
    if (m_loadsFontDefaults == loads) {
        return;
    }

    m_loadsFontDefaults = loads;
    emit loadsFontDefaultsChanged();
}

bool EngravingOptionsModel::liveScoreSync() const
{
    return m_liveScoreSync;
}

void EngravingOptionsModel::setLiveScoreSync(bool live)
{
    if (m_liveScoreSync == live) {
        return;
    }

    m_liveScoreSync = live;
    emit liveScoreSyncChanged();

    if (m_liveScoreSync && isLoaded() && !m_pendingOverrides.empty()) {
        flushPendingChanges();
        emit statusNotice(muse::qtrc("notation/engravingoptions", "Pending changes applied to score"));
    }
}

int EngravingOptionsModel::pendingChangesCount() const
{
    return static_cast<int>(m_pendingOverrides.size());
}

QVariantMap EngravingOptionsModel::pendingOverrides() const
{
    return m_pendingUiOverrides;
}

void EngravingOptionsModel::applyPendingChanges()
{
    if (!isLoaded() || m_pendingOverrides.empty()) {
        return;
    }

    flushPendingChanges();
    emit statusNotice(muse::qtrc("notation/engravingoptions", "Pending changes applied to score"));
}

void EngravingOptionsModel::load()
{
    IF_ASSERT_FAILED(!isLoaded()) {
        return;
    }

    clearPendingChanges();

    m_notation = globalContext()->currentNotation();
    if (!m_notation) {
        return;
    }

    m_notation->undoStack()->prepareChanges(muse::TranslatableString("undoableAction", "Edit style"));

    style()->styleChanged().onNotify(this, [this]() {
        onStyleChanged();
    });

    emit isLoadedChanged();
}

void EngravingOptionsModel::accept()
{
    endSession(true);
}

void EngravingOptionsModel::reject()
{
    endSession(false);
}

void EngravingOptionsModel::endSession(bool accepted)
{
    if (!isLoaded()) {
        return;
    }

    if (accepted && !m_pendingOverrides.empty()) {
        flushPendingChanges();
    } else if (!accepted) {
        clearPendingChanges();
    }

    //! NOTE The notification of the end must not come back to the values of a session which is over
    const INotationPtr notation = m_notation;
    notation->style()->styleChanged().resetOnNotify(this);
    m_notation = nullptr;

    if (accepted) {
        notation->undoStack()->commitChanges();
    } else {
        notation->undoStack()->rollbackChanges();
    }

    notation->style()->styleChanged().notify();

    emit isLoadedChanged();
}

bool EngravingOptionsModel::contains(const QString& name) const
{
    return styleIdByName(name) != StyleId::NOSTYLE;
}

bool EngravingOptionsModel::isInStaffSpaces(const QString& name) const
{
    const StyleId id = styleIdByName(name);
    return id != StyleId::NOSTYLE && MStyle::valueType(id) == P_TYPE::SPATIUM;
}

QString EngravingOptionsModel::valueKind(const QString& name) const
{
    const StyleId id = styleIdByName(name);
    if (id == StyleId::NOSTYLE || !isLoaded()) {
        return QString();
    }

    if (MStyle::valueType(id) == P_TYPE::SPATIUM) {
        return QStringLiteral("spatium");
    }

    //! NOTE The interface has an alignment as a text (see styleValueToUi), but it is not edited as one
    if (MStyle::valueType(id) == P_TYPE::ALIGN) {
        return QStringLiteral("align");
    }

    //! NOTE By what the interface gets, so that an enumeration, which it gets as a number, is a number
    switch (styleValueToUi(id, style()->defaultStyleValue(id)).typeId()) {
    case QMetaType::Bool:
        return QStringLiteral("bool");
    case QMetaType::Int:
    case QMetaType::UInt:
    case QMetaType::LongLong:
    case QMetaType::ULongLong:
        return QStringLiteral("int");
    case QMetaType::Double:
    case QMetaType::Float:
        return QStringLiteral("real");
    case QMetaType::QString:
        return QStringLiteral("string");
    case QMetaType::QPointF:
        return QStringLiteral("point");
    case QMetaType::QSizeF:
        return QStringLiteral("size");
    case QMetaType::QColor:
        return QStringLiteral("color");
    default:
        break;
    }

    return QStringLiteral("other");
}

StyleItem* EngravingOptionsModel::item(const QString& name)
{
    if (!isLoaded()) {
        return nullptr;
    }

    const StyleId id = styleIdByName(name);
    if (id == StyleId::NOSTYLE) {
        LOGE() << "no style value with the name: " << name;
        return nullptr;
    }

    auto found = m_items.find(id);
    if (found != m_items.end()) {
        return found->second;
    }

    StyleItem* item = new StyleItem(this, styleValueToUi(id, effectiveStyleValue(id)),
                                    styleValueToUi(id, style()->defaultStyleValue(id)));

    //! NOTE The item is handed to QML by a method, which must not make QML its owner
    QQmlEngine::setObjectOwnership(item, QQmlEngine::CppOwnership);

    connect(item, &StyleItem::valueModified, this, [this, id](const QVariant& newValue) {
        if (isLoaded()) {
            setValue(id, styleValueFromUi(id, newValue));
        }
    });

    m_items.emplace(id, item);
    return item;
}

void EngravingOptionsModel::stageValue(StyleId id, const PropertyValue& value)
{
    const INotationStylePtr notationStyle = style();
    const QString key = QString::fromLatin1(MStyle::valueName(id));

    if (notationStyle && value == notationStyle->styleValue(id)) {
        m_pendingOverrides.erase(id);
        m_pendingOrder.erase(std::remove(m_pendingOrder.begin(), m_pendingOrder.end(), id), m_pendingOrder.end());
        m_pendingUiOverrides.remove(key);
        return;
    }

    const bool alreadyPresent = m_pendingOverrides.find(id) != m_pendingOverrides.end();
    m_pendingOverrides[id] = value;
    if (!alreadyPresent) {
        m_pendingOrder.push_back(id);
    }
    m_pendingUiOverrides.insert(key, styleValueToUi(id, value));
}

void EngravingOptionsModel::setValue(StyleId id, const PropertyValue& value)
{
    if (id == StyleId::musicalSymbolFont) {
        setMusicFont(value);
        return;
    }

    if (!m_liveScoreSync) {
        stageValue(id, value);
        for (const auto& [linkedId, linkedValue] : linkedStyleValues(id, value)) {
            stageValue(linkedId, linkedValue);
        }
        refreshItemsAndBumpRevision();
        emit pendingChangesChanged();
        return;
    }

    //! NOTE The value first: what comes with it is set after it, so that the chord list is read again with the
    //! preset which the new description file belongs to
    style()->setStyleValue(id, value);
    for (const auto& [linkedId, linkedValue] : linkedStyleValues(id, value)) {
        style()->setStyleValue(linkedId, linkedValue);
    }
}

//! NOTE The font of the musical symbols takes other values with it, as in the style dialog:
//! the font of the dynamics, unless it is chosen apart, and what the font recommends for the engraving
void EngravingOptionsModel::setMusicFont(const PropertyValue& fontName)
{
    const INotationStylePtr notationStyle = style();

    const auto write = [this, &notationStyle](StyleId id, const PropertyValue& val) {
        if (!m_liveScoreSync) {
            stageValue(id, val);
        } else {
            notationStyle->setStyleValue(id, val);
        }
    };

    if (!effectiveStyleValue(StyleId::dynamicsOverrideFont).toBool()) {
        write(StyleId::dynamicsFont, fontName);
    }

    if (m_loadsFontDefaults) {
        const IEngravingFontPtr font = engravingFonts()->fontByName(fontName.value<String>().toStdString());
        if (font) {
            for (const auto& [defaultId, defaultValue] : font->engravingDefaults()) {
                write(defaultId, defaultValue);
            }
        }
    }

    write(StyleId::musicalSymbolFont, fontName);

    if (!m_liveScoreSync) {
        refreshItemsAndBumpRevision();
        emit pendingChangesChanged();
    }
}

QVariantList EngravingOptionsModel::choices(const QString& list) const
{
    QVariantList result;

    const auto add = [&result](const QString& title, const QVariant& value) {
        result << QVariantMap { { "title", title }, { "value", value } };
    };

    if (list == "musicFonts" || list == "musicTextFonts") {
        for (const IEngravingFontPtr& font : engravingFonts()->fonts()) {
            const QString name = QString::fromStdString(font->name());

            if (list == "musicFonts") {
                add(name, name);
            } else {
                //! NOTE The value of the text font is the name of its family
                add(name + " Text", QString::fromStdString(font->family()) + " Text");
            }
        }
    } else if (list == "textStyles") {
        //! NOTE Every text style by its name, as the style dialog lists them for the text of measure numbers
        for (TextStyleType type : allTextStyles()) {
            add(TConv::userName(type).qTranslated(), static_cast<int>(type));
        }
    } else if (list == "dividerSymbols") {
        for (SymId id : { SymId::systemDivider, SymId::systemDividerLong, SymId::systemDividerExtraLong }) {
            add(SymNames::translatedUserNameForSymId(id).toQString(),
                QString(SymNames::nameForSymId(id).toQLatin1String()));
        }
    } else if (list == "figuredBassFonts") {
        bool hasCurrent = false;
        const QString currentFamily = isLoaded()
                                      ? effectiveStyleValue(StyleId::figuredBassFontFamily).value<String>().toQString()
                                      : QString();

        for (int i = 0;; ++i) {
            String family;
            String displayName;
            if (!FiguredBass::fontData(i, &family, &displayName, nullptr, nullptr)) {
                break;
            }
            const QString familyStr = family.toQString();
            const QString titleStr = displayName.isEmpty() ? familyStr : displayName.toQString();
            add(titleStr, familyStr);
            if (familyStr == currentFamily) {
                hasCurrent = true;
            }
        }

        if (result.isEmpty()) {
            add(QStringLiteral("MuseScore Figured Bass"), QStringLiteral("MScoreBC"));
            if (currentFamily == QLatin1String("MScoreBC")) {
                hasCurrent = true;
            }
        }

        if (!currentFamily.isEmpty() && !hasCurrent) {
            add(currentFamily, currentFamily);
        }
    } else {
        LOGE() << "no such list of choices: " << list;
    }

    return result;
}

QStringList EngravingOptionsModel::names() const
{
    QStringList result;
    for (int i = static_cast<int>(StyleId::NOSTYLE) + 1; i < static_cast<int>(StyleId::STYLES); ++i) {
        result << QString::fromLatin1(MStyle::valueName(static_cast<StyleId>(i)));
    }

    return result;
}

int EngravingOptionsModel::modifiedCount(const QStringList& names) const
{
    if (!isLoaded()) {
        return 0;
    }

    const INotationStylePtr notationStyle = style();
    int count = 0;

    for (const StyleId id : styleIdsByNames(names)) {
        if (effectiveStyleValue(id) != notationStyle->defaultStyleValue(id)) {
            ++count;
        }
    }

    return count;
}

QVariantMap EngravingOptionsModel::modifiedCountsByPage(const QVariantMap& sidsByPage) const
{
    QVariantMap result;
    if (!isLoaded()) {
        for (auto it = sidsByPage.cbegin(); it != sidsByPage.cend(); ++it) {
            result.insert(it.key(), 0);
        }
        return result;
    }

    std::array<uint8_t, static_cast<size_t>(StyleId::STYLES)> modifiedFlags {};
    const INotationStylePtr notationStyle = style();
    for (int i = static_cast<int>(StyleId::NOSTYLE) + 1; i < static_cast<int>(StyleId::STYLES); ++i) {
        const StyleId id = static_cast<StyleId>(i);
        if (effectiveStyleValue(id) != notationStyle->defaultStyleValue(id)) {
            modifiedFlags[static_cast<size_t>(i)] = 1;
        }
    }

    for (auto it = sidsByPage.cbegin(); it != sidsByPage.cend(); ++it) {
        int count = 0;
        const QStringList names = it.value().toStringList();
        for (const QString& name : names) {
            const StyleId id = styleIdByName(name);
            if (id != StyleId::NOSTYLE && modifiedFlags[static_cast<size_t>(id)]) {
                ++count;
            }
        }
        result.insert(it.key(), count);
    }

    return result;
}

QVariantMap EngravingOptionsModel::modifiedSidsMap() const
{
    QVariantMap result;
    if (!isLoaded()) {
        return result;
    }

    const INotationStylePtr notationStyle = style();
    for (int i = static_cast<int>(StyleId::NOSTYLE) + 1; i < static_cast<int>(StyleId::STYLES); ++i) {
        const StyleId id = static_cast<StyleId>(i);
        if (effectiveStyleValue(id) != notationStyle->defaultStyleValue(id)) {
            result.insert(QString::fromLatin1(MStyle::valueName(id)), true);
        }
    }

    return result;
}

int EngravingOptionsModel::resettableModifiedCount() const
{
    if (!isLoaded()) {
        return 0;
    }

    const INotationStylePtr notationStyle = style();
    const StyleIdSet& kept = resetAllKeptValues();
    int count = 0;

    for (int i = static_cast<int>(StyleId::NOSTYLE) + 1; i < static_cast<int>(StyleId::STYLES); ++i) {
        const StyleId id = static_cast<StyleId>(i);
        if (kept.count(id)) {
            continue;
        }
        if (effectiveStyleValue(id) != notationStyle->defaultStyleValue(id)) {
            ++count;
        }
    }

    return count;
}

QVariantList EngravingOptionsModel::textStyles() const
{
    QVariantList result;

    const std::vector<TextStyleType>& types = editableTextStyles();
    const QStringList& codes = textStyleSubPageCodes();
    IF_ASSERT_FAILED(codes.size() == static_cast<qsizetype>(types.size())) {
        return result;
    }

    const INotationStylePtr notationStyle = isLoaded() ? style() : nullptr;

    for (size_t i = 0; i < types.size(); ++i) {
        const TextStyleType type = types.at(i);
        const int userIndex = static_cast<int>(type) - static_cast<int>(TextStyleType::USER1);
        const bool isUser = type >= TextStyleType::USER1 && type <= TextStyleType::USER12;
        const QString nameSid = isUser ? QString("user%1Name").arg(userIndex + 1) : QString();

        const QString defaultName = TConv::userName(type).qTranslated();

        //! NOTE A user style is called by the name the score gives it, if any (as Score::getTextStyleUserName)
        QString name = notationStyle && isUser ? effectiveStyleValue(styleIdByName(nameSid)).value<String>().toQString()
                       : QString();
        if (name.isEmpty()) {
            name = defaultName;
        }

        int styleModified = 0;
        if (notationStyle) {
            if (isUser) {
                const StyleId nameId = styleIdByName(nameSid);
                if (nameId != StyleId::NOSTYLE
                    && effectiveStyleValue(nameId) != notationStyle->defaultStyleValue(nameId)) {
                    ++styleModified;
                }
            }
            if (const engraving::TextStyle* textStyle = engraving::textStyle(type)) {
                for (const engraving::TextStyleProperty& property : *textStyle) {
                    if (property.type == TextStylePropertyType::Undefined
                        || property.sid == Sid::NOSTYLE
                        || property.sid == Sid::dummyMusicalSymbolsScale) {
                        continue;
                    }
                    if (effectiveStyleValue(property.sid) != notationStyle->defaultStyleValue(property.sid)) {
                        ++styleModified;
                    }
                }
            }
            if (type == TextStyleType::TUPLET
                && effectiveStyleValue(Sid::tupletUseSymbols) != notationStyle->defaultStyleValue(Sid::tupletUseSymbols)) {
                ++styleModified;
            }
        }

        result << QVariantMap {
            { "type", static_cast<int>(type) },
            { "code", codes.at(static_cast<qsizetype>(i)) },
            { "name", name },
            { "defaultName", defaultName },
            { "nameSid", nameSid },
            { "modifiedCount", styleModified }
        };
    }

    return result;
}

QStringList EngravingOptionsModel::textStyleSids() const
{
    QStringList result;
    std::set<StyleId> seen;

    const auto addId = [&](StyleId id) {
        if (id != StyleId::NOSTYLE && id != Sid::dummyMusicalSymbolsScale && seen.insert(id).second) {
            result << QString::fromLatin1(MStyle::valueName(id));
        }
    };

    for (const TextStyleType type : editableTextStyles()) {
        if (type >= TextStyleType::USER1 && type <= TextStyleType::USER12) {
            const int userIndex = static_cast<int>(type) - static_cast<int>(TextStyleType::USER1);
            addId(styleIdByName(QString("user%1Name").arg(userIndex + 1)));
        }
        if (const engraving::TextStyle* textStyle = engraving::textStyle(type)) {
            for (const engraving::TextStyleProperty& property : *textStyle) {
                if (property.type == TextStylePropertyType::Undefined) {
                    continue;
                }
                addId(property.sid);
            }
        }
        if (type == TextStyleType::TUPLET) {
            addId(Sid::tupletUseSymbols);
        }
    }

    return result;
}

QVariantList EngravingOptionsModel::textStyleProperties(int textStyleType) const
{
    static const std::map<TextStylePropertyType, QString> PROPERTIES {
        { TextStylePropertyType::FontFace, "fontFace" },
        { TextStylePropertyType::FontSize, "fontSize" },
        { TextStylePropertyType::LineSpacing, "lineSpacing" },
        { TextStylePropertyType::LetterSpacing, "letterSpacing" },
        { TextStylePropertyType::SizeSpatiumDependent, "sizeSpatiumDependent" },
        { TextStylePropertyType::FontStyle, "fontStyle" },
        { TextStylePropertyType::Color, "color" },
        { TextStylePropertyType::TextAlign, "textAlign" },
        { TextStylePropertyType::Offset, "offset" },
        { TextStylePropertyType::FrameType, "frameType" },
        { TextStylePropertyType::FramePadding, "framePadding" },
        { TextStylePropertyType::FrameWidth, "frameWidth" },
        { TextStylePropertyType::FrameRound, "frameRound" },
        { TextStylePropertyType::FrameBorderColor, "frameBorderColor" },
        { TextStylePropertyType::FrameFillColor, "frameFillColor" },
        { TextStylePropertyType::MusicalSymbolsScale, "musicalSymbolsScale" },
        { TextStylePropertyType::Position, "position" }
    };

    QVariantList result;
    const engraving::TextStyle* textStyle = engraving::textStyle(static_cast<TextStyleType>(textStyleType));
    if (!textStyle) {
        return result;
    }

    for (const engraving::TextStyleProperty& property : *textStyle) {
        const auto name = PROPERTIES.find(property.type);
        //! NOTE Most styles give their musical symbols a scale which nothing reads (dummyMusicalSymbolsScale)
        if (name == PROPERTIES.end() || property.sid == Sid::dummyMusicalSymbolsScale) {
            continue;
        }

        result << QVariantMap {
            { "property", name->second },
            { "sid", QString::fromLatin1(MStyle::valueName(property.sid)) }
        };
    }

    return result;
}

QVariantList EngravingOptionsModel::metaTags() const
{
    QVariantList result;

    const INotationPtr notation = m_notation ? m_notation : globalContext()->currentNotation();
    if (!notation || !notation->elements()) {
        return result;
    }

    const engraving::Score* score = notation->elements()->msScore();
    if (!score) {
        return result;
    }

    const auto addTags = [&result](const std::map<muse::String, muse::String>& tags) {
        for (const auto& tag : tags) {
            result.append(QVariantMap {
                { "tag", tag.first.toQString() },
                { "value", tag.second.empty() ? QStringLiteral("-") : tag.second.toQString() }
            });
        }
    };

    if (!score->isMaster()) {
        addTags(score->masterScore()->metaTags());
    }
    addTags(score->metaTags());

    return result;
}

void EngravingOptionsModel::resetValues(const QStringList& names)
{
    if (!isLoaded()) {
        return;
    }

    //! NOTE A value which is reset is chosen again as its default is: what comes with it is set too (the file of
    //! the default preset of the chord symbols)
    const std::vector<StyleId> ids = styleIdsByNames(names);

    if (!m_liveScoreSync) {
        const INotationStylePtr notationStyle = style();
        for (const StyleId id : ids) {
            const PropertyValue defVal = notationStyle->defaultStyleValue(id);
            stageValue(id, defVal);
            for (const auto& [linkedId, linkedValue] : linkedStyleValues(id, defVal)) {
                stageValue(linkedId, linkedValue);
            }
        }
        refreshItemsAndBumpRevision();
        emit pendingChangesChanged();
        return;
    }

    style()->resetStyleValues(ids);
    for (const StyleId id : ids) {
        for (const auto& [linkedId, linkedValue] : linkedStyleValues(id, style()->defaultStyleValue(id))) {
            style()->setStyleValue(linkedId, linkedValue);
        }
    }
}

void EngravingOptionsModel::resetAllValues()
{
    if (!isLoaded()) {
        return;
    }

    if (!m_liveScoreSync) {
        const INotationStylePtr notationStyle = style();
        const StyleIdSet& kept = resetAllKeptValues();
        for (int i = static_cast<int>(StyleId::NOSTYLE) + 1; i < static_cast<int>(StyleId::STYLES); ++i) {
            const StyleId id = static_cast<StyleId>(i);
            if (kept.count(id)) {
                continue;
            }
            const PropertyValue defVal = notationStyle->defaultStyleValue(id);
            if (effectiveStyleValue(id) != defVal) {
                stageValue(id, defVal);
            }
        }
        refreshItemsAndBumpRevision();
        emit pendingChangesChanged();
        return;
    }

    style()->resetAllStyleValues(resetAllKeptValues());
}

void EngravingOptionsModel::applyToAllParts()
{
    if (!isLoaded()) {
        return;
    }

    if (!m_pendingOverrides.empty()) {
        flushPendingChanges();
    }

    style()->applyToAllParts();
    emit statusNotice(muse::qtrc("notation/engravingoptions", "Applied to all parts"));
}

bool EngravingOptionsModel::loadStyleFile()
{
    if (!isLoaded() || !interactive()) {
        return false;
    }

    const muse::io::path_t dir = configuration() ? configuration()->userStylesPath() : muse::io::path_t();
    const std::string filterName = muse::trc("notation", "MuseScore style files");
    const std::vector<std::string> filter = { filterName + " (*.mss)" };

    const muse::io::path_t path = interactive()->selectOpeningFileSync(
        muse::trc("notation", "Load style"), dir, filter);
    if (path.empty()) {
        return false;
    }

    muse::io::File validationFile(path);
    if (!validationFile.open(muse::io::IODevice::ReadOnly) || !MStyle::isValid(&validationFile)) {
        interactive()->error(muse::trc("notation", "The style file could not be loaded."),
                             validationFile.errorString());
        return false;
    }
    validationFile.close();

    if (loadStyleFromPath(path.toQString(), false)) {
        emit statusNotice(muse::qtrc("notation/engravingoptions", "Style loaded"));
        return true;
    }

    auto promise = interactive()->warning(
        muse::trc("notation",
                  "Since this style file is from a different version of MuseScore Studio, your score is not guaranteed to display correctly."),
        muse::trc("notation", "Click OK to load anyway."),
        { muse::IInteractive::Button::Ok, muse::IInteractive::Button::Cancel },
        muse::IInteractive::Button::Ok);

    promise.onResolve(this, [this, path](const muse::IInteractive::Result& res) {
        if (isLoaded() && res.isButton(muse::IInteractive::Button::Ok)) {
            if (loadStyleFromPath(path.toQString(), true)) {
                emit statusNotice(muse::qtrc("notation/engravingoptions", "Style loaded"));
            }
        }
    });

    return false;
}

bool EngravingOptionsModel::loadStyleFromPath(const QString& path, bool allowAnyVersion)
{
    if (!isLoaded() || path.isEmpty()) {
        return false;
    }

    muse::io::File file { muse::io::path_t(path) };
    if (!file.open(muse::io::IODevice::ReadOnly)) {
        LOGE() << "cannot open style file: " << path;
        return false;
    }

    MStyle loadedStyle = effectiveStyle();
    const bool ok = loadedStyle.read(&file, allowAnyVersion);
    file.close();
    if (!ok) {
        return false;
    }

    if (!m_liveScoreSync) {
        for (int i = static_cast<int>(StyleId::NOSTYLE) + 1; i < static_cast<int>(StyleId::STYLES); ++i) {
            const StyleId id = static_cast<StyleId>(i);
            stageValue(id, loadedStyle.styleV(id));
        }
        refreshItemsAndBumpRevision();
        emit pendingChangesChanged();
        return true;
    }

    //! NOTE Apply inside the already-active "Edit style" undo transaction so Cancel rolls back
    //! cleanly and OK commits everything as one atomic undo step (never call NotationStyle::loadStyle).
    if (Score* score = currentScore()) {
        score->undo(new engraving::ChangeStyle(score, loadedStyle, false));
        score->update();
        style()->styleChanged().notify();
        return true;
    }

    const INotationStylePtr notationStyle = style();
    for (int i = static_cast<int>(StyleId::NOSTYLE) + 1; i < static_cast<int>(StyleId::STYLES); ++i) {
        const StyleId id = static_cast<StyleId>(i);
        const PropertyValue nextValue = loadedStyle.styleV(id);
        if (nextValue != notationStyle->styleValue(id)) {
            notationStyle->setStyleValue(id, nextValue);
        }
    }
    onStyleChanged();
    return true;
}

bool EngravingOptionsModel::saveStyleFile()
{
    if (!isLoaded() || !interactive()) {
        return false;
    }

    const muse::io::path_t dir = configuration() ? configuration()->userStylesPath() : muse::io::path_t();
    const std::string filterName = muse::trc("notation", "MuseScore style file");
    const std::vector<std::string> filter = { filterName + " (*.mss)" };

    const muse::io::path_t path = interactive()->selectSavingFileSync(
        muse::trc("notation", "Save style"), dir, filter);
    if (path.empty()) {
        return false;
    }

    if (!saveStyleToPath(path.toQString())) {
        interactive()->error(muse::trc("notation", "The style file could not be saved."),
                             muse::trc("notation", "An error occurred."));
        return false;
    }

    emit statusNotice(muse::qtrc("notation/engravingoptions", "Style saved"));
    return true;
}

bool EngravingOptionsModel::saveStyleToPath(const QString& path) const
{
    if (!isLoaded() || path.isEmpty()) {
        return false;
    }

    muse::io::FileInfo info { muse::io::path_t(path) };
    const muse::io::path_t targetPath = info.suffix().isEmpty()
                                        ? muse::io::path_t(info.filePath() + u".mss")
                                        : muse::io::path_t(info.filePath());

    if (m_pendingOverrides.empty() && currentScore()) {
        return style()->saveStyle(targetPath);
    }

    muse::io::File outFile(targetPath);
    if (!outFile.open(muse::io::IODevice::WriteOnly)) {
        LOGE() << "failed to open style file for writing: " << targetPath;
        return false;
    }

    MStyle st = effectiveStyle();
    const bool ok = st.write(&outFile);
    outFile.close();
    return ok;
}

bool EngravingOptionsModel::saveAsDefaultStyle()
{
    if (!isLoaded() || !interactive() || !configuration()) {
        return false;
    }

    const bool isPart = canApplyToAllParts();
    muse::io::path_t suggested = isPart ? configuration()->partStyleFilePath() : configuration()->defaultStyleFilePath();
    if (suggested.empty()) {
        const muse::io::path_t baseDir = configuration()->userStylesPath();
        suggested = baseDir.appendingComponent(isPart ? "part-default.mss" : "default.mss");
    }

    const std::string filterName = muse::trc("notation", "MuseScore style file");
    const std::vector<std::string> filter = { filterName + " (*.mss)" };

    const muse::io::path_t selected = interactive()->selectSavingFileSync(
        muse::trc("notation/engravingoptions", "Save as default style"), suggested, filter);
    if (selected.empty()) {
        return false;
    }

    muse::io::FileInfo info(selected);
    const muse::io::path_t targetPath = info.suffix().isEmpty()
                                        ? muse::io::path_t(info.filePath() + u".mss")
                                        : muse::io::path_t(info.filePath());

    if (!saveStyleToPath(targetPath.toQString())) {
        interactive()->error(muse::trc("notation", "The style file could not be saved."),
                             muse::trc("notation", "An error occurred."));
        return false;
    }

    if (isPart) {
        configuration()->setPartStyleFilePath(targetPath);
    } else {
        configuration()->setDefaultStyleFilePath(targetPath);
    }

    emit statusNotice(muse::qtrc("notation/engravingoptions", "Saved as default style"));
    return true;
}

void EngravingOptionsModel::openPageSettings()
{
    if (!dispatcher()) {
        return;
    }

    const auto dispatchPtr = dispatcher();
    if (QCoreApplication* app = QCoreApplication::instance()) {
        QMetaObject::invokeMethod(app, [dispatchPtr]() {
            if (dispatchPtr) {
                dispatchPtr->dispatch("page-settings");
            }
        }, Qt::QueuedConnection);
    } else {
        dispatchPtr->dispatch("page-settings");
    }
}

void EngravingOptionsModel::openClassicStyleDialog()
{
    if (!dispatcher()) {
        return;
    }

    const auto dispatchPtr = dispatcher();
    if (QCoreApplication* app = QCoreApplication::instance()) {
        QMetaObject::invokeMethod(app, [dispatchPtr]() {
            if (dispatchPtr) {
                dispatchPtr->dispatch("edit-style-classic");
            }
        }, Qt::QueuedConnection);
    } else {
        dispatchPtr->dispatch("edit-style-classic");
    }
}

INotationStylePtr EngravingOptionsModel::style() const
{
    return m_notation ? m_notation->style() : nullptr;
}

Score* EngravingOptionsModel::currentScore() const
{
    if (!m_notation || !m_notation->elements()) {
        return nullptr;
    }

    return m_notation->elements()->msScore();
}

MStyle EngravingOptionsModel::effectiveStyle() const
{
    MStyle result = currentScore() ? currentScore()->style() : DefaultStyle::defaultStyle();

    if (!currentScore() && isLoaded()) {
        const INotationStylePtr notationStyle = style();
        for (int i = static_cast<int>(StyleId::NOSTYLE) + 1; i < static_cast<int>(StyleId::STYLES); ++i) {
            const StyleId id = static_cast<StyleId>(i);
            result.set(id, notationStyle->styleValue(id));
        }
    }

    for (const auto& [id, value] : m_pendingOverrides) {
        result.set(id, value);
    }

    return result;
}

PropertyValue EngravingOptionsModel::effectiveStyleValue(StyleId id) const
{
    const auto pending = m_pendingOverrides.find(id);
    if (pending != m_pendingOverrides.end()) {
        return pending->second;
    }

    return isLoaded() ? style()->styleValue(id) : PropertyValue();
}

void EngravingOptionsModel::flushPendingChanges()
{
    if (!isLoaded() || m_pendingOverrides.empty()) {
        return;
    }

    const auto overrides = std::move(m_pendingOverrides);
    const auto order = std::move(m_pendingOrder);
    m_pendingOverrides.clear();
    m_pendingOrder.clear();
    m_pendingUiOverrides.clear();

    const INotationStylePtr notationStyle = style();

    if (Score* score = currentScore()) {
        std::unordered_map<Sid, PropertyValue> batch;
        std::vector<StyleId> orderedSpecial;

        for (const StyleId id : order) {
            const auto it = overrides.find(id);
            if (it == overrides.end()) {
                continue;
            }
            if (id == StyleId::concertPitch || id == StyleId::chordStyle
                || id == StyleId::chordDescriptionFile || id == StyleId::musicalSymbolFont) {
                orderedSpecial.push_back(id);
            } else {
                batch.emplace(id, it->second);
            }
        }

        if (!batch.empty()) {
            score->undoChangeStyleValues(std::move(batch));
            score->update();
            notationStyle->styleChanged().notify();
        }

        for (const StyleId id : orderedSpecial) {
            const auto it = overrides.find(id);
            if (it != overrides.end()) {
                notationStyle->setStyleValue(id, it->second);
            }
        }
    } else {
        for (const StyleId id : order) {
            const auto it = overrides.find(id);
            if (it != overrides.end()) {
                notationStyle->setStyleValue(id, it->second);
            }
        }
    }

    emit pendingChangesChanged();
}

void EngravingOptionsModel::clearPendingChanges()
{
    const bool hadPending = !m_pendingOverrides.empty();
    m_pendingOverrides.clear();
    m_pendingOrder.clear();
    m_pendingUiOverrides.clear();
    if (hadPending) {
        emit pendingChangesChanged();
    }
}

void EngravingOptionsModel::refreshItemsAndBumpRevision()
{
    for (const auto& [id, item] : m_items) {
        item->setValue(styleValueToUi(id, effectiveStyleValue(id)));
    }

    ++m_revision;
    emit revisionChanged();
}

void EngravingOptionsModel::onStyleChanged()
{
    refreshItemsAndBumpRevision();
}
