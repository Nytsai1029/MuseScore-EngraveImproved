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
#include "symbolinsertion.h"

#include <algorithm>
#include <set>

#include "global/types/translatablestring.h"

#include "../dom/chord.h"
#include "../dom/chordrest.h"
#include "../dom/drumset.h"
#include "../dom/factory.h"
#include "../dom/instrument.h"
#include "../dom/masterscore.h"
#include "../dom/musicshape.h"
#include "../dom/note.h"
#include "../dom/noteline.h"
#include "../dom/part.h"
#include "../dom/rest.h"
#include "../dom/score.h"
#include "../dom/segment.h"
#include "../dom/select.h"
#include "../dom/staff.h"
#include "../dom/symbol.h"
#include "../dom/textline.h"
#include "../dom/undo.h"

#include "symbollibrary.h"

using namespace mu::engraving;

//! A technique that turns into another one, unless its definition has a line of its own for that
static SymbolDefinitionPtr plainTransition()
{
    static const SymbolDefinitionPtr line = []() {
        auto definition = std::make_shared<SymbolDefinition>();
        definition->id = SymbolInsertion::PLAIN_TRANSITION;
        definition->name = muse::TranslatableString("symbols/names", "Transition line").str;
        definition->kind = SymbolKind::Line;
        definition->body.width = 0.13;
        definition->endCap.type = SymbolLineCap::Type::Arrow;
        definition->endCap.size = 0.9;
        return definition;
    }();
    return line;
}

//! A technique that lasts
static SymbolDefinitionPtr plainDuration()
{
    static const SymbolDefinitionPtr line = []() {
        auto definition = std::make_shared<SymbolDefinition>();
        definition->id = SymbolInsertion::PLAIN_DURATION;
        definition->name = muse::TranslatableString("symbols/names", "Duration line").str;
        definition->kind = SymbolKind::Line;
        definition->body.width = 0.13;
        definition->body.dash = LineType::DASHED;
        definition->endCap.type = SymbolLineCap::Type::Hook;
        return definition;
    }();
    return line;
}

SymbolDefinitionPtr SymbolInsertion::plainLine(const String& id)
{
    return id == plainTransition()->id ? plainTransition() : id == plainDuration()->id ? plainDuration() : nullptr;
}

std::vector<ChordRest*> SymbolInsertion::chordRestsOf(const Spanner* spanner)
{
    std::vector<ChordRest*> chordRests;
    if (spanner->staffIdx() == muse::nidx) {
        return chordRests;
    }
    const staff_idx_t lastStaff = spanner->isMusicShape() ? toMusicShape(spanner)->staffIdx2() : spanner->staffIdx();
    // A line between notes or chords ends at the last of them
    const bool isToLast = spanner->anchor() == Spanner::Anchor::NOTE || spanner->anchor() == Spanner::Anchor::CHORD;
    const Fraction end = isToLast ? spanner->tick2() + Fraction::eps() : spanner->tick2();
    for (Segment* segment = spanner->score()->tick2segment(spanner->tick(), true, SegmentType::ChordRest);
         segment && segment->tick() < end; segment = segment->next1(SegmentType::ChordRest)) {
        for (track_idx_t track = staff2track(spanner->staffIdx()); track < staff2track(lastStaff + 1); ++track) {
            EngravingItem* element = segment->element(track);
            if (element && element->isChordRest()) {
                chordRests.push_back(toChordRest(element));
            }
        }
    }
    return chordRests;
}

ChordRest* SymbolInsertion::chordRestOf(EngravingItem* item)
{
    if (item->isSpannerSegment()) {
        const std::vector<ChordRest*> chordRests = chordRestsOf(toSpannerSegment(item)->spanner());
        return chordRests.empty() ? nullptr : chordRests.front();
    }
    for (EngravingItem* parent = item; parent && !parent->isMeasure(); parent = parent->parentItem()) {
        if (parent->isChordRest()) {
            return toChordRest(parent);
        }
        if (parent->isSegment()) {
            EngravingItem* element = item->track() == muse::nidx ? nullptr : toSegment(parent)->element(item->track());
            return element && element->isChordRest() ? toChordRest(element) : nullptr;
        }
    }
    return nullptr;
}

