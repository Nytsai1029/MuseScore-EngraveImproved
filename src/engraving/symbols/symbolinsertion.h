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

#include <optional>
#include <vector>

#include "symboldefinition.h"

namespace mu::engraving {
class ChordRest;
class EngravingItem;
class MusicShape;
class Note;
class Score;
class Spanner;
class TextLineBase;

//! Puts the user's symbols into a score, where the selection is. Each of these is a part of an edit that the
//! caller has started. The definitions are those of the library of the score, see SymbolLibrary::merge
class SymbolInsertion
{
public:
    //! What is selected, as music
    struct Place {
        std::vector<Fraction> beats; // of the selected notes and rests, in order
        Fraction end;                // of the last one
        track_idx_t track = 0;
        staff_idx_t lastStaff = 0;
        std::vector<Note*> notes;
    };

    //! What is used for a technique without a line of its own when it turns into another one, and when it lasts
    static constexpr char16_t PLAIN_TRANSITION[] = u"plain.transition";
    static constexpr char16_t PLAIN_DURATION[] = u"plain.duration";
    //! Nothing if it is not one of them
    static SymbolDefinitionPtr plainLine(const String& id);
    static bool isPlainLine(const String& id) { return plainLine(id) != nullptr; }

    //! The note or rest that an item belongs to, or that is at its beat. Nothing if there is none
    static ChordRest* chordRestOf(EngravingItem* item);
    //! The notes and rests that a line or a box goes over
    static std::vector<ChordRest*> chordRestsOf(const Spanner* spanner);

    //! Nothing if there is no note and no rest in the selection
    static std::optional<Place> placeOfSelection(const Score* score);

    //! One symbol, or several which turn into one another, spread over the place. \p lasts: a line follows the last
    //! one to the end of the place. A technique without a line of its own gets a plain one. \p plainLines: those that
    //! the user has instead of the ones above, with the same ids
    static std::vector<EngravingItem*> addSymbols(Score* score, const Place& place, const std::vector<SymbolDefinitionPtr>& symbols,
                                                  bool lasts = false, const std::vector<SymbolDefinitionPtr>& plainLines = {});

    //! A line from the beginning of the place to its end. \p text: in its middle, instead of the one of the definition
    static EngravingItem* addLine(Score* score, const Place& place, const SymbolDefinitionPtr& line, const String& text = String());

    //! Around the place. \p measures: for how many measures after it a box goes on.
    //! \p hideRests: the rests under the line that tells so are made invisible
    static MusicShape* addShape(Score* score, const Place& place, const SymbolDefinitionPtr& shape, int measures = 0,
                                bool hideRests = true);

    //! Nothing: the ordinary notehead again
    static void setNoteheads(Score* score, const Place& place, const SymbolDefinitionPtr& head);
    //! For all notes of the drums of the selected ones. False if they are not drums
    static bool setDrumNoteheads(Score* score, const Place& place, const SymbolDefinitionPtr& head);

    //! Beats or notes as what a text line, or a note-anchored line, goes by from now on: another line takes its place.
    //! From beats to notes, it goes from the first to the last note that begins within it. Nothing if there are no two
    static TextLineBase* attachLine(TextLineBase* line, SymbolDefinition::Anchor anchor);

private:
    static EngravingItem* addSymbol(Score* score, const Place& place, const Fraction& tick, const SymbolDefinitionPtr& symbol);
    static EngravingItem* addTextLine(Score* score, const Place& place, const Fraction& from, const Fraction& to,
                                      const SymbolDefinitionPtr& line, const SymbolDefinition* beside);
};
}
