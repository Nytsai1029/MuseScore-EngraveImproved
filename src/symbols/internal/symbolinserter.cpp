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
#include "symbolinserter.h"

#include <algorithm>

#include "engraving/dom/chord.h"
#include "engraving/dom/factory.h"
#include "engraving/dom/masterscore.h"
#include "engraving/dom/note.h"
#include "engraving/dom/rest.h"
#include "engraving/dom/segment.h"
#include "engraving/dom/symbol.h"
#include "engraving/dom/undo.h"
#include "engraving/symbols/symbollibrary.h"
#include "global/containers.h"
#include "notation/inotation.h"
#include "translation.h"

#include "log.h"

using namespace mu::symbols;
using namespace mu::engraving;
using namespace muse;

static Ret nothingSelected()
{
    return make_ret(Ret::Code::UnknownError, muse::trc("symbols", "Select a note or a rest first."));
}

SymbolInserter::SymbolInserter(const modularity::ContextPtr& iocCtx)
    : Injectable(iocCtx)
{
}

Score* SymbolInserter::score() const
{
    const notation::INotationPtr notation = globalContext()->currentNotation();
    return notation ? notation->elements()->msScore() : nullptr;
}

//---------------------------------------------------------
//   Inserting
//---------------------------------------------------------

Ret SymbolInserter::insert(const SymbolEntry& entry)
{
    Score* score = this->score();
    if (!score || entry.steps.empty()) {
        return make_ret(Ret::Code::UnknownError);
    }
    if (score->selection().isNone()) {
        return nothingSelected();
    }

    const bool isSymbol = entry.isSingle() && entry.steps.front()->kind == SymbolKind::Symbol;
    const Ret ret = isSymbol ? insertSymbol(score, entry.steps.front()) : insertOther(score, entry);
    if (ret) {
        for (const SymbolDefinitionPtr& definition : entry.steps) {
            library()->markUsed(definition->id);
        }
    }
    return ret;
}

//! TODO: lines ("pont ->", "pont -> tasto"), noteheads, boxes and contours, as soon as the score has them.
//! entry.steps are the definitions, entry.isOpenEnd and entry.measures tell how long the last one lasts.
//! As in insertSymbol: bringIntoScore gives the ids to refer to, and what is added goes between prepareChanges
//! and commitChanges
Ret SymbolInserter::insertOther(Score*, const SymbolEntry&)
{
    return make_ret(Ret::Code::NotSupported,
                    muse::trc("symbols", "Lines, noteheads and boxes can not be put into the score yet."));
}

Ret SymbolInserter::insertSymbol(Score* score, const SymbolDefinitionPtr& definition)
{
    const std::vector<EngravingItem*> places = targets(score, definition->anchor);
    if (places.empty()) {
        return nothingSelected();
    }

    const notation::INotationPtr notation = globalContext()->currentNotation();
    notation->undoStack()->prepareChanges(TranslatableString("undoableAction", "Add symbol"));
    const String id = bringIntoScore(score, { definition }).at(definition->id);
    const std::vector<EngravingItem*> symbols = addSymbols(score, id, places);
    notation->undoStack()->commitChanges();

    notation->interaction()->select(symbols);
    notation->notationChanged().notify();
    return make_ok();
}

SymbolDefinitions SymbolInserter::linesOf(const SymbolDefinition& definition) const
{
    SymbolDefinitions lines;
    for (const String& id : { definition.durationLine, definition.transitionLine, definition.shape.continuationLine }) {
        const SymbolDefinitionPtr line = id.empty() ? nullptr : library()->definition(id);
        if (line && std::find(lines.cbegin(), lines.cend(), line) == lines.cend()) {
            lines.push_back(line);
        }
    }
    return lines;
}

std::map<String, String> SymbolInserter::bringIntoScore(Score* score, const SymbolDefinitions& definitions) const
{
    SymbolDefinitions all = definitions;
    for (const SymbolDefinitionPtr& definition : definitions) {
        for (const SymbolDefinitionPtr& line : linesOf(*definition)) {
            if (std::find(all.cbegin(), all.cend(), line) == all.cend()) {
                all.push_back(line);
            }
        }
    }
    return score->masterScore()->symbolLibrary()->merge(all);
}

std::vector<EngravingItem*> SymbolInserter::addSymbols(Score* score, const String& id, const std::vector<EngravingItem*>& targets)
{
    std::vector<EngravingItem*> symbols;
    for (EngravingItem* target : targets) {
        EngravingItem* parent = target->isNote() ? target : static_cast<EngravingItem*>(toChordRest(target)->segment());
        Symbol* symbol = Factory::createSymbol(parent);
        symbol->setParent(parent);
        symbol->setTrack(target->track());
        symbol->setDefinitionId(id);
        score->undoAddElement(symbol);
        symbols.push_back(symbol);
    }
    return symbols;
}

//---------------------------------------------------------
//   Where it goes
//---------------------------------------------------------