std::optional<SymbolInsertion::Place> SymbolInsertion::placeOfSelection(const Score* score)
{
    const Selection& selection = score->selection();
    std::set<ChordRest*> chordRests;
    std::set<Note*> notes;
    for (EngravingItem* item : selection.elements()) {
        if (item->isSpannerSegment() && !selection.isRange()) {
            const std::vector<ChordRest*> covered = chordRestsOf(toSpannerSegment(item)->spanner());
            chordRests.insert(covered.begin(), covered.end());
            continue;
        }
        ChordRest* chordRest = chordRestOf(item);
        if (!chordRest) {
            continue;
        }
        if (item->isNote()) {
            notes.insert(toNote(item));
        }
        chordRests.insert(chordRest->isGrace() ? toChordRest(chordRest->parentItem()) : chordRest);
    }
    if (chordRests.empty()) {
        return std::nullopt;
    }

    Place place;
    place.track = muse::nidx;
    std::set<Fraction> beats;
    for (const ChordRest* chordRest : chordRests) {
        place.track = std::min(place.track, chordRest->track());
        place.lastStaff = std::max(place.lastStaff, chordRest->staffIdx());
        place.end = std::max(place.end, chordRest->endTick());
        beats.insert(chordRest->tick());
    }
    place.beats.assign(beats.cbegin(), beats.cend());
    place.notes.assign(notes.cbegin(), notes.cend());
    std::sort(place.notes.begin(), place.notes.end(), [](const Note* a, const Note* b) {
        return a->tick() != b->tick() ? a->tick() < b->tick() : a->track() != b->track() ? a->track() < b->track() : a->pitch() < b->pitch();
    });
    return place;
}

EngravingItem* SymbolInsertion::addSymbol(Score* score, const Place& place, const Fraction& tick, const SymbolDefinitionPtr& definition)
{
    Segment* segment = score->tick2segment(tick, false, SegmentType::ChordRest);
    if (!segment) {
        return nullptr;
    }
    EngravingItem* parent = segment;
    if (definition->anchor == SymbolDefinition::Anchor::Note) {
        const auto note = std::find_if(place.notes.cbegin(), place.notes.cend(), [&tick](const Note* n) { return n->tick() == tick; });
        if (note != place.notes.cend()) {
            parent = *note;
        }
    }

    Symbol* symbol = Factory::createSymbol(parent);
    symbol->setParent(parent);
    symbol->setTrack(parent->isNote() ? parent->track() : place.track);
    symbol->setDefinitionId(definition->id);
    score->undoAddElement(symbol);
    return symbol;
}

EngravingItem* SymbolInsertion::addTextLine(Score* score, const Place& place, const Fraction& from, const Fraction& to,
                                            const SymbolDefinitionPtr& definition, const SymbolDefinition* beside)
{
    if (from >= to) {
        return nullptr;
    }
    TextLine* line = Factory::createTextLine(score->dummy());
    line->setTrack(place.track);
    line->setTrack2(place.track);
    line->setTick(from);
    line->setTick2(to);
    line->setProperty(Pid::SYMBOL_DEFINITION, definition->id);
    if (beside && beside->placement != definition->placement) {
        // On the side of the symbols it is between
        line->setPlacement(beside->placement);
        line->setPropertyFlags(Pid::PLACEMENT, PropertyFlags::UNSTYLED);
    }
    score->undoAddElement(line);
    return line;
}

