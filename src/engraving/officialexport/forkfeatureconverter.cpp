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
#include "forkfeatureconverter.h"

#include <algorithm>
#include <array>

#include <optional>
#include <string_view>
#include <unordered_set>

#include "draw/painter.h"
#include "draw/types/transform.h"
#include "draw/utils/pathrecorder.h"

#include "dom/accidental.h"
#include "dom/barline.h"
#include "dom/beam.h"
#include "dom/box.h"
#include "dom/chord.h"
#include "dom/drumset.h"
#include "dom/factory.h"
#include "dom/gradualtempochange.h"
#include "dom/hairpin.h"
#include "dom/image.h"
#include "dom/instrument.h"
#include "dom/keysig.h"
#include "dom/layoutbreak.h"
#include "dom/ledgerline.h"
#include "dom/measure.h"
#include "dom/musicshape.h"
#include "dom/note.h"
#include "dom/page.h"
#include "dom/part.h"
#include "dom/score.h"
#include "dom/segment.h"
#include "dom/slur.h"
#include "dom/slurtie.h"
#include "dom/spanner.h"
#include "dom/symbol.h"
#include "dom/system.h"
#include "dom/systemlock.h"
#include "dom/text.h"
#include "dom/textbase.h"
#include "dom/textlinebase.h"
#include "dom/tie.h"
#include "dom/tremolotwochord.h"
#include "dom/tuplet.h"
#include "dom/utils.h"
#include "rendering/score/linemiddletextlayout.h"
#include "rendering/score/tdraw.h"
#include "style/defaultstyle.h"
#include "symbols/symboldrawing.h"
#include "types/symnames.h"
#include "iengravingfont.h"
#include "iengravingfontsprovider.h"

#include "layoutsnapshot.h"
#include "upstreamformat.h"

using namespace mu::engraving;

ForkFeatureConverter::ForkFeatureConverter(Score* score, LayoutSnapshot& target, OfficialExportReport& report)
    : m_score(score), m_target(target), m_report(report)
{
}

void ForkFeatureConverter::convert()
{
    m_maskAllText = m_score->style().styleB(Sid::maskBarlinesForText);
    m_combinedAccidentals = m_score->style().styleB(Sid::bracketedAccidentalUseSmuflSym);

    pinBreaks();
    pinBeams();
    splitSlurs();
    splitLines();
    pinDirections();
    convertSymbols();
    convertLines();
    convertNoteheads();
    stripStyle();
    stripItems();
}

//! A slur drawn as several curves in a row, each ending where the next begins, becomes as many slurs
//! between the same two notes, one for each curve. Official draws a slur as a single curve, so this is
//! all it can show of such a shape; each of its slurs thins out towards its ends, which the fork's one
//! slur does not do where its curves meet.
void ForkFeatureConverter::splitSlurs()
{
    using Curve = std::array<PointF, 4>;

    std::vector<Slur*> slurs;
    for (const auto& pair : m_score->spanner()) {
        if (pair.second && pair.second->isSlur()) {
            slurs.push_back(toSlur(pair.second));
        }
    }

    for (Slur* slur : slurs) {
        // The curves of each of its segments, in the coordinates of the page
        std::vector<std::vector<Curve> > curves;
        size_t count = 0;
        for (SpannerSegment* spannerSegment : slur->spannerSegments()) {
            SlurSegment* segment = toSlurSegment(spannerSegment);
            const std::vector<SlurSegment::MultiBezierKnot>& knots = segment->multiBezierKnotData();
            if (!segment->useBezierKnotControls() || knots.empty() || !segment->system()
                || (count != 0 && knots.size() + 1 != count)) {
                curves.clear();
                break;
            }
            count = knots.size() + 1;

            const PointF origin = segment->pagePos();
            std::vector<Curve> chain;
            PointF start = origin + segment->ups(Grip::START).pos();
            for (size_t i = 0; i < count; ++i) {
                const bool last = i + 1 == count;
                const PointF end = origin + (last ? segment->ups(Grip::END).pos() : knots[i].knot.pos());
                const PointF control1 = origin + (i == 0 ? segment->ups(Grip::BEZIER1).pos() : knots[i - 1].outHandle.pos());
                const PointF control2 = origin + (last ? segment->ups(Grip::BEZIER2).pos() : knots[i].inHandle.pos());
                chain.push_back({ start, control1, control2, end });
                start = end;
            }
            curves.push_back(chain);
        }
        if (curves.empty()) {
            continue; // an ordinary slur, or one that is not laid out: stripItem() reports the latter
        }

        // One slur for each curve: the slur itself for the first
        std::vector<Slur*> pieces { slur };
        for (size_t i = 1; i < count; ++i) {
            Slur* piece = slur->clone();
            piece->assignNewEID();
            m_score->addElement(piece);
            pieces.push_back(piece);
        }
        const DirectionV direction = slur->up() ? DirectionV::UP : DirectionV::DOWN;
        for (size_t i = 0; i < count; ++i) {
            Slur* piece = pieces[i];
            piece->setSlurDirection(direction);
            // The pieces are in each other's way wherever they meet, and are not to make room for one another
            piece->setAutoplace(false);
            for (SpannerSegment* segment : piece->spannerSegments()) {
                segment->setAutoplace(false);
            }
            piece->resetProperty(Pid::SLUR_MULTI_BEZIER_ENABLED);
            piece->resetProperty(Pid::SLUR_MULTI_BEZIER_KNOT_COUNT);
            piece->resetProperty(Pid::SLUR_CURVE_MODE);
            for (size_t segmentIdx = 0; segmentIdx < curves.size(); ++segmentIdx) {
                const SpannerSegment* segment = slur->spannerSegments()[segmentIdx];
                ItemGeometry geometry = LayoutSnapshot::geometryOf(segment);
                geometry.curve = curves[segmentIdx][i];
                m_target.setSpannerSegment(piece, segmentIdx, geometry);
            }
        }
    }
}

