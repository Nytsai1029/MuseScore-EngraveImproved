/*
 * SPDX-License-Identifier: GPL-3.0-only
 * MuseScore-Studio-CLA-applies
 *
 * MuseScore Studio
 * Music Composition & Notation
 *
 * Copyright (C) 2026 MuseScore Limited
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
#include "ateliercontextmodel.h"

#include <algorithm>
#include <cmath>
#include <initializer_list>
#include <vector>

#include <QFontDatabase>

#include "engraving/dom/mscore.h"
#include "engraving/types/symid.h"
#include "engraving/types/symnames.h"
#include "notation/inotation.h"
#include "notation/inotationstyle.h"

using namespace mu::appshell;
using namespace mu::notation;
using namespace mu::project;

namespace {
struct AtelierGlyphSpec {
    std::vector<mu::engraving::SymId> candidates;
    int repeatCount = 1;
    qreal preferredPixelSize = 20.0;
    qreal maxInkWidthRatio = 0.74;
    qreal maxInkHeightRatio = 0.70;
    qreal minInkHeight = 0.0;
    qreal maxInkHeight = 0.0;
    qreal letterSpacing = 0.0;

    AtelierGlyphSpec& repeat(int count) { repeatCount = count; return *this; }
    AtelierGlyphSpec& pixelSize(qreal size) { preferredPixelSize = size; return *this; }
    AtelierGlyphSpec& maxWidthRatio(qreal ratio) { maxInkWidthRatio = ratio; return *this; }
    AtelierGlyphSpec& maxHeightRatio(qreal ratio) { maxInkHeightRatio = ratio; return *this; }
    AtelierGlyphSpec& inkHeightRange(qreal minH, qreal maxH) { minInkHeight = minH; maxInkHeight = maxH; return *this; }
    AtelierGlyphSpec& maxInk(qreal maxH) { maxInkHeight = maxH; return *this; }
    AtelierGlyphSpec& spacing(qreal value) { letterSpacing = value; return *this; }
};

AtelierGlyphSpec glyphSpec(std::initializer_list<mu::engraving::SymId> candidates)
{
    return AtelierGlyphSpec { std::vector<mu::engraving::SymId>(candidates) };
}

static const std::unordered_map<std::string, AtelierGlyphSpec>& actionGlyphSpecs()
{
    using mu::engraving::SymId;

    static const std::unordered_map<std::string, AtelierGlyphSpec> SPECS = {
        { "note-longa", glyphSpec({ SymId::noteLongaDown, SymId::noteLongaUp, SymId::mensuralWhiteLonga }) },
        { "note-breve", glyphSpec({ SymId::noteDoubleWhole, SymId::metNoteDoubleWhole, SymId::noteheadDoubleWhole }) },
        { "pad-note-1", glyphSpec({ SymId::noteWhole, SymId::metNoteWhole, SymId::noteheadWhole }).pixelSize(22.0) },
        { "pad-note-2", glyphSpec({ SymId::noteHalfUp, SymId::metNoteHalfUp }) },
        { "pad-note-4", glyphSpec({ SymId::noteQuarterUp, SymId::metNoteQuarterUp }) },
        { "pad-note-8", glyphSpec({ SymId::note8thUp, SymId::metNote8thUp }) },
        { "pad-note-16", glyphSpec({ SymId::note16thUp, SymId::metNote16thUp }) },
        { "pad-note-32", glyphSpec({ SymId::note32ndUp, SymId::metNote32ndUp }) },
        { "pad-note-64", glyphSpec({ SymId::note64thUp, SymId::metNote64thUp }) },
        { "pad-note-128", glyphSpec({ SymId::note128thUp, SymId::metNote128thUp }) },
        { "pad-note-256", glyphSpec({ SymId::note256thUp, SymId::metNote256thUp }) },
        { "pad-note-512", glyphSpec({ SymId::note512thUp, SymId::metNote512thUp }) },
        { "pad-note-1024", glyphSpec({ SymId::note1024thUp, SymId::metNote1024thUp }) },

        { "pad-dot", glyphSpec({ SymId::augmentationDot, SymId::metAugmentationDot })
          .pixelSize(42.0).inkHeightRange(4.0, 5.2) },
        { "pad-dot2", glyphSpec({ SymId::augmentationDot, SymId::metAugmentationDot })
          .repeat(2).pixelSize(38.0).inkHeightRange(3.6, 4.8).spacing(2.5) },
        { "pad-dot3", glyphSpec({ SymId::augmentationDot, SymId::metAugmentationDot })
          .repeat(3).pixelSize(34.0).inkHeightRange(3.2, 4.4).spacing(2.0) },
        { "pad-dot4", glyphSpec({ SymId::augmentationDot, SymId::metAugmentationDot })
          .repeat(4).pixelSize(30.0).inkHeightRange(2.8, 4.0).spacing(1.5) },
        { "pad-rest", glyphSpec({ SymId::restQuarter }).pixelSize(22.0).maxHeightRatio(0.66) },

        { "flat2", glyphSpec({ SymId::accidentalDoubleFlat }).pixelSize(22.0).maxHeightRatio(0.66) },
        { "flat", glyphSpec({ SymId::accidentalFlat }).pixelSize(22.0).maxHeightRatio(0.66) },
        { "nat", glyphSpec({ SymId::accidentalNatural }).pixelSize(22.0).maxHeightRatio(0.66) },
        { "sharp", glyphSpec({ SymId::accidentalSharp }).pixelSize(22.0).maxHeightRatio(0.66) },
        { "sharp2", glyphSpec({ SymId::accidentalDoubleSharp }).pixelSize(26.0).maxHeightRatio(0.66).maxInk(9.5) },

        { "add-marcato", glyphSpec({ SymId::articMarcatoAbove }).pixelSize(28.0).maxHeightRatio(0.66).maxInk(10.5) },
        { "add-sforzato", glyphSpec({ SymId::articAccentAbove }).pixelSize(28.0).maxHeightRatio(0.66).maxInk(9.5) },
        { "add-tenuto", glyphSpec({ SymId::articTenutoAbove }).pixelSize(30.0).maxWidthRatio(0.48).maxHeightRatio(0.66) },
        { "add-staccato", glyphSpec({ SymId::articStaccatoAbove })
          .pixelSize(42.0).maxHeightRatio(0.66).inkHeightRange(4.0, 5.0) },
    };
    return SPECS;
}

static bool resolveGlyphSpec(const QString& actionOrSymName, AtelierGlyphSpec& outSpec)
{
    if (actionOrSymName.isEmpty()) {
        return false;
    }

    const std::string key = actionOrSymName.toStdString();
    const auto& specs = actionGlyphSpecs();
    auto it = specs.find(key);
    if (it != specs.end()) {
        outSpec = it->second;
        return true;
    }

    const mu::engraving::SymId symId = mu::engraving::SymNames::symIdByName(key);
    if (symId == mu::engraving::SymId::noSym) {
        return false;
    }

    outSpec = AtelierGlyphSpec { { symId } };
    return true;
}

static mu::engraving::SymId firstValidSym(const mu::engraving::IEngravingFontPtr& font,
                                          const std::vector<mu::engraving::SymId>& candidates)
{
    if (!font) {
        return mu::engraving::SymId::noSym;
    }

    for (mu::engraving::SymId id : candidates) {
        if (id != mu::engraving::SymId::noSym && font->isValid(id)) {
            return id;
        }
    }

    return mu::engraving::SymId::noSym;
}
}

AtelierContextModel::AtelierContextModel(QObject* parent)
    : QObject(parent), muse::Injectable(muse::iocCtxForQmlObject(this))
{
}

void AtelierContextModel::load()
{
    if (globalContext()) {
        globalContext()->currentProjectChanged().onNotify(this, [this]() {
            listenProject();
            emit projectChanged();
            emit projectModifiedChanged();
        });

        globalContext()->currentNotationChanged().onNotify(this, [this]() {
            listenNotation();
            emit notationChanged();
        });
    }

    listenProject();
    listenNotation();
}

void AtelierContextModel::listenProject()
{
    m_projectReceiver.disconnectAll();

    INotationProjectPtr project = globalContext() ? globalContext()->currentProject() : nullptr;
    if (!project) {
        return;
    }

    project->displayNameChanged().onNotify(&m_projectReceiver, [this]() {
        emit projectChanged();
    });

    project->needSave().notification.onNotify(&m_projectReceiver, [this]() {
        emit projectModifiedChanged();
    });
}

void AtelierContextModel::listenNotation()
{
    m_notationReceiver.disconnectAll();

    INotationPtr notation = globalContext() ? globalContext()->currentNotation() : nullptr;
    if (notation) {
        if (notation->style()) {
            notation->style()->styleChanged().onNotify(&m_notationReceiver, [this]() {
                updateMusicFont();
            });
        }

        if (notation->undoStack()) {
            notation->undoStack()->changesChannel().onReceive(&m_notationReceiver, [this](const mu::engraving::ScoreChanges& changes) {
                if (changes.changedStyleIdSet.count(mu::engraving::Sid::musicalSymbolFont)) {
                    updateMusicFont();
                }
            });
        }
    }

    updateMusicFont();
}

void AtelierContextModel::updateMusicFont()
{
    const mu::engraving::IEngravingFontPtr font = currentEngravingFont();
    const std::string newName = font ? font->name() : std::string();
    const QString newFamily = resolveQtFontFamily(font);

    if (newName == m_musicFontName && newFamily == m_musicFontFamily) {
        return;
    }

    m_musicFontName = newName;
    m_musicFontFamily = newFamily;
    emit musicFontChanged();
}

mu::engraving::IEngravingFontPtr AtelierContextModel::currentEngravingFont() const
{
    if (!engravingFonts()) {
        return nullptr;
    }

    std::string fontName = "Leland";
    INotationPtr notation = globalContext() ? globalContext()->currentNotation() : nullptr;
    if (notation && notation->style()) {
        const muse::String styleFont = notation->style()->styleValue(StyleId::musicalSymbolFont).value<muse::String>();
        if (!styleFont.empty()) {
            fontName = styleFont.toStdString();
        }
    }

    mu::engraving::IEngravingFontPtr font = engravingFonts()->fontByName(fontName);
    if (!font) {
        font = engravingFonts()->fallbackFont();
    }

    return font;
}

QString AtelierContextModel::resolveQtFontFamily(const mu::engraving::IEngravingFontPtr& font) const
{
    if (!font) {
        return QStringLiteral("Leland");
    }

    const QString family = QString::fromStdString(font->family());
    if (!family.isEmpty() && QFontDatabase::hasFamily(family)) {
        return family;
    }

    const std::string pathKey = font->fontPath().toStdString();
    if (!pathKey.empty()) {
        auto it = m_resolvedQtFamilies.find(pathKey);
        if (it != m_resolvedQtFamilies.end()) {
            return it->second;
        }

        QString resolved = family;
        const int fontId = QFontDatabase::addApplicationFont(font->fontPath().toQString());
        if (fontId != -1) {
            const QStringList families = QFontDatabase::applicationFontFamilies(fontId);
            if (!families.isEmpty()) {
                resolved = families.constFirst();
            }
        }

        m_resolvedQtFamilies.emplace(pathKey, resolved);
        return resolved;
    }

    return family.isEmpty() ? QStringLiteral("Leland") : family;
}

QString AtelierContextModel::musicFontFamily() const
{
    if (!m_musicFontFamily.isEmpty()) {
        return m_musicFontFamily;
    }

    return resolveQtFontFamily(currentEngravingFont());
}

QString AtelierContextModel::musicGlyph(const QString& actionOrSymName) const
{
    AtelierGlyphSpec spec;
    if (!resolveGlyphSpec(actionOrSymName, spec)) {
        return QString();
    }

    const mu::engraving::IEngravingFontPtr font = currentEngravingFont();
    const mu::engraving::SymId symId = firstValidSym(font, spec.candidates);
    if (symId == mu::engraving::SymId::noSym) {
        return QString();
    }

    const QString single = font->toString(symId).toQString();
    if (single.isEmpty()) {
        return QString();
    }

    return spec.repeatCount > 1 ? single.repeated(spec.repeatCount) : single;
}

QVariantMap AtelierContextModel::musicGlyphMetrics(const QString& actionOrSymName, qreal boxWidth, qreal boxHeight) const
{
    QVariantMap result;
    result.insert(QStringLiteral("valid"), false);

    AtelierGlyphSpec spec;
    if (!resolveGlyphSpec(actionOrSymName, spec)) {
        return result;
    }

    const mu::engraving::IEngravingFontPtr font = currentEngravingFont();
    const mu::engraving::SymId symId = firstValidSym(font, spec.candidates);
    if (symId == mu::engraving::SymId::noSym) {
        return result;
    }

    const QString single = font->toString(symId).toQString();
    if (single.isEmpty()) {
        return result;
    }

    const muse::RectF bb = font->bbox(symId, 1.0);
    if (!bb.isValid() || bb.width() <= 0.0 || bb.height() <= 0.0) {
        return result;
    }

    // SMuFL score fonts define 1 em = 4 staff spaces = 4 * SPATIUM20 in engraving units.
    static constexpr double UNITS_PER_EM = 4.0 * mu::engraving::SPATIUM20;
    const double gwEm = bb.width() / UNITS_PER_EM;
    const double ghEm = bb.height() / UNITS_PER_EM;
    const double advEm = std::max(font->advance(symId, 1.0), bb.width()) / UNITS_PER_EM;
    const double totalWEm = spec.repeatCount > 1
                            ? (spec.repeatCount - 1) * advEm + gwEm
                            : gwEm;

    double rawPx = spec.preferredPixelSize;
    if (spec.minInkHeight > 0.0 && ghEm > 0.0) {
        rawPx = std::max(rawPx, spec.minInkHeight / ghEm);
    }
    if (spec.maxInkHeight > 0.0 && ghEm > 0.0) {
        rawPx = std::min(rawPx, spec.maxInkHeight / ghEm);
    }

    const double maxInkW = std::max(4.0, boxWidth * spec.maxInkWidthRatio - (spec.repeatCount - 1) * spec.letterSpacing);
    const double maxInkH = std::max(4.0, boxHeight * spec.maxInkHeightRatio);
    if (totalWEm > 0.0) {
        rawPx = std::min(rawPx, maxInkW / totalWEm);
    }
    if (ghEm > 0.0) {
        rawPx = std::min(rawPx, maxInkH / ghEm);
    }

    // Round pixelSize first so ink center offsets match QML's integer font.pixelSize exactly.
    const int pixelSize = std::max(1, static_cast<int>(std::lround(rawPx)));
    const double pxPerUnit = static_cast<double>(pixelSize) / UNITS_PER_EM;
    const double inkLeft = bb.left() * pxPerUnit;
    const double inkRight = spec.repeatCount > 1
                            ? (spec.repeatCount - 1) * (advEm * pixelSize + spec.letterSpacing) + bb.right() * pxPerUnit
                            : bb.right() * pxPerUnit;
    const double inkTop = bb.top() * pxPerUnit;
    const double inkBottom = bb.bottom() * pxPerUnit;

    result.insert(QStringLiteral("valid"), true);
    result.insert(QStringLiteral("glyph"), spec.repeatCount > 1 ? single.repeated(spec.repeatCount) : single);
    result.insert(QStringLiteral("pixelSize"), pixelSize);
    result.insert(QStringLiteral("letterSpacing"), spec.letterSpacing);
    result.insert(QStringLiteral("inkCenterX"), (inkLeft + inkRight) * 0.5);
    result.insert(QStringLiteral("inkCenterY"), (inkTop + inkBottom) * 0.5);
    result.insert(QStringLiteral("inkWidth"), inkRight - inkLeft);
    result.insert(QStringLiteral("inkHeight"), inkBottom - inkTop);
    return result;
}

QVariantMap AtelierContextModel::tempoNoteDisplay(const QString& rawNoteSymbol) const
{
    using mu::engraving::SymId;

    QVariantMap result;
    result.insert(QStringLiteral("valid"), false);

    if (rawNoteSymbol.isEmpty()) {
        return result;
    }

    const mu::engraving::IEngravingFontPtr font = currentEngravingFont();
    if (!font) {
        return result;
    }

    const char16_t baseCode = rawNoteSymbol.at(0).unicode();
    const bool withDot = rawNoteSymbol.contains(QChar(static_cast<char16_t>(0xE1E7)));

    std::vector<SymId> candidates;
    bool isWhole = false;
    switch (baseCode) {
    case 0xE1D2:
        candidates = { SymId::noteWhole, SymId::metNoteWhole, SymId::noteheadWhole };
        isWhole = true;
        break;
    case 0xE1D3:
        candidates = { SymId::noteHalfUp, SymId::metNoteHalfUp };
        break;
    case 0xE1D5:
        candidates = { SymId::noteQuarterUp, SymId::metNoteQuarterUp };
        break;
    case 0xE1D7:
        candidates = { SymId::note8thUp, SymId::metNote8thUp };
        break;
    case 0xE1D9:
        candidates = { SymId::note16thUp, SymId::metNote16thUp };
        break;
    case 0xE1DB:
        candidates = { SymId::note32ndUp, SymId::metNote32ndUp };
        break;
    default:
        return result;
    }

    const SymId noteSym = firstValidSym(font, candidates);
    if (noteSym == SymId::noSym) {
        return result;
    }

    QString text = font->toString(noteSym).toQString();
    if (text.isEmpty()) {
        return result;
    }

    if (withDot) {
        const bool isMetNote = (noteSym == SymId::metNoteWhole
                                || noteSym == SymId::metNoteHalfUp
                                || noteSym == SymId::metNoteQuarterUp
                                || noteSym == SymId::metNote8thUp
                                || noteSym == SymId::metNote16thUp
                                || noteSym == SymId::metNote32ndUp);
        const std::vector<SymId> dotCandidates = isMetNote
                                                 ? std::vector<SymId>{ SymId::metAugmentationDot, SymId::augmentationDot }
                                                 : std::vector<SymId>{ SymId::augmentationDot, SymId::metAugmentationDot };
        const SymId dotSym = firstValidSym(font, dotCandidates);
        if (dotSym == SymId::noSym) {
            return result;
        }
        text += font->toString(dotSym).toQString();
    }

    int pixelSize = 16;
    if (!isWhole) {
        static constexpr double UNITS_PER_EM = 4.0 * mu::engraving::SPATIUM20;
        const double ghEm = font->bbox(noteSym, 1.0).height() / UNITS_PER_EM;
        if (ghEm > 0.0) {
            pixelSize = std::clamp(static_cast<int>(std::lround(16.0 / ghEm)), 14, 19);
        }
    }

    result.insert(QStringLiteral("valid"), true);
    result.insert(QStringLiteral("text"), text);
    result.insert(QStringLiteral("family"), musicFontFamily());
    result.insert(QStringLiteral("pixelSize"), pixelSize);
    return result;
}

bool AtelierContextModel::hasProject() const
{
    return globalContext() && globalContext()->currentProject() != nullptr;
}

QString AtelierContextModel::projectTitle() const
{
    INotationProjectPtr project = globalContext() ? globalContext()->currentProject() : nullptr;
    return project ? project->displayName() : QString();
}

bool AtelierContextModel::isProjectModified() const
{
    INotationProjectPtr project = globalContext() ? globalContext()->currentProject() : nullptr;
    return project && project->needSave().val;
}

QString AtelierContextModel::partName() const
{
    if (!globalContext()) {
        return QString();
    }

    INotationPtr notation = globalContext()->currentNotation();
    IMasterNotationPtr masterNotation = globalContext()->currentMasterNotation();

    if (!notation || !masterNotation || masterNotation->notation() == notation) {
        return QString();
    }

    return notation->name();
}

bool AtelierContextModel::devModeEnabled() const
{
    return globalConfiguration() && globalConfiguration()->devModeEnabled();
}