std::vector<EngravingItem*> SymbolInsertion::addSymbols(Score* score, const Place& place, const std::vector<SymbolDefinitionPtr>& symbols,
                                                        bool lasts, const std::vector<SymbolDefinitionPtr>& plainLines)
{
    if (symbols.empty() || place.beats.empty()) {
        return {};
    }

    // From the first beat to the last one. If the last symbol lasts, it needs a part of the place as the others do.
    // With too few beats selected, the ones that follow are used
    std::vector<Fraction> beats = place.beats;
    Fraction end = place.end;
    const size_t needed = symbols.size() + (lasts && symbols.size() > 1 ? 1 : 0);
    if (beats.size() < symbols.size()) {
        const Segment* segment = score->tick2segment(beats.back(), false, SegmentType::ChordRest);
        while (segment && beats.size() < symbols.size()) {
            segment = segment->next1(SegmentType::ChordRest);
            const EngravingItem* element = segment ? segment->element(place.track) : nullptr;
            if (element) {
                beats.push_back(segment->tick());
                end = toChordRest(element)->endTick();
            }
        }
    }
    std::vector<Fraction> ticks;
    const size_t steps = std::max<size_t>(needed - 1, 1);
    for (size_t i = 0; i < symbols.size(); ++i) {
        const size_t available = needed > symbols.size() ? beats.size() : beats.size() - 1;
        size_t index = std::min((i * available + steps / 2) / steps, beats.size() - 1);
        // Never two at one beat, as long as there are enough of them
        if (!ticks.empty() && beats[index] <= ticks.back()) {
            index = std::min<size_t>(index + 1, beats.size() - 1);
        }
        ticks.push_back(beats[index]);
    }

    std::vector<EngravingItem*> added;
    auto add = [&added](EngravingItem* item) {
        if (item) {
            added.push_back(item);
        }
    };
    SymbolLibrary* library = score->masterScore()->symbolLibrary();
    auto lineOf = [&](const String& id, const String& plainId) {
        const SymbolDefinitionPtr line = id.empty() ? nullptr : library->definition(id);
        if (line && line->kind == SymbolKind::Line) {
            return line;
        }
        const auto own = std::find_if(plainLines.cbegin(), plainLines.cend(), [&plainId](const SymbolDefinitionPtr& other) {
            return other->id == plainId && other->kind == SymbolKind::Line;
        });
        return library->definition(library->merge({ own != plainLines.cend() ? *own : plainLine(plainId) }).at(plainId));
    };

    for (size_t i = 0; i < symbols.size(); ++i) {
        const SymbolDefinitionPtr& symbol = symbols[i];
        add(addSymbol(score, place, ticks[i], symbol));
        if (symbol->anchor == SymbolDefinition::Anchor::Note) {
            continue; // what sits on a notehead has no line beside it
        }
        if (i + 1 < symbols.size()) {
            add(addTextLine(score, place, ticks[i], ticks[i + 1], lineOf(symbol->transitionLine, PLAIN_TRANSITION), symbol.get()));
        } else if (lasts) {
            add(addTextLine(score, place, ticks[i], end, lineOf(symbol->durationLine, PLAIN_DURATION), symbol.get()));
        }
    }
    return added;
}

EngravingItem* SymbolInsertion::addLine(Score* score, const Place& place, const SymbolDefinitionPtr& definition, const String& text)
{
    EngravingItem* line = place.beats.empty() ? nullptr : addTextLine(score, place, place.beats.front(), place.end, definition, nullptr);
    if (line && !text.empty()) {
        line->undoChangeProperty(Pid::BEGIN_TEXT, text); // also if it is the one of the definition, which can change
    }
    return line;
}

MusicShape* SymbolInsertion::addShape(Score* score, const Place& place, const SymbolDefinitionPtr& definition, int measures, bool hideRests)
{
    if (place.beats.empty()) {
        return nullptr;
    }

    const bool isBox = definition->shape.type == SymbolShapeStyle::Type::Box;
    const Fraction end = isBox ? MusicShape::endOfContinuation(score, place.end, measures) : place.end;

    MusicShape* shape = Factory::createMusicShape(score->dummy());
    shape->setTrack(place.track);
    shape->setTrack2(staff2track(place.lastStaff));
    shape->setTick(place.beats.front());
    shape->setTick2(end);
    shape->setProperty(Pid::SYMBOL_DEFINITION, definition->id);
    if (end > place.end) {
        shape->setBoxTicks(place.end - place.beats.front());
    }
    score->undoAddElement(shape);

    if (hideRests && end > place.end) {
        for (Segment* segment = score->tick2segment(place.end, true, SegmentType::ChordRest); segment && segment->tick() < end;
             segment = segment->next1(SegmentType::ChordRest)) {
            for (track_idx_t track = staff2track(track2staff(place.track)); track < staff2track(place.lastStaff + 1); ++track) {
                EngravingItem* item = segment->element(track);
                if (item && item->isRest() && item->visible()) {
                    item->undoChangeProperty(Pid::VISIBLE, false);
                }
            }
        }
    }
    return shape;
}