//! Official has no text between the ends of a line. A line that has some becomes several in a row, each of which begins
//! with one of the texts, and which together look and play as the one line did
void ForkFeatureConverter::splitLines()
{
    struct Place { // on the pages
        size_t segment = 0;
        double x = 0.0;
    };
    struct Piece {
        String text;
        Fraction tick;
        Place start;
        double textLeft = 0.0;
    };

    std::vector<TextLineBase*> lines;
    for (const auto& pair : m_score->spanner()) {
        if (pair.second && pair.second->isTextLineBase()
            && (toTextLineBase(pair.second)->hasMiddleTexts() || toTextLineBase(pair.second)->lineAtTextMiddle())) {
            lines.push_back(toTextLineBase(pair.second));
        }
    }

    for (TextLineBase* line : lines) {
        // Official has the line on the baseline of its texts: they are moved down from there, and the whole of it up
        const TextLineBaseSegment* front = static_cast<TextLineBaseSegment*>(line->frontSegment());
        const Text* frontText = front && !front->text()->empty() ? front->text() : nullptr;
        double raise = 0.0;
        if (line->lineAtTextMiddle() && frontText && line->beginTextAlign() == AlignV::BASELINE) {
            raise = rendering::score::LineMiddleTextLayout::hyphenHeight(frontText) - 0.5 * line->absoluteFromSpatium(line->lineWidth());
            for (const Pid pid : { Pid::BEGIN_TEXT_OFFSET, Pid::CONTINUE_TEXT_OFFSET, Pid::END_TEXT_OFFSET }) {
                line->setProperty(pid, line->getProperty(pid).value<PointF>() + PointF(0.0, raise));
                line->setPropertyFlags(pid, PropertyFlags::UNSTYLED);
            }
        }
        line->setLineAtTextMiddle(false);

        const std::vector<Fraction> ticks = line->middleTextTicks();
        std::vector<ItemGeometry> geometries;
        std::vector<Fraction> systemStarts;
        std::vector<Piece> pieces { { line->beginText(), line->tick(), Place(), 0.0 } };
        for (SpannerSegment* spannerSegment : line->spannerSegments()) {
            const TextLineBaseSegment* segment = static_cast<TextLineBaseSegment*>(spannerSegment);
            const Measure* firstMeasure = segment->system() ? segment->system()->firstMeasure() : nullptr;
            geometries.push_back(LayoutSnapshot::geometryOf(segment));
            geometries.back().pagePos.ry() -= raise;
            systemStarts.push_back(firstMeasure ? firstMeasure->tick() : line->tick());
            if (geometries.size() == 1) {
                pieces.front().start.x = segment->pagePos().x();
            }
            for (const TextLineBaseSegment::MiddleText& middle : segment->middleTexts()) {
                // A line begins and ends at a beat there
                const Segment* left = m_score->tick2leftSegment(ticks[middle.index]);
                const Fraction beat = left ? left->tick() : ticks[middle.index];
                const String& text = line->middleTexts()[middle.index].text;
                if (beat <= pieces.back().tick) {
                    pieces.back().text += u" " + text;
                    continue;
                }
                const double x = middle.text->pagePos().x();
                pieces.push_back({ text, beat, { geometries.size() - 1, x }, x + middle.text->ldata()->bbox().left() });
            }
        }
        const double gap = line->absoluteFromSpatium(line->gapBetweenTextAndLine());
        const double duration = line->ticks().toDouble();
        const Fraction end = line->tick2();
        const String endText = line->endText();
        const HookType endHook = line->endHookType();
        const double factor = line->isGradualTempoChange() ? toGradualTempoChange(line)->tempoChangeFactor() : 1.0;
        auto factorAt = [&](const Fraction& tick) { return 1.0 + (factor - 1.0) * (tick - pieces.front().tick).toDouble() / duration; };

        line->setProperty(Pid::MIDDLE_TEXTS, line->propertyDefault(Pid::MIDDLE_TEXTS));
        m_target.removeSpanner(line);
        for (size_t i = 0; i < pieces.size(); ++i) {
            const Piece& piece = pieces[i];
            const bool isLast = i + 1 == pieces.size();
            const Fraction pieceEnd = isLast ? end : pieces[i + 1].tick;

            TextLineBase* part = line; // the line itself for the first
            if (i > 0) {
                part = toTextLineBase(line->clone());
                part->eraseSpannerSegments();
                part->assignNewEID();
                part->setTick(piece.tick);
            }
            part->setTicks(pieceEnd - piece.tick);
            auto set = [part](Pid pid, const PropertyValue& value) {
                part->setProperty(pid, value);
                part->setPropertyFlags(pid, PropertyFlags::UNSTYLED);
            };
            if (piece.text != part->beginText()) {
                set(Pid::BEGIN_TEXT, piece.text);
            }
            if (i > 0) {
                set(Pid::BEGIN_HOOK_TYPE, HookType::NONE);
            }
            if (pieces.size() > 1) {
                set(Pid::END_TEXT, isLast ? endText : String());
                set(Pid::END_HOOK_TYPE, isLast ? endHook : HookType::NONE);
            }
            if (!isLast && (part->isGradualTempoChange() || part->isHairpin())) {
                part->setProperty(Pid::SNAP_AFTER, false); // it ends where it is told to
            }
            if (part->isGradualTempoChange()) {
                part->setProperty(Pid::TEMPO_CHANGE_FACTOR, factorAt(pieceEnd) / factorAt(piece.tick));
            }
            if (i > 0) {
                m_score->addElement(part);
            }

            size_t lastSegment = isLast ? geometries.size() - 1 : pieces[i + 1].start.segment;
            const bool endsWithSystem = !isLast && lastSegment > piece.start.segment && pieceEnd <= systemStarts[lastSegment];
            if (endsWithSystem) {
                --lastSegment;
            }
            for (size_t k = piece.start.segment; k <= lastSegment; ++k) {
                ItemGeometry geometry = geometries[k];
                double right = geometry.pagePos.x() + geometry.pos2.x();
                if (k == piece.start.segment) {
                    geometry.pagePos.setX(piece.start.x);
                }
                if (k == lastSegment && !isLast && !endsWithSystem) {
                    right = pieces[i + 1].textLeft - gap;
                }
                geometry.pos2.setX(right - geometry.pagePos.x());
                m_target.setSpannerSegment(part, k - piece.start.segment, geometry);
            }
        }
    }
}

