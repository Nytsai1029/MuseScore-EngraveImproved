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
#include "engraving/dom/musicshape.h"
#include "engraving/dom/note.h"
#include "engraving/dom/rest.h"
#include "engraving/dom/segment.h"
#include "engraving/dom/staff.h"
#include "engraving/dom/symbol.h"
#include "engraving/dom/undo.h"
#include "engraving/symbols/symbolcapture.h"
#include "engraving/symbols/symboldefinitionrw.h"
#include "engraving/symbols/symbollegend.h"
#include "engraving/symbols/symbollibrary.h"
#include "global/containers.h"
#include "notation/inotation.h"
#include "translation.h"

#include "symbolnames.h"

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

void SymbolInserter::endTextEditing() const
{
    const notation::INotationInteractionPtr interaction = globalContext()->currentNotation()->interaction();
    if (!interaction->isTextEditingStarted()) {
        return;
    }
    // An empty text goes away, and with it the place
    ChordRest* chordRest = nullptr;
    if (EngravingItem* text = score()->selection().element()) {
        chordRest = SymbolInsertion::chordRestOf(text);
    }
    interaction->endEditText();
    if (chordRest && score()->selection().isNone()) {
        interaction->select({ chordRest->isChord() ? static_cast<EngravingItem*>(toChord(chordRest)->upNote()) : chordRest });
    }
}

void SymbolInserter::beginChange(const TranslatableString& name) const
{
    globalContext()->currentNotation()->undoStack()->prepareChanges(name);
}