//! The notes and rests of the beat an item belongs to
static ChordRest* chordRestOf(EngravingItem* item)
{
    if (item->isChordRest()) {
        return toChordRest(item);
    }
    if (EngravingItem* chord = item->findAncestor(ElementType::CHORD)) {
        return toChord(chord);
    }
    EngravingItem* segment = item->findAncestor(ElementType::SEGMENT);
    EngravingItem* element = segment && item->track() != muse::nidx ? toSegment(segment)->element(item->track()) : nullptr;
    return element && element->isChordRest() ? toChordRest(element) : nullptr;
}

std::vector<EngravingItem*> SymbolInserter::targets(Score* score, SymbolDefinition::Anchor anchor)
{
    std::vector<EngravingItem*> result;
    auto addTo = [&result, anchor](ChordRest* chordRest, Note* note) {
        EngravingItem* target = chordRest;
        if (anchor == SymbolDefinition::Anchor::Note && chordRest->isChord()) {
            target = note ? note : toChord(chordRest)->upNote();
        }
        const bool isThere = std::any_of(result.cbegin(), result.cend(), [&](const EngravingItem* other) {
            return target->isNote() || other->isNote() ? other == target
                   : toChordRest(other)->segment() == chordRest->segment() && other->staffIdx() == target->staffIdx();
        });
        if (!isThere) {
            result.push_back(target);
        }
    };

    const Selection& selection = score->selection();
    if (!selection.isRange()) {
        for (EngravingItem* item : selection.elements()) {
            if (ChordRest* chordRest = chordRestOf(item)) {
                EngravingItem* note = item->isNote() ? item : item->findAncestor(ElementType::NOTE);
                addTo(chordRest, note ? toNote(note) : nullptr);
            }
        }
        return result;
    }

    for (staff_idx_t staff = selection.staffStart(); staff < selection.staffEnd(); ++staff) {
        bool isDone = false;
        for (Segment* segment = selection.startSegment(); segment && segment != selection.endSegment() && !isDone;
             segment = segment->next1()) {
            for (track_idx_t track = staff * VOICES; track < (staff + 1) * VOICES && !isDone; ++track) {
                EngravingItem* element = segment->isChordRestType() ? segment->element(track) : nullptr;
                if (!element) {
                    continue;
                }
                if (anchor == SymbolDefinition::Anchor::Beat) {
                    addTo(toChordRest(element), nullptr);
                    isDone = true;
                } else if (element->isChord()) {
                    for (Note* note : toChord(element)->notes()) {
                        addTo(toChord(element), note);
                    }
                }
            }
        }
    }
    return result;
}

//---------------------------------------------------------
//   What is there already
//---------------------------------------------------------

Symbol* SymbolInserter::selectedSymbol(const Score* score)
{
    EngravingItem* item = score ? score->selection().element() : nullptr;
    return item && item->isSymbol() && !toSymbol(item)->definitionId().empty() ? toSymbol(item) : nullptr;
}

SymbolDefinitionPtr SymbolInserter::selected() const
{
    const Symbol* symbol = selectedSymbol(score());
    return symbol ? symbol->definition() : nullptr;
}

Ret SymbolInserter::replaceSelected(const SymbolDefinitionPtr& definition)
{
    Score* score = this->score();
    Symbol* symbol = selectedSymbol(score);
    if (!symbol || definition->kind != SymbolKind::Symbol) {
        return insert({ { definition } });
    }

    const notation::INotationPtr notation = globalContext()->currentNotation();
    const SymbolDefinitionPtr before = symbol->definition();
    const bool isAnchorKept = before && before->anchor == definition->anchor;
    const std::vector<EngravingItem*> places = isAnchorKept ? std::vector<EngravingItem*>() : targets(score, definition->anchor);
    if (!isAnchorKept && places.empty()) {
        return nothingSelected();
    }

    notation->undoStack()->prepareChanges(TranslatableString("undoableAction", "Change symbol"));
    const String id = bringIntoScore(score, { definition }).at(definition->id);
    std::vector<EngravingItem*> symbols { symbol };
    if (isAnchorKept) {
        symbol->undoChangeProperty(Pid::SYMBOL_DEFINITION, id);
    } else {
        symbols = addSymbols(score, id, places);
        score->undoRemoveElement(symbol);
    }
    notation->undoStack()->commitChanges();

    notation->interaction()->select(symbols);
    notation->notationChanged().notify();
    library()->markUsed(definition->id);
    return make_ok();
}

void SymbolInserter::changeDefinition(const SymbolDefinitionPtr& definition)
{
    Score* score = this->score();
    if (!score || !score->masterScore()->symbolLibrary()->definition(definition->id)) {
        return;
    }

    const notation::INotationPtr notation = globalContext()->currentNotation();
    notation->undoStack()->prepareChanges(TranslatableString("undoableAction", "Change symbol"));
    const std::map<String, String> ids = score->masterScore()->symbolLibrary()->merge(linesOf(*definition));
    SymbolDefinition changed = *definition;
    for (String* id : { &changed.durationLine, &changed.transitionLine, &changed.shape.continuationLine }) {
        *id = muse::value(ids, *id, *id);
    }
    score->undo(new ChangeSymbolDefinition(score->masterScore(), changed.id, std::make_shared<const SymbolDefinition>(changed)));
    notation->undoStack()->commitChanges();
    notation->notationChanged().notify();
}