//! The color of a definition, for an item that has none of its own
static void setOwnColor(EngravingItem* item, const std::optional<Color>& color)
{
    if (color && item->getProperty(Pid::COLOR).value<Color>() == item->configuration()->defaultColor()) {
        item->setProperty(Pid::COLOR, *color);
    }
}

//! A symbol of the user that is a single glyph becomes an ordinary symbol, any other one an image
void ForkFeatureConverter::convertSymbols()
{
    std::vector<Symbol*> symbols;
    forEachItem(m_score, [&symbols](EngravingItem* item) {
        if (item->isSymbol() && !toSymbol(item)->definitionId().empty()) {
            symbols.push_back(toSymbol(item));
        }
    });

    // What is attached to a symbol that goes away is attached to what that was attached to
    auto removeSymbol = [this](Symbol* symbol) {
        EngravingItem* parent = symbol->parentItem();
        const std::vector<EngravingItem*> leafs = symbol->leafs();
        for (EngravingItem* leaf : leafs) {
            const ItemGeometry* geometry = m_target.find(leaf);
            ItemGeometry moved = geometry ? *geometry : LayoutSnapshot::geometryOf(leaf);
            symbol->remove(leaf);
            parent->add(leaf);
            moved.parent = parent;
            m_target.set(leaf, moved);
        }
        parent->remove(symbol);
        symbol->unlink();
        delete symbol;
    };

    // A frame that holds them beside its text is as high as they are: official only knows the text and the margins
    for (MeasureBase* measure = m_score->first(); measure; measure = measure->next()) {
        if (!measure->isTBox()) {
            continue;
        }
        TBox* frame = toTBox(measure);
        const double textHeight = frame->text()->ldata()->bbox().height();
        const double margins = (frame->topMargin() + frame->bottomMargin()) * DPMM;
        const double rest = (frame->ldata()->bbox().height() - margins - textHeight) * 0.5 / DPMM;
        const bool hasSymbol = std::any_of(symbols.cbegin(), symbols.cend(), [frame](const Symbol* symbol) {
            return symbol->parentItem() == frame;
        });
        if (hasSymbol && rest > 0.0) {
            frame->setTopMargin(frame->topMargin() + rest);
            frame->setBottomMargin(frame->bottomMargin() + rest);
        }
    }

    // The attached ones first, as they come after what they are attached to
    std::reverse(symbols.begin(), symbols.end());
    for (Symbol* symbol : symbols) {
        const SymbolDefinitionPtr definition = symbol->definition();
        if (!definition || SymbolDrawing::definitionShape(*definition, SymbolDrawing::params(symbol)).empty()) {
            m_report.addDropped(DroppedFeature::MissingSymbols);
            removeSymbol(symbol);
            continue;
        }

        const SymbolLayer layer = definition->layers.empty() ? SymbolLayer() : definition->layers.front();
        const bool isGlyph = definition->kind == SymbolKind::Symbol && definition->layers.size() == 1
                             && layer.type == SymbolLayer::Type::Glyph && muse::RealIsNull(layer.angle) && !layer.isMirrored;
        if (!isGlyph) {
            m_report.addDropped(DroppedFeature::SymbolsAsImages);
            addImageOf(symbol, symbol->parentItem());
            removeSymbol(symbol);
            continue;
        }

        ItemGeometry geometry = LayoutSnapshot::geometryOf(symbol);
        geometry.pagePos += muse::draw::Transform().rotate(symbol->symAngle()).map(layer.pos * SymbolDrawing::params(symbol).spatium);
        const double size = layer.scale * symbol->symbolsSize();
        // Official saves a size and a rotation only for a symbol with a font of its own
        const std::string font = layer.font.empty() ? m_score->engravingFont()->name() : layer.font.toStdString();
        const bool needsFont = !layer.font.empty() || !muse::RealIsEqual(size, 1.0) || !muse::RealIsNull(symbol->symAngle());

        symbol->setDefinitionId(String());
        symbol->setSym(SymNames::symIdByName(layer.glyph), needsFont ? m_score->engravingFonts()->fontByName(font) : nullptr);
        symbol->setProperty(Pid::SYMBOLS_SIZE, size);
        setOwnColor(symbol, layer.color ? layer.color : definition->color);
        symbol->setMinDistance(Spatium());
        m_target.set(symbol, geometry);
    }
}