void SymbolInserter::endChange(const std::vector<EngravingItem*>& toSelect) const
{
    const notation::INotationPtr notation = globalContext()->currentNotation();
    notation->undoStack()->commitChanges();

    // A line is selected by what is drawn of it
    std::vector<EngravingItem*> items;
    for (EngravingItem* item : toSelect) {
        if (!item->isSpanner()) {
            items.push_back(item);
        } else if (!toSpanner(item)->segmentsEmpty()) {
            items.push_back(toSpanner(item)->frontSegment());
        }
    }
    if (!items.empty()) {
        notation->interaction()->select(items);
    }
    notation->notationChanged().notify();
    notation->interaction()->dropChanged().notify(); // the keyboard goes back to the score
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
    endTextEditing();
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

Ret SymbolInserter::insertSymbol(Score* score, const SymbolDefinitionPtr& definition)
{
    const std::vector<EngravingItem*> places = targets(score, definition->anchor);
    if (places.empty()) {
        return nothingSelected();
    }

    beginChange(TranslatableString("undoableAction", "Add symbol"));
    const String id = bringIntoScore(score, { definition }).front()->id;
    endChange(addSymbols(score, id, places));
    return make_ok();
}

//! \p replaced: what is selected, and goes away
Ret SymbolInserter::insertOther(Score* score, const SymbolEntry& entry, EngravingItem* replaced)
{
    const bool isChain = entry.steps.size() > 1;
    const bool isOnlySymbols = std::all_of(entry.steps.cbegin(), entry.steps.cend(), [](const SymbolDefinitionPtr& step) {
        return step->kind == SymbolKind::Symbol;
    });
    if (isChain && !isOnlySymbols) {
        return make_ret(Ret::Code::NotSupported, muse::trc("symbols", "Only symbols can turn into one another."));
    }

    const std::optional<SymbolInsertion::Place> place = SymbolInsertion::placeOfSelection(score);
    if (!place) {
        return nothingSelected();
    }
    if (entry.steps.front()->kind == SymbolKind::Notehead && place->notes.empty()) {
        return make_ret(Ret::Code::UnknownError, muse::trc("symbols", "Select a note first."));
    }

    beginChange(TranslatableString("undoableAction", "Add symbol"));
    SymbolEntry inScore = entry;
    inScore.steps = bringIntoScore(score, entry.steps);
    const std::vector<EngravingItem*> added = addEntry(score, *place, inScore, library()->plainLines());
    if (replaced) {
        score->undoRemoveElement(replaced);
    }
    endChange(added);
    return make_ok();
}

std::vector<EngravingItem*> SymbolInserter::addEntry(Score* score, const SymbolInsertion::Place& place, const SymbolEntry& entry,
                                                     const SymbolDefinitions& plainLines)
{
    const SymbolDefinitionPtr& first = entry.steps.front();
    const bool isLasting = entry.isOpenEnd || entry.measures > 0;

    SymbolInsertion::Place lasting = place;
    if (entry.measures > 0) {
        lasting.end = MusicShape::endOfContinuation(score, place.beats.front(), entry.measures);
    }

    switch (first->kind) {
    case SymbolKind::Symbol:
        return SymbolInsertion::addSymbols(score, lasting, entry.steps, isLasting, plainLines);
    case SymbolKind::Line:
        if (EngravingItem* line = SymbolInsertion::addLine(score, lasting, first, entry.text)) {
            return { line };
        }
        break;
    case SymbolKind::Notehead:
        SymbolInsertion::setNoteheads(score, place, first);
        break;
    case SymbolKind::Shape:
        // What is selected is in the box, and the line comes after it
        if (EngravingItem* shape = SymbolInsertion::addShape(score, place, first, std::max(entry.measures, entry.isOpenEnd ? 1 : 0))) {
            return { shape };
        }
        break;
    }
    return {};
}

SymbolDefinitions SymbolInserter::bringIntoScore(Score* score, const SymbolDefinitions& definitions) const
{
    SymbolDefinitions all = definitions;
    for (const SymbolDefinitionPtr& line : library()->linesOf(definitions)) {
        if (std::find(all.cbegin(), all.cend(), line) == all.cend()) {
            all.push_back(line);
        }
    }
    SymbolLibrary* inScore = score->masterScore()->symbolLibrary();
    const std::map<String, String> ids = inScore->merge(all);

    SymbolDefinitions result;
    for (const SymbolDefinitionPtr& definition : definitions) {
        result.push_back(inScore->definition(ids.at(definition->id)));
    }
    return result;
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
            if (ChordRest* chordRest = SymbolInsertion::chordRestOf(item)) {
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

EngravingItem* SymbolInserter::selectedItem(const Score* score)
{
    EngravingItem* item = score ? score->selection().element() : nullptr;
    if (item && item->isSpannerSegment()) {
        item = toSpannerSegment(item)->spanner();
    }
    // On a note, the symbols are what is wanted next, not another notehead
    return item && !item->isNote() && symbolDefinitionOf(item) ? item : nullptr;
}

std::optional<SymbolEntry> SymbolInserter::selected() const
{
    const EngravingItem* item = selectedItem(score());
    if (!item) {
        return std::nullopt;
    }
    SymbolEntry entry;
    entry.steps = { symbolDefinitionOf(item) };
    entry.measures = item->isMusicShape() && toMusicShape(item)->isBox() ? toMusicShape(item)->continuationMeasures() : 0;
    entry.text = item->isTextLineBase() ? static_cast<const TextLineBase*>(item)->middleText() : String();
    return entry;
}

static SymbolKind kindOf(const EngravingItem* item)
{
    return item->isSymbol() ? SymbolKind::Symbol : item->isMusicShape() ? SymbolKind::Shape : SymbolKind::Line;
}

bool SymbolInserter::canChangeItem(const EngravingItem* item, const SymbolEntry& entry)
{
    const SymbolDefinitionPtr& definition = entry.steps.front();
    if (entry.steps.size() > 1 || definition->kind != kindOf(item)) {
        return false;
    }
    const SymbolDefinitionPtr before = symbolDefinitionOf(item);
    return !item->isSymbol() || (entry.isSingle() && before && before->anchor == definition->anchor);
}

void SymbolInserter::changeItem(EngravingItem* item, const SymbolEntry& entry)
{
    const SymbolDefinitionPtr& definition = entry.steps.front();
    const bool isOther = symbolDefinitionIdOf(item) != definition->id;
    item->undoChangeProperty(Pid::SYMBOL_DEFINITION, definition->id);
    if (item->isMusicShape()) {
        if (isOther) {
            item->undoResetProperty(Pid::SHAPE_POINTS);
        }
        MusicShape* shape = toMusicShape(item);
        const int measures = std::max(entry.measures, entry.isOpenEnd ? 1 : 0);
        if (shape->isBox() && measures != shape->continuationMeasures()) { // the line can end within a measure
            shape->undoSetContinuationMeasures(measures);
        }
    } else if (item->isTextLineBase()) {
        if (isOther) {
            item->undoResetProperty(Pid::LINE_PROFILE);
        }
        if (isOther || !entry.text.empty()) {
            item->undoChangeProperty(Pid::BEGIN_TEXT, entry.text);
        }
        if (item->isTextLine() && entry.measures > 0) {
            const Fraction end = MusicShape::endOfContinuation(item->score(), item->tick(), entry.measures);
            item->undoChangeProperty(Pid::SPANNER_TICKS, end - item->tick());
        }
    }
}

Ret SymbolInserter::replaceSelected(const SymbolEntry& entry)
{
    Score* score = this->score();
    EngravingItem* item = selectedItem(score);
    if (!item || entry.steps.empty()) {
        return insert(entry);
    }

    if (canChangeItem(item, entry)) {
        beginChange(TranslatableString("undoableAction", "Change symbol"));
        SymbolEntry inScore = entry;
        inScore.steps = bringIntoScore(score, entry.steps);
        changeItem(item, inScore);
        endChange({ item });
    } else if (const Ret ret = insertOther(score, entry, item); !ret) {
        return ret;
    }
    for (const SymbolDefinitionPtr& definition : entry.steps) {
        library()->markUsed(definition->id);
    }
    return make_ok();
}

void SymbolInserter::changeDefinition(const SymbolDefinitionPtr& definition)
{
    Score* score = this->score();
    const SymbolDefinitionPtr before = score ? score->masterScore()->symbolLibrary()->definition(definition->id) : nullptr;
    if (!before || SymbolDefinitionRW::isSame(*before, *definition)) {
        return;
    }

    endTextEditing();
    beginChange(TranslatableString("undoableAction", "Change symbol"));
    const std::map<String, String> ids = score->masterScore()->symbolLibrary()->merge(library()->linesOf({ definition }));
    SymbolDefinition changed = *definition;
    for (String* id : { &changed.durationLine, &changed.transitionLine, &changed.shape.continuationLine }) {
        *id = muse::value(ids, *id, *id);
    }
    score->undo(new ChangeSymbolDefinition(score->masterScore(), changed.id, std::make_shared<const SymbolDefinition>(changed)));
    endChange({});
}

std::vector<EngravingItem*> SymbolInserter::selectedWith(const Score* score, const String& id)
{
    std::vector<EngravingItem*> items;
    for (EngravingItem* selected : score->selection().elements()) {
        EngravingItem* item = selected->isSpannerSegment() ? toSpannerSegment(selected)->spanner() : selected;
        if (symbolDefinitionIdOf(item) == id && !muse::contains(items, item)) {
            items.push_back(item);
        }
    }
    return items;
}

void SymbolInserter::changeDefinitionOfSelected(const SymbolDefinitionPtr& definition)
{
    Score* score = this->score();
    const std::vector<EngravingItem*> items = score ? selectedWith(score, definition->id) : std::vector<EngravingItem*>();
    if (items.empty()) {
        return;
    }

    endTextEditing();
    beginChange(TranslatableString("undoableAction", "Change symbol"));
    const String id = bringIntoScore(score, { definition }).front()->id;
    for (EngravingItem* item : items) {
        item->undoChangeProperty(Pid::SYMBOL_DEFINITION, id);
    }
    endChange({});
}

//---------------------------------------------------------
//   Drums
//---------------------------------------------------------

bool SymbolInserter::isDrumSelected() const
{
    const Score* score = this->score();
    if (!score) {
        return false;
    }
    const std::vector<EngravingItem*>& items = score->selection().elements();
    return std::any_of(items.cbegin(), items.cend(), [](const EngravingItem* item) {
        return item->isNote() && item->staff()->isDrumStaff(item->tick());
    });
}

Ret SymbolInserter::setDrumNotehead(const SymbolDefinitionPtr& head)
{
    Score* score = this->score();
    const std::optional<SymbolInsertion::Place> place = score ? SymbolInsertion::placeOfSelection(score) : std::nullopt;
    if (!place || !isDrumSelected()) {
        return make_ret(Ret::Code::UnknownError, muse::trc("symbols", "Select a note first."));
    }
    beginChange(TranslatableString("undoableAction", "Change notehead"));
    SymbolInsertion::setDrumNoteheads(score, *place, bringIntoScore(score, { head }).front());
    endChange({});
    library()->markUsed(head->id);
    return make_ok();
}

//---------------------------------------------------------
//   Performance notes
//---------------------------------------------------------

Ret SymbolInserter::addPerformanceNotes()
{
    const Score* current = this->score();
    if (!current) {
        return make_ret(Ret::Code::UnknownError);
    }
    endTextEditing();
    Score* score = current->masterScore();
    if (SymbolLibrary::usedIds(score).empty()) {
        return make_ret(Ret::Code::UnknownError, muse::trc("symbols", "There are no symbols in the score yet."));
    }

    std::vector<SymbolLegend::Entry> entries;
    for (const SymbolDefinitionPtr& definition : SymbolLegend::missing(score)) {
        entries.push_back({ definition, String::fromQString(SymbolNames::displayName(*definition)), definition->description });
    }
    if (entries.empty()) {
        return make_ret(Ret::Code::UnknownError, muse::trc("symbols", "The performance notes have all symbols already."));
    }

    beginChange(TranslatableString("undoableAction", "Add performance notes"));
    SymbolLegend::add(score, muse::mtrc("symbols", "Performance notes"), entries);
    endChange({});
    return make_ok();
}

//---------------------------------------------------------
//   A symbol of what is in the score
//---------------------------------------------------------

RetVal<SymbolDefinitionPtr> SymbolInserter::symbolOfSelection() const
{
    const Score* score = this->score();
    if (!score || score->selection().isNone()) {
        return RetVal<SymbolDefinitionPtr>(nothingSelected());
    }

    auto symbol = std::make_shared<SymbolDefinition>();
    symbol->id = SymbolDefinition::newId();
    symbol->name = muse::mtrc("symbols", "New symbol");
    symbol->layers = SymbolCapture::layersOf(score->selection().elements());
    if (symbol->layers.empty()) {
        return RetVal<SymbolDefinitionPtr>(make_ret(Ret::Code::UnknownError, muse::trc("symbols", "Nothing is drawn there.")));
    }
    if (score->selection().elements().front()->placeBelow()) {
        symbol->placement = PlacementV::BELOW;
    }
    if (!SymbolDefinitionRW::isWithinLimits(*symbol)) {
        return RetVal<SymbolDefinitionPtr>(make_ret(Ret::Code::UnknownError, muse::trc("symbols", "The symbol is too large.")));
    }
    return RetVal<SymbolDefinitionPtr>::make_ok(symbol);
}
