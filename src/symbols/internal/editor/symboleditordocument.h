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
#pragma once

#include <functional>
#include <optional>
#include <set>
#include <string>
#include <vector>

#include "async/notification.h"
#include "types/bytearray.h"

#include "../../symbolstypes.h"

namespace mu::symbols {
//! The definition that is being edited, with what is selected in it and its own undo and redo.
//! Every change of it goes through here
class SymbolEditorDocument
{
public:
    //! What the canvas shows: a definition can have several drawings
    enum class Part : unsigned char {
        Main,       // the symbol, the body of a line, or a shape
        StartCap,   // the ends and the middle: with layers only if they are a text or a drawing
        EndCap,
        Middle,
        BoxLine,    // the body of the line behind a box
        HeadWhole,  // in the order of SymbolDefinition::heads
        HeadHalf,
        HeadQuarter,
        HeadBreve
    };

    using Selection = std::set<size_t>;
    using Change = std::function<void (SymbolDefinition&)>;
    using LayerChange = std::function<void (SymbolLayer&)>;

    static constexpr size_t MAX_STEPS = 500;
    static constexpr size_t MAX_LAYERS = 500; // more are not read from a file

    //! Starts with it, without anything to undo
    void open(const SymbolDefinition& definition);
    const SymbolDefinition& definition() const { return m_state.definition; }
    bool isChanged() const;

    Part part() const { return m_state.part; }
    void setPart(Part part);
    //! Whether the part is drawn with layers; the body of a line, an arrow and a shape are not
    bool hasLayers() const;
    //! Whether the part belongs to a line, which is shown as a whole then
    bool isLinePart() const;
    const SymbolLayers& layers() const;

    const Selection& selection() const { return m_state.selection; }
    void select(const Selection& selection);
    void selectAll();
    //! The one that is selected, if it is only one
    const SymbolLayer* selectedLayer() const;

    //! Changes that follow each other with the same name are one step to undo: a value that is being dragged,
    //! a text that is being typed. Without a name each change is a step
    void change(const Change& change, const std::string& name = {});
    void changeSelected(const LayerChange& change, const std::string& name = {});
    //! A consequence of the change before: both are undone together
    void joinToLastStep(const Change& change);
    //! Ends such a row of changes
    void endStep();

    //! They are added on top and selected. What is beyond MAX_LAYERS is left out
    void addLayers(const SymbolLayers& layers);
    void removeSelected();
    void duplicateSelected();
    //! One layer up (1) or down (-1), if there is one selected
    void moveSelectedLayer(int by);
    //! \p to: where the layer is afterwards
    void moveLayer(size_t from, size_t to);

    muse::ByteArray copySelected() const;
    //! Whether there were layers in it
    bool paste(const muse::ByteArray& data);

    //! For something that is dragged on the canvas: each change starts from what was there when it began, and all of
    //! them are one step to undo, or none if it is cancelled
    void beginDrag();
    void drag(const Change& change);
    void dragSelected(const LayerChange& change);
    void endDrag();
    void cancelDrag();
    bool isDragging() const { return m_dragStart.has_value(); }
    //! As it was when the dragging began
    const SymbolLayers& layersBeforeDrag() const;

    bool canUndo() const { return !m_undo.empty(); }
    bool canRedo() const { return !m_redo.empty(); }
    void undo();
    void redo();

    //! The definition, the part or the selection
    muse::async::Notification changed() const { return m_changed; }

    //! Nothing for a part without layers
    static SymbolLayers* layersOf(SymbolDefinition& definition, Part part);

private:
    struct State {
        SymbolDefinition definition;
        Part part = Part::Main;
        Selection selection;
    };

    //! A part can go with a change, as the line of a box that becomes a contour
    static bool hasPart(const SymbolDefinition& definition, Part part);
    void pushStep(const State& before);
    void changeLayersOf(State& state, const LayerChange& change);

    State m_state;
    SymbolDefinition m_opened;
    std::vector<State> m_undo;
    std::vector<State> m_redo;
    std::string m_stepName;
    std::optional<State> m_dragStart;
    muse::async::Notification m_changed;
};
}