//! A line of the user that official can draw stays a line. Any other one, a box and a contour become an image
//! in each system
void ForkFeatureConverter::convertLines()
{
    std::vector<TextLineBase*> lines;
    std::vector<SLine*> images;
    forEachItem(m_score, [&](EngravingItem* item) {
        if (item->isTextLineBase() && toTextLineBase(item)->definition()) {
            lines.push_back(toTextLineBase(item));
        } else if (item->isMusicShape()) {
            images.push_back(toMusicShape(item));
        }
    });

    auto isPlain = [](const SymbolLineCap& cap) {
        return cap.type == SymbolLineCap::Type::None
               || (cap.type == SymbolLineCap::Type::Hook && !cap.isRepeated && muse::RealIsNull(cap.strokeWidth)
                   && muse::RealIsNull(cap.gap) && muse::RealIsNull(cap.slant));
    };
    auto isPlainBody = [](const SymbolLineBody& body) {
        const bool hasOwnDots = body.dash == LineType::DOTTED && body.dashGap > 0.0;
        return body.type == SymbolLineBody::Type::Single && !body.hasRoundEnds && !hasOwnDots;
    };

    for (TextLineBase* line : lines) {
        const SymbolDefinitionPtr definition = line->definition();
        const bool isWholeLine = definition->body.middle.empty() && line->beginText().empty();
        if (isWholeLine && isPlainBody(definition->body) && isPlain(definition->startCap) && isPlain(definition->endCap)) {
            const PlacementV placement = line->placement();
            line->setProperty(Pid::SYMBOL_DEFINITION, String());

            auto set = [line](Pid pid, const PropertyValue& value) {
                line->setProperty(pid, value);
                line->setPropertyFlags(pid, PropertyFlags::UNSTYLED);
            };
            set(Pid::PLACEMENT, placement);
            set(Pid::LINE_WIDTH, Spatium(definition->body.width));
            set(Pid::LINE_STYLE, definition->body.dash);
            // Official counts them in widths of the line
            if (definition->body.dashLength > 0.0) {
                set(Pid::DASH_LINE_LEN, definition->body.dashLength / definition->body.width);
            }
            if (definition->body.dashGap > 0.0) {
                set(Pid::DASH_GAP_LEN, definition->body.dashGap / definition->body.width);
            }
            setOwnColor(line, definition->color);
            set(Pid::BEGIN_HOOK_TYPE, definition->startCap.type == SymbolLineCap::Type::Hook ? HookType::HOOK_90 : HookType::NONE);
            set(Pid::BEGIN_HOOK_HEIGHT, Spatium(definition->startCap.size));
            set(Pid::END_HOOK_TYPE, definition->endCap.type == SymbolLineCap::Type::Hook ? HookType::HOOK_90 : HookType::NONE);
            set(Pid::END_HOOK_HEIGHT, Spatium(definition->endCap.size));
        } else {
            images.push_back(line);
        }
    }

    for (SLine* line : images) {
        m_report.addDropped(DroppedFeature::SymbolsAsImages);
        for (const SpannerSegment* segment : line->spannerSegments()) {
            const Measure* firstMeasure = segment->system() ? segment->system()->firstMeasure() : nullptr;
            if (!firstMeasure) {
                continue;
            }
            const Fraction tick = std::max(line->tick(), firstMeasure->tick());
            if (Segment* parent = m_score->tick2leftSegment(tick, false, SegmentType::ChordRest)) {
                addImageOf(segment, parent);
            }
        }
        m_target.removeSpanner(line);
        for (SpannerSegment* segment : line->spannerSegments()) {
            if (segment->system()) {
                segment->system()->remove(segment);
            }
        }
        if (line->anchor() == Spanner::Anchor::NOTE) {
            line->startElement()->remove(line);
        } else {
            m_score->removeSpanner(line);
        }
        line->unlink();
        delete line;
    }
}

