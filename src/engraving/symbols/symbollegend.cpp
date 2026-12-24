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
#include "symbollegend.h"

#include <algorithm>
#include <set>
#include <tuple>

#include "../dom/box.h"
#include "../dom/factory.h"
#include "../dom/masterscore.h"
#include "../dom/measure.h"
#include "../dom/mscore.h"
#include "../dom/symbol.h"
#include "../dom/text.h"

#include "symboldrawing.h"
#include "symbolinsertion.h"
#include "symbollibrary.h"

using namespace mu::engraving;

// In mm
static constexpr double MIN_MARGIN = 20.0;
static constexpr double MAX_MARGIN = 45.0;
static constexpr double SPACE_BESIDE_SYMBOL = 5.0;
static constexpr double SPACE_BETWEEN_ENTRIES = 1.5;
static constexpr double SPACE_AFTER_TITLE = 4.0;

static const Symbol* symbolOf(const MeasureBase* frame)
{
    for (const EngravingItem* item : frame->el()) {
        if (item->isSymbol() && !toSymbol(item)->definitionId().empty()) {
            return toSymbol(item);
        }
    }
    return nullptr;
}

std::vector<TBox*> SymbolLegend::frames(const Score* score)
{
    std::vector<TBox*> frames;
    for (MeasureBase* measure = score->first(); measure && !measure->isMeasure(); measure = measure->next()) {
        if (measure->isTBox() && symbolOf(measure)) {
            frames.push_back(toTBox(measure));
        }
    }
    return frames;
}

std::vector<SymbolDefinitionPtr> SymbolLegend::missing(Score* score)
{
    std::set<String> ids = SymbolLibrary::usedIds(score);
    for (const TBox* frame : frames(score)) {
        ids.erase(symbolOf(frame)->definitionId());
    }

    std::vector<SymbolDefinitionPtr> definitions;
    for (const String& id : ids) {
        const SymbolDefinitionPtr definition = score->masterScore()->symbolLibrary()->definition(id);
        if (definition && !SymbolInsertion::isPlainLine(id) && !SymbolInsertion::isPlainLine(definition->copyOf)) {
            definitions.push_back(definition);
        }
    }
    std::sort(definitions.begin(), definitions.end(), [](const SymbolDefinitionPtr& a, const SymbolDefinitionPtr& b) {
        return std::tie(a->kind, a->category, a->name) < std::tie(b->kind, b->category, b->name);
    });
    return definitions;
}

void SymbolLegend::add(Score* score, const String& title, const std::vector<Entry>& entries)
{
    if (entries.empty() || !score->firstMeasure()) {
        return;
    }

    const std::vector<TBox*> before = frames(score);
    MeasureBase* next = before.empty() ? score->firstMeasure() : before.back()->next();

    auto addFrame = [score, next](const String& text) {
        Score::InsertMeasureOptions options;
        options.cloneBoxToAllParts = false; // only when it is complete
        TBox* frame = toTBox(score->insertBox(ElementType::TBOX, next, options));
        frame->text()->setXmlText(text);
        frame->text()->checkCustomFormatting(text); // keeps it when the style of the score changes
        for (const Pid pid : { Pid::TOP_GAP, Pid::BOTTOM_GAP }) {
            frame->setProperty(pid, Spatium()); // the margins are the space between them
            frame->setPropertyFlags(pid, PropertyFlags::UNSTYLED);
        }
        return frame;
    };
    auto addToParts = [](TBox* frame) {
        frame->manageExclusionFromParts(false);
        for (EngravingObject* linked : frame->linkList()) {
            for (const Pid pid : { Pid::LEFT_MARGIN, Pid::TOP_MARGIN, Pid::BOTTOM_MARGIN, Pid::TOP_GAP, Pid::BOTTOM_GAP }) {
                linked->setProperty(pid, frame->getProperty(pid));
                linked->setPropertyFlags(pid, frame->propertyFlags(pid));
            }
        }
    };

    // The texts of all entries begin at the same place
    double margin = MIN_MARGIN;
    if (before.empty()) {
        for (const Entry& entry : entries) {
            const double width = SymbolDrawing::definitionShape(*entry.definition, SymbolDrawing::params(score->firstMeasure())).bbox().width();
            margin = std::clamp(width / DPMM + 2.0 * SPACE_BESIDE_SYMBOL, margin, MAX_MARGIN);
        }
        TBox* frame = addFrame(u"<b><font size=\"14\"/>" + TextBase::plainToXmlText(title) + u"</b>");
        frame->setBottomMargin(SPACE_AFTER_TITLE);
        addToParts(frame);
    } else {
        margin = before.back()->leftMargin();
    }

    TBox* last = nullptr;
    for (const Entry& entry : entries) {
        const String description = entry.description.empty() ? String() : u"\n" + entry.description;
        const String text = u"<b>" + TextBase::plainToXmlText(entry.name) + u"</b>" + TextBase::plainToXmlText(description);
        TBox* frame = addFrame(text);
        frame->setLeftMargin(margin);
        frame->setTopMargin(SPACE_BETWEEN_ENTRIES);
        frame->setBottomMargin(SPACE_BETWEEN_ENTRIES);

        Symbol* symbol = Factory::createSymbol(frame);
        symbol->setParent(frame);
        symbol->setTrack(0);
        symbol->setDefinitionId(entry.definition->id);
        frame->add(symbol);
        if (last) {
            addToParts(last);
        }
        last = frame;
    }

    // The music begins on a new page
    if (!before.empty() && before.back()->pageBreak()) {
        before.back()->undoSetPageBreak(false);
        last->undoSetPageBreak(true);
    } else if (before.empty()) {
        last->undoSetPageBreak(true);
    }
    addToParts(last);
}
