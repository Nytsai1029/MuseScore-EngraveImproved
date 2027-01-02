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
#include "symboleditordocument.h"

#include <algorithm>

#include "engraving/symbols/symboldefinitionrw.h"

using namespace mu::symbols;
using namespace mu::engraving;
using namespace muse;

static constexpr char16_t CLIPBOARD_ID[] = u"layers";
//! How far a copy lies from the original, in spatium
static const PointF COPY_OFFSET(0.5, 0.5);

void SymbolEditorDocument::open(const SymbolDefinition& definition)
{
    m_state = State();
    m_state.definition = definition;
    m_state.part = definition.kind == SymbolKind::Notehead ? Part::HeadQuarter : Part::Main;
    m_opened = definition;
    m_undo.clear();
    m_redo.clear();
    m_stepName.clear();
    m_dragStart.reset();
    m_changed.notify();
}

bool SymbolEditorDocument::isChanged() const
{
    return !SymbolDefinitionRW::isSame(m_opened, m_state.definition);
}

//---------------------------------------------------------
//   Parts and layers
//---------------------------------------------------------

SymbolLayers* SymbolEditorDocument::layersOf(SymbolDefinition& definition, Part part)
{
    switch (part) {
    case Part::Main:
        return definition.kind == SymbolKind::Symbol ? &definition.layers : nullptr;
    case Part::BoxLine:
        return nullptr;
    case Part::StartCap:
        return definition.startCap.type == SymbolLineCap::Type::Layers ? &definition.startCap.layers : nullptr;
    case Part::EndCap:
        return definition.endCap.type == SymbolLineCap::Type::Layers ? &definition.endCap.layers : nullptr;
    case Part::Middle:
        return &definition.body.middle;
    case Part::HeadWhole:
    case Part::HeadHalf:
    case Part::HeadQuarter:
    case Part::HeadBreve:
        return &definition.heads.at(static_cast<size_t>(part) - static_cast<size_t>(Part::HeadWhole)).layers;
    }
    return nullptr;
}

const SymbolLayers& SymbolEditorDocument::layers() const
{
    static const SymbolLayers NONE;
    const SymbolLayers* layers = layersOf(const_cast<SymbolDefinition&>(m_state.definition), m_state.part);
    return layers ? *layers : NONE;
}

const SymbolLayers& SymbolEditorDocument::layersBeforeDrag() const
{
    if (!m_dragStart) {
        return layers();
    }
    return *layersOf(const_cast<SymbolDefinition&>(m_dragStart->definition), m_dragStart->part);
}

bool SymbolEditorDocument::hasLayers() const
{
    return layersOf(const_cast<SymbolDefinition&>(m_state.definition), m_state.part) != nullptr;
}

bool SymbolEditorDocument::isLinePart() const
{
    const Part part = m_state.part;
    return part == Part::StartCap || part == Part::EndCap || part == Part::Middle || part == Part::BoxLine
           || (part == Part::Main && m_state.definition.kind == SymbolKind::Line);
}

void SymbolEditorDocument::setPart(Part part)
{
    if (m_state.part == part || !hasPart(m_state.definition, part)) {
        return;
    }
    endDrag();
    endStep();
    m_state.part = part;
    m_state.selection.clear();
    m_changed.notify();
}

void SymbolEditorDocument::select(const Selection& selection)
{
    if (m_state.selection == selection) {
        return;
    }
    endDrag();
    endStep();
    m_state.selection = selection;
    m_changed.notify();
}

void SymbolEditorDocument::selectAll()
{
    Selection all;
    for (size_t i = 0; i < layers().size(); ++i) {
        all.insert(i);
    }
    select(all);
}

const SymbolLayer* SymbolEditorDocument::selectedLayer() const
{
    return m_state.selection.size() == 1 ? &layers().at(*m_state.selection.cbegin()) : nullptr;
}

//---------------------------------------------------------
//   Changes
//---------------------------------------------------------

bool SymbolEditorDocument::hasPart(const SymbolDefinition& definition, Part part)
{
    const bool isBox = definition.kind == SymbolKind::Shape && definition.shape.type == SymbolShapeStyle::Type::Box;
    switch (part) {
    case Part::Main:
        return definition.kind != SymbolKind::Notehead;
    case Part::StartCap:
    case Part::EndCap:
    case Part::Middle:
        return isBox || definition.kind == SymbolKind::Line;
    case Part::BoxLine:
        return isBox;
    case Part::HeadWhole:
    case Part::HeadHalf:
    case Part::HeadQuarter:
    case Part::HeadBreve:
        break;
    }
    return definition.kind == SymbolKind::Notehead;
}

void SymbolEditorDocument::pushStep(const State& before)
{
    m_undo.push_back(before);
    if (m_undo.size() > MAX_STEPS) {
        m_undo.erase(m_undo.begin());
    }
    m_redo.clear();
}

void SymbolEditorDocument::endStep()
{
    m_stepName.clear();
}

void SymbolEditorDocument::change(const Change& change, const std::string& name)
{
    endDrag();
    const State before = m_state;
    change(m_state.definition);

    if (!hasPart(m_state.definition, m_state.part)) {
        m_state.part = m_state.definition.kind == SymbolKind::Notehead ? Part::HeadQuarter : Part::Main;
        m_state.selection.clear();
    }
    // The layers of an end are not there any more if it becomes an arrow
    m_state.selection.erase(m_state.selection.lower_bound(layers().size()), m_state.selection.end());

    if (SymbolDefinitionRW::isSame(before.definition, m_state.definition)) {
        m_state = before; // what a symbol of this kind does not have is not kept either
        return;
    }
    if (name.empty() || name != m_stepName) {
        pushStep(before);
    }
    m_stepName = name;
    m_changed.notify();
}