void SymbolInsertion::setNoteheads(Score* score, const Place& place, const SymbolDefinitionPtr& head)
{
    const String id = head ? head->id : String();
    for (Note* note : place.notes) {
        note->undoChangeProperty(Pid::SYMBOL_DEFINITION, id);
    }
    if (!place.notes.empty()) {
        score->setLayout(place.beats.front(), place.end, track2staff(place.track), place.lastStaff);
    }
}

bool SymbolInsertion::setDrumNoteheads(Score* score, const Place& place, const SymbolDefinitionPtr& head)
{
    const String id = head ? head->id : String();
    std::map<Instrument*, std::pair<Part*, std::set<int> > > drums;
    for (const Note* note : place.notes) {
        if (!note->staff()->isDrumStaff(note->tick())) {
            continue;
        }
        for (EngravingObject* linked : note->linkList()) {
            // Each part has a drumset of its own
            Part* part = toNote(linked)->part();
            auto& drum = drums[part->instrument(note->tick())];
            drum.first = part;
            drum.second.insert(note->pitch());
        }
    }
    for (const auto& [instrument, drum] : drums) {
        Drumset drumset = *instrument->drumset();
        for (const int pitch : drum.second) {
            drumset.drum(pitch).headDefinitionId = id;
        }
        score->undo(new ChangeDrumset(instrument, drumset, drum.first));
    }
    for (Note* note : place.notes) {
        // Its own one would hide the one of the drum
        note->undoChangeProperty(Pid::SYMBOL_DEFINITION, String());
    }
    score->setLayoutAll();
    return !drums.empty();
}

//! The first and the last note of a staff that begin in a range
static std::pair<Note*, Note*> outerNotes(const TextLineBase* line)
{
    std::pair<Note*, Note*> notes;
    for (Segment* segment = line->score()->tick2segment(line->tick(), true, SegmentType::ChordRest);
         segment && segment->tick() < line->tick2(); segment = segment->next1(SegmentType::ChordRest)) {
        const track_idx_t firstTrack = staff2track(line->staffIdx());
        for (track_idx_t track = firstTrack; track < firstTrack + VOICES; ++track) {
            EngravingItem* element = segment->element(track);
            if (element && element->isChord()) {
                Note* note = line->placeBelow() ? toChord(element)->downNote() : toChord(element)->upNote();
                (notes.first ? notes.second : notes.first) = note;
                break;
            }
        }
    }
    return notes;
}

TextLineBase* SymbolInsertion::attachLine(TextLineBase* line, SymbolDefinition::Anchor anchor)
{
    if (!line->canHaveDefinition() || line->isNoteLine() == (anchor == SymbolDefinition::Anchor::Note)) {
        return line;
    }

    Score* score = line->score();
    TextLineBase* other = nullptr;
    if (anchor == SymbolDefinition::Anchor::Note) {
        const auto [first, last] = outerNotes(line);
        if (!last) {
            return nullptr;
        }
        other = Factory::createNoteLine(first);
        other->setParent(first);
        other->setTrack(first->track());
        other->setTrack2(last->track());
        other->setStartElement(first);
        other->setEndElement(last);
        other->setTick(first->tick());
        other->setTick2(last->tick());
    } else {
        const Note* last = toNote(line->endElement());
        other = Factory::createTextLine(score->dummy());
        other->setTrack(staff2track(line->staffIdx()));
        other->setTrack2(other->track());
        other->setTick(line->tick());
        other->setTick2(std::max(last->chord()->endTick(), line->tick2()));
    }

    auto copy = [&](Pid pid) {
        if (line->getProperty(pid) != line->propertyDefault(pid)) {
            other->setProperty(pid, line->getProperty(pid));
            if (line->propertyFlags(pid) == PropertyFlags::UNSTYLED) {
                other->setPropertyFlags(pid, PropertyFlags::UNSTYLED);
            }
        }
    };
    copy(Pid::SYMBOL_DEFINITION);
    copy(Pid::LINE_PROFILE);
    copy(Pid::BEGIN_TEXT);
    copy(Pid::COLOR);
    copy(Pid::VISIBLE);
    for (const Pid pid : TextLineBase::textLineBasePropertyIds()) {
        copy(pid);
    }

    score->undoRemoveElement(line);
    score->undoAddElement(other);
    return other;
}