//! Official draws no ledger lines for a hidden note. Those that it leaves out belong to the outermost note
//! that needs them
static std::vector<const EngravingItem*> lostLedgerLines(const Note* note)
{
    std::vector<const EngravingItem*> lines;
    if (!note->visible()) {
        return lines;
    }
    const double tolerance = 0.25 * note->spatium();
    for (const LedgerLine* line : note->chord()->ledgerLines()) {
        const double direction = line->line() < 0 ? -1.0 : 1.0;
        const double y = line->pagePos().y() * direction;
        auto distance = [&](const Note* n) { return n->pagePos().y() * direction - y; };
        const bool isMine = distance(note) > -tolerance
                            && std::none_of(note->chord()->notes().cbegin(), note->chord()->notes().cend(), [&](const Note* other) {
            return other != note && other->visible() && distance(other) > -tolerance
                   && (!other->headDefinition() || distance(other) > distance(note));
        });
        if (isMine && line->visible()) {
            lines.push_back(line);
        }
    }
    return lines;
}

//! A picture of the user's notehead, attached to the note, whose own notehead is hidden
void ForkFeatureConverter::convertNoteheads()
{
    std::vector<Note*> notes;
    forEachItem(m_score, [&notes](EngravingItem* item) {
        if (item->isNote() && toNote(item)->headDefinition()) {
            notes.push_back(toNote(item));
        }
    });
    // All of the pictures first: the notes of a cluster are drawn as one
    for (Note* note : notes) {
        addImageOf(note, note, lostLedgerLines(note));
        m_report.addDropped(DroppedFeature::SymbolsAsImages);
    }
    for (Note* note : notes) {
        // The dots, the accidental and what is attached to the note are shown as before
        note->EngravingItem::setVisible(false);
        note->setProperty(Pid::SYMBOL_DEFINITION, String());
    }

    // A note that has its notehead from its drum has none of its own to take away
    for (Part* part : m_score->parts()) {
        for (const auto& pair : part->instruments()) {
            Drumset* drumset = pair.second->useDrumset() ? pair.second->drumset() : nullptr;
            for (int pitch = 0; drumset && pitch < DRUM_INSTRUMENTS; ++pitch) {
                drumset->drum(pitch).headDefinitionId = String();
            }
        }
    }
}

//! A picture of the item where it stands, for what official has no form for at all
void ForkFeatureConverter::addImageOf(const EngravingItem* item, EngravingItem* parent, const std::vector<const EngravingItem*>& alsoShown)
{
    const double pixelRatio = MScore::pixelRatio;
    const bool wasPrinting = m_score->printing();
    MScore::pixelRatio = 1.0;
    m_score->setPrinting(true); // in its own color, whatever is selected and however the screen shows it
    const muse::draw::PathRecorder::Items drawing = muse::draw::PathRecorder::record([&](muse::draw::Painter* painter) {
        for (const EngravingItem* other : alsoShown) {
            const PointF pos = other->pagePos() - item->pagePos();
            painter->translate(pos);
            rendering::score::TDraw::drawItem(other, painter);
            painter->translate(-pos);
        }
        rendering::score::TDraw::drawItem(item, painter);
    }, DPI);
    MScore::pixelRatio = pixelRatio;
    m_score->setPrinting(wasPrinting);

    const RectF box = muse::draw::PathRecorder::boundingRect(drawing);
    if (box.isEmpty()) {
        return;
    }

    Image* image = Factory::createImage(parent);
    image->setTrack(item->track());
    image->loadFromData("symbol.svg", muse::draw::PathRecorder::toSvg(drawing, box));
    image->setSizeIsSpatium(true);
    image->setSize(box.size() / image->spatium());
    image->setVisible(item->visible());
    parent->add(image);

    // Unlike a symbol, an image does not keep its measure out of a multimeasure rest, which would hide it
    if (Measure* measure = parent->findMeasure()) {
        measure->setBreakMultiMeasureRest(true);
        if (Measure* next = measure->nextMeasure()) {
            next->setBreakMultiMeasureRest(true);
        }
    }

    ItemGeometry geometry = LayoutSnapshot::geometryOf(image);
    geometry.pagePos = item->pagePos() + box.topLeft();
    m_target.set(image, geometry);
}