void SymbolEditorDocument::joinToLastStep(const Change& change)
{
    change(m_state.definition);
    m_changed.notify();
}

void SymbolEditorDocument::changeLayersOf(State& state, const LayerChange& change)
{
    SymbolLayers* layers = layersOf(state.definition, state.part);
    if (!layers) {
        return;
    }
    for (size_t i : state.selection) {
        change(layers->at(i));
    }
}

void SymbolEditorDocument::changeSelected(const LayerChange& layerChange, const std::string& name)
{
    change([this, &layerChange](SymbolDefinition&) { changeLayersOf(m_state, layerChange); }, name);
}

void SymbolEditorDocument::addLayers(const SymbolLayers& added)
{
    if (added.empty() || !hasLayers() || layers().size() >= MAX_LAYERS) {
        return;
    }
    change([this, &added](SymbolDefinition& definition) {
        SymbolLayers* layers = layersOf(definition, m_state.part);
        m_state.selection.clear();
        for (const SymbolLayer& layer : added) {
            if (layers->size() >= MAX_LAYERS) {
                break;
            }
            m_state.selection.insert(layers->size());
            layers->push_back(layer);
        }
    });
}

void SymbolEditorDocument::removeSelected()
{
    if (m_state.selection.empty()) {
        return;
    }
    change([this](SymbolDefinition& definition) {
        SymbolLayers* layers = layersOf(definition, m_state.part);
        for (auto it = m_state.selection.crbegin(); it != m_state.selection.crend(); ++it) {
            layers->erase(layers->begin() + *it);
        }
        m_state.selection.clear();
    });
}

void SymbolEditorDocument::duplicateSelected()
{
    SymbolLayers copies;
    for (size_t i : m_state.selection) {
        copies.push_back(layers().at(i));
        copies.back().pos += COPY_OFFSET;
    }
    addLayers(copies);
}

void SymbolEditorDocument::moveLayer(size_t from, size_t to)
{
    if (from == to || from >= layers().size() || to >= layers().size()) {
        return;
    }
    change([this, from, to](SymbolDefinition& definition) {
        SymbolLayers* layers = layersOf(definition, m_state.part);
        const SymbolLayer layer = layers->at(from);
        layers->erase(layers->begin() + from);
        layers->insert(layers->begin() + to, layer);
        m_state.selection = { to };
    });
}

void SymbolEditorDocument::moveSelectedLayer(int by)
{
    if (m_state.selection.size() == 1) {
        const size_t layer = *m_state.selection.begin();
        moveLayer(layer, layer + by); // below the first: too large, so nothing happens
    }
}

//---------------------------------------------------------
//   Clipboard
//---------------------------------------------------------

ByteArray SymbolEditorDocument::copySelected() const
{
    auto definition = std::make_shared<SymbolDefinition>();
    definition->id = CLIPBOARD_ID;
    for (size_t i : m_state.selection) {
        definition->layers.push_back(layers().at(i));
    }
    return definition->layers.empty() ? ByteArray() : SymbolDefinitionRW::toData({ definition });
}

bool SymbolEditorDocument::paste(const ByteArray& data)
{
    if (data.empty() || !hasLayers()) {
        return false;
    }
    const std::optional<SymbolDefinitions> definitions = SymbolDefinitionRW::fromData(data);
    if (!definitions || definitions->empty()) {
        return false;
    }

    SymbolLayers pasted = definitions->front()->layers;
    // Not exactly over what is there: it could not be seen
    auto isCovered = [this](const SymbolLayer& layer) {
        return std::any_of(layers().cbegin(), layers().cend(), [&layer](const SymbolLayer& other) {
            return other.type == layer.type && other.pos == layer.pos;
        });
    };
    while (std::any_of(pasted.cbegin(), pasted.cend(), isCovered)) {
        for (SymbolLayer& layer : pasted) {
            layer.pos += COPY_OFFSET;
        }
    }
    addLayers(pasted);
    return !pasted.empty();
}

//---------------------------------------------------------
//   Dragging
//---------------------------------------------------------

void SymbolEditorDocument::beginDrag()
{
    endStep();
    m_dragStart = m_state;
}

void SymbolEditorDocument::drag(const Change& change)
{
    if (!m_dragStart) {
        return;
    }
    m_state = *m_dragStart;
    change(m_state.definition);
    m_changed.notify();
}

void SymbolEditorDocument::dragSelected(const LayerChange& change)
{
    drag([this, &change](SymbolDefinition&) { changeLayersOf(m_state, change); });
}

void SymbolEditorDocument::endDrag()
{
    if (!m_dragStart) {
        return;
    }
    const State before = std::move(*m_dragStart);
    m_dragStart.reset();
    if (!SymbolDefinitionRW::isSame(before.definition, m_state.definition)) {
        pushStep(before);
    }
    m_changed.notify();
}

void SymbolEditorDocument::cancelDrag()
{
    if (m_dragStart) {
        m_state = std::move(*m_dragStart);
        m_dragStart.reset();
        m_changed.notify();
    }
}

//---------------------------------------------------------
//   Undo
//---------------------------------------------------------

void SymbolEditorDocument::undo()
{
    if (m_undo.empty() || m_dragStart) {
        return;
    }
    endStep();
    m_redo.push_back(std::move(m_state));
    m_state = std::move(m_undo.back());
    m_undo.pop_back();
    m_changed.notify();
}

void SymbolEditorDocument::redo()
{
    if (m_redo.empty() || m_dragStart) {
        return;
    }
    endStep();
    m_undo.push_back(std::move(m_state));
    m_state = std::move(m_redo.back());
    m_redo.pop_back();
    m_changed.notify();
}
