/*
 * SPDX-License-Identifier: GPL-3.0-only
 * MuseScore-Studio-CLA-applies
 *
 * MuseScore Studio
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
#include "usersymbolsettingsmodel.h"

#include <algorithm>

#include "dataformatter.h"
#include "translation.h"
#include "types/uri.h"

#include "engraving/dom/musicshape.h"
#include "engraving/dom/symbol.h"
#include "engraving/dom/textlinebase.h"
#include "engraving/symbols/symbolinsertion.h"
#include "engraving/symbols/symbollibrary.h"

using namespace mu::inspector;
using namespace mu::engraving;

UserSymbolSettingsModel::UserSymbolSettingsModel(QObject* parent, IElementRepositoryService* repository)
    : AbstractInspectorModel(parent, repository)
{
    setModelType(InspectorModelType::TYPE_USER_SYMBOL);
    setTitle(muse::qtrc("inspector", "Symbol"));
    setIcon(muse::ui::IconCode::Code::TRIANGLE_SYMBOL);
    createProperties();
}

void UserSymbolSettingsModel::createProperties()
{
    m_placement = buildPropertyItem(Pid::PLACEMENT);
    m_size = buildPropertyItem(Pid::SYMBOLS_SIZE, [this](const Pid pid, const QVariant& newValue) {
        onPropertyValueChanged(pid, newValue.toDouble() / 100);
    });
    m_angle = buildPropertyItem(Pid::SYMBOL_ANGLE);
    m_lineText = buildPropertyItem(Pid::BEGIN_TEXT, [this](const Pid, const QVariant& newValue) {
        setLineText(SymbolLineBody::withPrimes(newValue.toString()));
    }, nullptr, [this](const Pid) { setLineText(String()); });
    m_lineAnchor = buildPropertyItem(Pid::ANCHOR, [this](const Pid, const QVariant& newValue) {
        attachLines(newValue.toInt() == int(Spanner::Anchor::NOTE) ? SymbolDefinition::Anchor::Note : SymbolDefinition::Anchor::Beat);
    });
    m_isAutoHeight = buildPropertyItem(Pid::SHAPE_AUTO_HEIGHT);
    m_continuation = buildPropertyItem(Pid::BOX_TICKS, [this](const Pid, const QVariant& newValue) {
        setContinuation(newValue.toInt());
    }, nullptr, [this](const Pid) { setContinuation(0); });
}

QList<EngravingItem*> UserSymbolSettingsModel::elementsOf(ElementType type) const
{
    QList<EngravingItem*> result;
    for (EngravingItem* item : m_elementList) {
        if (item->type() == type) {
            result << item;
        }
    }
    return result;
}

void UserSymbolSettingsModel::requestElements()
{
    m_elementList.clear();
    for (const ElementType type : { ElementType::SYMBOL, ElementType::TEXTLINE, ElementType::NOTELINE, ElementType::MUSIC_SHAPE }) {
        for (EngravingItem* item : m_repository->findElementsByType(type)) {
            if ((item->isMusicShape() || !symbolDefinitionIdOf(item).empty()) && !m_elementList.contains(item)) {
                m_elementList << item;
            }
        }
    }
}

void UserSymbolSettingsModel::loadProperties()
{
    m_definition = m_elementList.empty() ? nullptr : symbolDefinitionOf(m_elementList.front());
    const bool isOneDefinition = std::all_of(m_elementList.cbegin(), m_elementList.cend(), [this](const EngravingItem* item) {
        return symbolDefinitionOf(item) == m_definition;
    });
    if (!isOneDefinition) {
        m_definition = nullptr;
    }

    const QList<EngravingItem*> symbols = elementsOf(ElementType::SYMBOL);
    const QList<EngravingItem*> beatLines = elementsOf(ElementType::TEXTLINE);
    QList<EngravingItem*> onBeats = beatLines;
    for (EngravingItem* symbol : symbols) {
        if (symbol->parentItem() && symbol->parentItem()->isSegment()) {
            onBeats << symbol;
        }
    }
    loadPropertyItem(m_placement, onBeats);
    m_placement->setIsVisible(!onBeats.empty());

    loadPropertyItem(m_size, symbols, [](const QVariant& value) -> QVariant {
        return muse::DataFormatter::roundDouble(value.toDouble()) * 100;
    });
    m_size->setIsVisible(!symbols.empty());
    loadPropertyItem(m_angle, symbols);
    m_angle->setIsVisible(!symbols.empty());

    const QList<EngravingItem*> lines = beatLines + elementsOf(ElementType::NOTELINE);
    QVariant text;
    bool hasOwnText = false;
    for (EngravingItem* item : lines) {
        const TextLineBase* line = toTextLineBase(item);
        const QString shown = line->middleText();
        hasOwnText = hasOwnText || !line->beginText().empty();
        if (item != lines.front() && text != QVariant(shown)) {
            text = QVariant();
            break;
        }
        text = shown;
    }
    m_lineText->updateCurrentValue(text);
    m_lineText->setIsEnabled(!lines.empty());
    m_lineText->setIsVisible(!lines.empty());
    m_lineText->setIsModified(hasOwnText);

    loadPropertyItem(m_lineAnchor, lines);
    m_lineAnchor->setIsVisible(!lines.empty());
    m_lineAnchor->setIsModified(false);

    QList<EngravingItem*> boxes = elementsOf(ElementType::MUSIC_SHAPE);
    boxes.removeIf([](const EngravingItem* item) { return !toMusicShape(item)->isBox(); });
    loadPropertyItem(m_isAutoHeight, boxes);
    m_isAutoHeight->setIsVisible(!boxes.empty());

    QVariant measures;
    for (const EngravingItem* box : boxes) {
        const int count = toMusicShape(box)->continuationMeasures();
        if (box != boxes.front() && measures != QVariant(count)) {
            measures = QVariant();
            break;
        }
        measures = count;
    }
    m_continuation->updateCurrentValue(measures);
    m_continuation->setIsEnabled(!boxes.empty());
    m_continuation->setIsVisible(!boxes.empty());
    m_continuation->setIsModified(measures.toInt() > 0);

    emit stateChanged();
}

void UserSymbolSettingsModel::onNotationChanged(const PropertyIdSet&, const StyleIdSet&)
{
    // Another definition, or an edge that was dragged, changes several of them
    loadProperties();
}

void UserSymbolSettingsModel::resetProperties()
{
    for (PropertyItem* item : { m_placement, m_size, m_angle, m_lineText, m_isAutoHeight }) {
        if (item->isVisible()) {
            item->resetToDefault();
        }
    }
    resetForm();
}

//---------------------------------------------------------
//   Changes that take more than a property
//---------------------------------------------------------

//! With an empty text, the line shows the one of its definition
void UserSymbolSettingsModel::setLineText(const String& text)
{
    beginCommand(muse::TranslatableString("undoableAction", "Change text of line"));
    for (EngravingItem* item : elementsOf(ElementType::TEXTLINE) + elementsOf(ElementType::NOTELINE)) {
        item->undoChangeProperty(Pid::BEGIN_TEXT, text);
    }
    updateNotation();
    endCommand();
    loadProperties();
}

void UserSymbolSettingsModel::attachLines(SymbolDefinition::Anchor anchor)
{
    std::vector<EngravingItem*> attached;
    beginCommand(muse::TranslatableString("undoableAction", "Attach line"));
    for (EngravingItem* line : elementsOf(ElementType::TEXTLINE) + elementsOf(ElementType::NOTELINE)) {
        if (TextLineBase* other = SymbolInsertion::attachLine(static_cast<TextLineBase*>(line), anchor)) {
            attached.push_back(other);
        }
    }
    updateNotation();
    endCommand();

    // The lines are other ones now
    std::vector<EngravingItem*> segments;
    for (EngravingItem* line : attached) {
        if (!toSpanner(line)->segmentsEmpty()) {
            segments.push_back(toSpanner(line)->frontSegment());
        }
    }
    if (!segments.empty()) {
        currentNotation()->interaction()->select(segments);
    } else {
        loadProperties();
    }
}

void UserSymbolSettingsModel::setContinuation(int measures)
{
    beginCommand(muse::TranslatableString("undoableAction", "Change how long a box goes on"));
    for (EngravingItem* item : elementsOf(ElementType::MUSIC_SHAPE)) {
        if (toMusicShape(item)->isBox()) {
            toMusicShape(item)->undoSetContinuationMeasures(measures);
        }
    }
    updateNotation();
    endCommand();
    loadProperties();
}

static Pid formPropertyOf(const EngravingItem* item)
{
    return item->isMusicShape() ? Pid::SHAPE_POINTS : item->isSymbol() ? Pid::END : Pid::LINE_PROFILE;
}

bool UserSymbolSettingsModel::hasOwnForm() const
{
    return std::any_of(m_elementList.cbegin(), m_elementList.cend(), [](const EngravingItem* item) {
        const Pid pid = formPropertyOf(item);
        return pid != Pid::END && !item->getProperty(pid).value<String>().empty();
    });
}

void UserSymbolSettingsModel::resetForm()
{
    if (!hasOwnForm()) {
        return;
    }
    beginCommand(muse::TranslatableString("undoableAction", "Reset shape"));
    for (EngravingItem* item : m_elementList) {
        const Pid pid = formPropertyOf(item);
        if (pid != Pid::END) {
            item->undoResetProperty(pid);
        }
    }
    updateNotation();
    endCommand();
    loadProperties();
}

void UserSymbolSettingsModel::editSymbol(bool isOnlySelected)
{
    if (!m_definition) {
        return;
    }
    muse::UriQuery uri("musescore://symbols/editor");
    uri.addParam("symbolId", muse::Val(m_definition->id.toStdString()));
    uri.addParam("isFromScore", muse::Val(true));
    uri.addParam("isOnlySelected", muse::Val(isOnlySelected));
    interactive()->open(uri);
}