//---------------------------------------------------------
//   pinBreaks
//    Every system keeps its measures and every page its systems
//---------------------------------------------------------

void ForkFeatureConverter::pinBreaks()
{
    for (const System* system : m_score->systems()) {
        MeasureBase* first = system->first();
        MeasureBase* last = system->last();
        const bool lockable = first && last && (first->isMeasure() || first->isHBox())
                              && (last->isMeasure() || last->isHBox());
        if (lockable && !m_score->systemLocks()->lockContaining(first) && !m_score->systemLocks()->lockContaining(last)) {
            m_score->addSystemLock(new SystemLock(first, last));
        }
    }

    const std::vector<Page*>& pages = m_score->pages();
    for (size_t i = 0; i + 1 < pages.size(); ++i) {
        const std::vector<System*>& systems = pages[i]->systems();
        MeasureBase* last = systems.empty() ? nullptr : systems.back()->last();
        if (!last) {
            continue;
        }
        // A multimeasure rest is not saved: the break belongs to the last measure it stands for
        if (last->isMeasure() && toMeasure(last)->isMMRest()) {
            last = toMeasure(last)->mmRestLast();
        }
        if (last->pageBreak() || last->sectionBreak()) {
            continue;
        }

        LayoutBreak* pageBreak = Factory::createLayoutBreak(last);
        pageBreak->setLayoutBreakType(LayoutBreakType::PAGE);
        pageBreak->setTrack(0);
        last->add(pageBreak);
    }
}

//---------------------------------------------------------
//   pinBeams
//    A beam keeps the position layout has just given it, as if the user had dragged it there
//---------------------------------------------------------

static void keepFragment(BeamFragment& fragment, int fromIdx, int toIdx)
{
    fragment.py1[toIdx] = fragment.py1[fromIdx];
    fragment.py2[toIdx] = fragment.py2[fromIdx];
}

void ForkFeatureConverter::pinBeams()
{
    for (EngravingItem* item : LayoutSnapshot::laidOutItems(m_score)) {
        if (item->isBeam()) {
            Beam* beam = toBeam(item);
            if (beam->elements().empty() || beam->beamFragments().empty()) {
                continue;
            }

            bool allUp = true;
            bool allDown = true;
            for (const ChordRest* chordRest : beam->elements()) {
                if (chordRest->isChord()) {
                    (chordRest->up() ? allDown : allUp) = false;
                }
            }

            const int layoutIdx = beam->directionIdx();
            if (!beam->cross() && beam->direction() == DirectionV::AUTO && allUp != allDown) {
                const DirectionV direction = allUp ? DirectionV::UP : DirectionV::DOWN;
                beam->doSetDirection(direction);
                for (ChordRest* chordRest : beam->elements()) {
                    if (chordRest->isChord()) {
                        toChord(chordRest)->setStemDirection(direction);
                    }
                }
            }
            for (BeamFragment* fragment : beam->beamFragments()) {
                keepFragment(*fragment, layoutIdx, beam->directionIdx());
            }
            beam->setUserModified(true);
            beam->setGenerated(false);
        } else if (item->type() == ElementType::TREMOLO_TWOCHORD) {
            item_cast<TremoloTwoChord*>(item)->setUserModified(true);
        }
    }
}

//---------------------------------------------------------
//   pinDirections
//    Stems, slurs, ties and tuplets keep the side layout chose for them
//---------------------------------------------------------

void ForkFeatureConverter::pinDirections()
{
    forEachItem(m_score, [](EngravingItem* item) {
        if (item->isChord()) {
            Chord* chord = toChord(item);
            if (!chord->beam() && chord->stemDirection() == DirectionV::AUTO && chord->ldata()->isValid()) {
                chord->setStemDirection(chord->up() ? DirectionV::UP : DirectionV::DOWN);
            }
        } else if (item->isSlur() || item->isTie()) {
            SlurTie* slurTie = static_cast<SlurTie*>(item);
            if (slurTie->slurDirection() == DirectionV::AUTO && !slurTie->spannerSegments().empty()) {
                slurTie->setSlurDirection(slurTie->up() ? DirectionV::UP : DirectionV::DOWN);
            }
        } else if (item->isTuplet()) {
            Tuplet* tuplet = toTuplet(item);
            if (tuplet->direction() == DirectionV::AUTO && tuplet->ldata()->isValid()) {
                tuplet->setDirection(tuplet->isUp() ? DirectionV::UP : DirectionV::DOWN);
            }
        }
    });
}

//---------------------------------------------------------
//   stripStyle
//    Fork-only style keys go back to their defaults, which is upstream's behaviour
//---------------------------------------------------------

static bool endsWith(std::string_view text, std::string_view suffix)
{
    return text.size() >= suffix.size() && text.substr(text.size() - suffix.size()) == suffix;
}

void ForkFeatureConverter::stripStyle()
{
    MStyle& style = m_score->style();

    // Official has one distance for all key signature accidentals
    {
        bool sharps = false;
        bool flats = false;
        bool others = false;
        forEachItem(m_score, [&](EngravingItem* item) {
            if (!item->isKeySig()) {
                return;
            }
            for (const KeySym& keySym : toKeySig(item)->ldata()->keySymbols) {
                const std::string name(SymNames::nameForSymId(keySym.sym).ascii());
                if (name.find("Sharp") != std::string::npos) {
                    sharps = true;
                } else if (name.find("Flat") != std::string::npos) {
                    flats = true;
                } else {
                    others = true;
                }
            }
        });

        const Spatium sharpDistance = style.styleS(Sid::keysigSharpAccidentalDistance);
        const Spatium flatDistance = style.styleS(Sid::keysigFlatAccidentalDistance);
        const Spatium otherDistance = style.styleS(Sid::keysigAccidentalDistance);
        const Spatium distance = sharps ? sharpDistance : flats ? flatDistance : otherDistance;
        if ((flats && flatDistance != distance) || (others && otherDistance != distance)) {
            m_report.addDropped(DroppedFeature::KeySigAccidentalDistances);
        }
        style.set(Sid::keysigAccidentalDistance, distance);
    }

    // Official would move the beams pinned here to the nearest quarter space
    style.set(Sid::snapCustomBeamsToGrid, false);

    const MStyle& defaults = DefaultStyle::resolveStyleDefaults(style.defaultStyleVersion());
    bool letterSpacing = false;
    for (int i = 0; i < int(Sid::STYLES); ++i) {
        const Sid sid = Sid(i);
        if (UpstreamFormat::hasStyle(sid) || style.isDefault(sid)) {
            continue;
        }

        const std::string_view name = MStyle::valueName(sid);
        if (endsWith(name, "LetterSpacing")) {
            letterSpacing = true;
        } else if (sid == Sid::ledgerLineAutoCut) {
            m_report.addDropped(DroppedFeature::LedgerLineLengths);
        }
        style.set(sid, defaults.value(sid));
    }
    if (letterSpacing) {
        m_report.addDropped(DroppedFeature::LetterSpacing);
    }

    m_score->styleChanged();
}

//---------------------------------------------------------
//   stripItems
//    Fork-only properties go back to their defaults
//---------------------------------------------------------

void ForkFeatureConverter::stripItems()
{
    forEachItem(m_score, [this](EngravingItem* item) { stripItem(item); });
}

void ForkFeatureConverter::stripItem(EngravingItem* item)
{
    // Returns whether the property had a value of its own
    auto reset = [item](Pid pid) {
        const PropertyValue value = item->getProperty(pid);
        if (!value.isValid()) {
            return false;
        }
        const bool changed = value != item->propertyDefault(pid);
        item->resetProperty(pid);
        return changed;
    };
    auto drop = [this, &reset](Pid pid, DroppedFeature feature) {
        if (reset(pid)) {
            m_report.addDropped(feature);
        }
    };

    if (item->isNote()) {
        drop(Pid::LEDGER_LINE_LENGTH_OFFSET_LEFT, DroppedFeature::LedgerLineLengths);
        drop(Pid::LEDGER_LINE_LENGTH_OFFSET_RIGHT, DroppedFeature::LedgerLineLengths);
    } else if (item->isChord()) {
        Chord* chord = toChord(item);

        const std::map<int, LedgerLineOffsets> offsets = chord->ledgerLineOffsets();
        for (const auto& [line, lineOffsets] : offsets) {
            chord->setLedgerLineOffsets(line, LedgerLineOffsets());
            m_report.addDropped(DroppedFeature::LedgerLineLengths);
        }
        const std::set<int> hidden = chord->hiddenLedgerLines();
        for (int line : hidden) {
            chord->setLedgerLineHidden(line, false);
            m_report.addDropped(DroppedFeature::HiddenLedgerLines);
        }

        // Grace notes drawn before the barline are pinned there like everything else, but official cannot
        // show them on another system than their main note
        if (chord->graceBeforeBarline() && chord->explicitParent() && chord->explicitParent()->isChord()) {
            const Measure* measure = toChord(chord->explicitParent())->measure();
            if (chord->placeGraceNotesBeforeBarline() && measure && measure->isFirstInSystem()) {
                m_report.addDropped(DroppedFeature::GraceNotesBeforeSystemBreak);
            }
        }
        reset(Pid::GRACE_BEFORE_BARLINE);
        if (chord->isGrace()) {
            reset(Pid::LEADING_SPACE);
        }
    } else if (item->isTextBase()) {
        TextBase* text = toTextBase(item);
        drop(Pid::TEXT_LETTER_SPACING, DroppedFeature::LetterSpacing);
        if (text->isSlanted()) {
            m_report.addDropped(DroppedFeature::SlantedText);
        }
        reset(Pid::DIAGONAL);
        reset(Pid::TEXT_SLANT_ANGLE);
        if (text->maskBarlines() && !m_maskAllText) {
            m_report.addDropped(DroppedFeature::PerTextBarlineMask);
        }
        reset(Pid::MASK_BARLINES);
        if (item->isExpression()) {
            reset(Pid::SNAP_BEFORE_DYNAMICS);
        }
    } else if (item->isOttava()) {
        const bool broken = reset(Pid::OTTAVA_BREAK_POINTS_COUNT);
        if (reset(Pid::OTTAVA_ALLOW_BROKEN_LINE) && broken) {
            m_report.addDropped(DroppedFeature::BrokenOttavaLines);
        }
    } else if (item->isOttavaSegment()) {
        reset(Pid::OTTAVA_BREAK_POINT_1_OFFSET);
        reset(Pid::OTTAVA_BREAK_POINT_2_OFFSET);
        reset(Pid::OTTAVA_BREAK_POINT_3_OFFSET);
        reset(Pid::OTTAVA_BREAK_POINT_4_OFFSET);
    } else if (item->isHairpin()) {
        const Hairpin* hairpin = toHairpin(item);
        if (hairpin->verticalEnds() && hairpin->diagonal()) {
            m_report.addDropped(DroppedFeature::HairpinVerticalEnds);
        }
        reset(Pid::HAIRPIN_VERTICAL_ENDS);
    } else if (item->isSymbol()) {
        if (toSymbol(item)->isEditableBracketSymbol()) {
            bool changed = reset(Pid::SYMBOL_SHORT_SIDE_LENGTH);
            changed |= reset(Pid::SYMBOL_LONG_SIDE_LENGTH);
            changed |= reset(Pid::SYMBOL_TOP_HOOK_LENGTH);
            changed |= reset(Pid::SYMBOL_BOTTOM_HOOK_LENGTH);
            changed |= reset(Pid::LINE_WIDTH);
            if (changed) {
                m_report.addDropped(DroppedFeature::BracketSymbolSizes);
            }
        }
    } else if (item->isFSymbol()) {
        if (toFSymbol(item)->font().type() == muse::draw::Font::Type::MusicSymbolText) {
            m_report.addDropped(DroppedFeature::MusicSymbolTextCharacters);
        }
    } else if (item->isAccidental()) {
        // Official always draws the common accidentals and their parentheses as one glyph
        const Accidental* accidental = toAccidental(item);
        static const std::array<AccidentalType, 5> COMBINED { AccidentalType::FLAT2, AccidentalType::FLAT, AccidentalType::NATURAL,
                                                              AccidentalType::SHARP, AccidentalType::SHARP2 };
        if (!m_combinedAccidentals && accidental->bracket() == AccidentalBracket::PARENTHESIS
            && std::find(COMBINED.begin(), COMBINED.end(), accidental->accidentalType()) != COMBINED.end()) {
            m_report.addDropped(DroppedFeature::SeparateAccidentalParentheses);
        }
    } else if (item->isSlur()) {
        // What splitSlurs() could not turn into slurs of its own
        bool changed = reset(Pid::SLUR_MULTI_BEZIER_ENABLED);
        changed |= reset(Pid::SLUR_CURVE_MODE);
        reset(Pid::SLUR_MULTI_BEZIER_KNOT_COUNT);
        if (changed) {
            m_report.addDropped(DroppedFeature::SlurPiecesNotSplit);
        }
    } else if (item->isSlurSegment()) {
        reset(Pid::SLUR_MULTI_BEZIER_DATA);
        reset(Pid::SLUR_FROZEN_SHAPE);
    } else if (item->isTieSegment()) {
        if (!item->ldata()->mask().empty()) {
            m_report.addDropped(DroppedFeature::TieSignatureGaps);
        }
    } else if (item->isTuplet()) {
        reset(Pid::TUPLET_BRACKET_FIXED_SLANT);
    } else if (item->type() == ElementType::TREMOLO_TWOCHORD) {
        bool changed = reset(Pid::TREMOLO_START_X_OFFSET);
        changed |= reset(Pid::TREMOLO_START_Y_OFFSET);
        changed |= reset(Pid::TREMOLO_END_X_OFFSET);
        changed |= reset(Pid::TREMOLO_END_Y_OFFSET);
        if (changed) {
            m_report.addDropped(DroppedFeature::TremoloStrokeOffsets);
        }
    } else if (item->isParenthesis()) {
        bool changed = reset(Pid::PAREN_START_Y_OFFSET);
        changed |= reset(Pid::PAREN_END_Y_OFFSET);
        if (changed) {
            m_report.addDropped(DroppedFeature::ParenthesisEndOffsets);
        }
    } else if (item->isBarLine()) {
        const BarLine* barLine = toBarLine(item);
        if (const BarLine* connector = barLine->spanConnector()) {
            if (!connector->generated() || connector->barLineType() != barLine->barLineType()) {
                m_report.addDropped(DroppedFeature::BarlineConnectorEdits);
            }
        }
    }
}
