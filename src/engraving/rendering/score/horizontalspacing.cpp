/*
 * SPDX-License-Identifier: GPL-3.0-only
 * MuseScore-Studio-CLA-applies
 *
 * MuseScore Studio
 * Music Composition & Notation
 *
 * Copyright (C) 2023 MuseScore Limited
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
#include <cfloat>

#include "horizontalspacing.h"
#include "musicshapelayout.h"
#include "parenthesislayout.h"
#include "stemlayout.h"

#include "dom/barline.h"
#include "dom/beam.h"
#include "dom/chord.h"
#include "dom/engravingitem.h"
#include "dom/glissando.h"
#include "dom/lyrics.h"
#include "dom/masterscore.h"
#include "dom/measure.h"
#include "dom/note.h"
#include "dom/rest.h"
#include "dom/score.h"
#include "dom/stemslash.h"
#include "dom/staff.h"
#include "dom/stem.h"
#include "dom/system.h"
#include "dom/tie.h"
#include "dom/timesig.h"
#include "dom/tuplet.h"

using namespace mu::engraving;
using namespace mu::engraving::rendering::score;

//! Segments of older scores whose notes without auto-place are not spaced: see Segment::ignoresCollisions
static bool isSpacedAsBefore(const Segment* segment)
{
    if (!segment->ignoresCollisions()) {
        return false;
    }

    const std::vector<EngravingItem*>& items = segment->elist();
    return std::any_of(items.begin(), items.end(), [](const EngravingItem* item) {
        if (!item || !item->isChordRest()) {
            return false;
        }
        if (!item->autoplace() || !item->isChord()) {
            return !item->autoplace();
        }
        const std::vector<Note*>& notes = toChord(item)->notes();
        return std::any_of(notes.begin(), notes.end(), [](const Note* note) { return !note->autoplace(); });
    });
}

static bool shouldIgnoreCollisionBoxes(const Segment* first, const Segment* second)
{
    if (!first || !second) {
        return false;
    }

    if (!first->isChordRestType() || !second->isChordRestType()) {
        return false;
    }

    // Not upstream's behaviour: see MasterScore::officialCompat
    if (first->score()->officialCompat()) {
        return false;
    }

    // A note without auto-place still counts: it leaves its place through Pid::COLUMN_OFFSET, and must not change
    // the spacing of the notes around it
    return !first->style().styleB(Sid::autoplaceEnabled) || isSpacedAsBefore(first) || isSpacedAsBefore(second);
}

//! The part of the leading space that moves a segment and everything after it: see Segment::rigidLeadingSpace
static double rigidLeadingSpace(const Segment* segment)
{
    const bool isUsed = segment->isChordRestType() && !segment->score()->officialCompat();
    return isUsed ? segment->rigidLeadingSpace().toMM(segment->spatium()) : 0.0;
}

//! The part that takes part in the spacing
static double spacedLeadingSpace(const Segment* segment)
{
    return segment->extraLeadingSpace().toMM(segment->spatium()) - rigidLeadingSpace(segment);
}

static bool shouldIgnoreHorizontalSpacingItem(const EngravingItem* item)
{
    if (!item) {
        return false;
    }
    // With autoplace off, displaced grace noteheads (seconds) must not inflate packing.
    if (item->autoplace() || item->score()->officialCompat()) {
        return false;
    }
    if (item->isNote()) {
        return toNote(item)->isGrace();
    }
    if (item->isAccidental() || item->isNoteDot()) {
        const EngravingItem* parent = item->parentItem();
        return parent && parent->isNote() && toNote(parent)->isGrace();
    }
    return false;
}

static bool shouldIgnoreLedgerLinePair(const EngravingItem* item1, const EngravingItem* item2)
{
    // Upstream counts ledger lines in all horizontal spacing (see MasterScore::officialCompat).
    // The fork ignores them between segments (relying on ledgerLineAutoCut), but a note's own
    // parentheses still need to pad against its chord's ledger lines (Sid::parenthesisLedgerLinePadding).
    const bool hasLedgerLine = (item1 && item1->isLedgerLine() && !item1->score()->officialCompat())
                               || (item2 && item2->isLedgerLine() && !item2->score()->officialCompat());
    if (!hasLedgerLine) {
        return false;
    }

    if (item1 && item2 && (item1->isParenthesis() != item2->isParenthesis())
        && ParenthesisLayout::isInternalParenPadding(item1, item2)) {
        return false;
    }

    return true;
}

static double hungGraceLeftmostExtraMM(const Segment* seg)
{
    if (!seg || !seg->isEndBarLineType()) {
        return 0.0;
    }
    const Measure* measure = seg->measure();
    const Measure* nextMeasure = measure ? measure->nextMeasure() : nullptr;
    const Segment* firstCr = nextMeasure ? nextMeasure->first(SegmentType::ChordRest) : nullptr;
    if (!firstCr || !firstCr->rtick().isZero()) {
        return 0.0;
    }

    double extraMM = 0.0;
    for (const EngravingItem* el : firstCr->elist()) {
        if (!el || !el->isChord()) {
            continue;
        }
        const Chord* chord = toChord(el);
        if (!chord->placeGraceNotesBeforeBarline()) {
            continue;
        }
        const GraceNotesGroup& gnb = chord->graceNotesBefore();
        if (gnb.empty() || gnb.appendedSegment() != seg) {
            continue;
        }
        const Chord* leftmost = gnb.front();
        extraMM = std::max(extraMM, double(leftmost->extraLeadingSpace().toMM(leftmost->spatium())));
    }
    return extraMM;
}

//! The segments justifySystem() stretches
static bool isStretchedByJustification(const Segment* segment)
{
    return segment->isChordRestType() && segment->ticks() > Fraction(0, 1) && segment->visible() && segment->enabled()
           && !segment->allElementsInvisible() && segment->stretch() > 0.0;
}

//! What spaceSegments() puts into the width offset of a chord-rest segment for the leading space of the
//! segment after it
static double leadingSpacePart(const Segment* nextSeg, double leadingSpace, double naturalWidth)
{
    leadingSpace += hungGraceLeftmostExtraMM(nextSeg);
    return muse::RealIsNull(leadingSpace) ? 0.0 : std::max(leadingSpace, -naturalWidth);
}

// Official export: how much of the natural width of a note the leading space after it may take back
static constexpr double PIN_ROOM = 0.5;

double HorizontalSpacing::computeSpacingForFullSystem(System* system, double stretchReduction, double squeezeFactor,
                                                      bool overrideMinMeasureWidth, double spacingRatio, bool willBeJustified)
{
    TRACEFUNC;

    HorizontalSpacingContext ctx;
    ctx.system = system;
    ctx.spatium = system->spatium();

    ctx.stretchReduction = stretchReduction;
    ctx.squeezeFactor = squeezeFactor;
    ctx.spacingDensity = system->style().styleD(Sid::spacingDensity);
    ctx.spacingRatio = spacingRatio;
    ctx.overrideMinMeasureWidth = overrideMinMeasureWidth;

    ctx.xLeftBarrier = system->leftMargin();
    ctx.systemIsFull = true;

    // Official export: see pinSegment(). A system is squeezed with the leading space it has, as it will
    // be where the leading space comes from the file.
    const bool squeezing = stretchReduction != 1.0 || squeezeFactor != 1.0 || overrideMinMeasureWidth;
    ctx.pins = squeezing ? nullptr : system->score()->segmentPins();
    if (ctx.pins) {
        ctx.pinTension = willBeJustified ? pinTensionFor(system, ctx) : 0.0;
    }

    static constexpr int MAX_PIN_ATTEMPTS = 4;
    for (int attempt = 1;; ++attempt) {
        ctx.xCur = system->leftMargin();
        ctx.pinStretch = 0.0;
        ctx.pinTensionLimit = DBL_MAX;

        std::vector<Measure*> measureGroup;
        measureGroup.reserve(system->measures().size());

        for (MeasureBase* mb : system->measures()) {
            if (mb->isHBox()) {
                spaceMeasureGroup(measureGroup, ctx);
                measureGroup.clear();

                mb->mutldata()->setPosX(ctx.xCur);
                mb->computeMinWidth();
                ctx.xCur += mb->width();
            } else {
                measureGroup.push_back(toMeasure(mb));
            }
        }

        spaceMeasureGroup(measureGroup, ctx);

        // A pin was out of reach: once more, with the tension that reaches it
        if (!ctx.pins || ctx.pinTensionLimit >= ctx.pinTension || attempt == MAX_PIN_ATTEMPTS) {
            break;
        }
        ctx.pinTension = std::max(ctx.pinTensionLimit, 0.0);
    }

    return ctx.xCur;
}

//! Official export, see pinSegment(): the tension to pin the segments of a system for
double HorizontalSpacing::pinTensionFor(System* system, HorizontalSpacingContext& ctx)
{
    double tension = DBL_MAX;
    auto wanted = ctx.pins->tension.find(system->first());
    if (wanted != ctx.pins->tension.end()) {
        tension = wanted->second;
    }

    // No higher than the distance between two pins allows the notes between them
    bool hasFrom = false;
    double from = 0.0;
    double stretch = 0.0; // of the notes since the last pin
    double room = 0.0;    // what the leading space of the next segment may take back
    for (MeasureBase* mb : system->measures()) {
        if (!mb->isMeasure()) {
            hasFrom = false;
            stretch = 0.0;
            room = 0.0;
            continue;
        }
        for (Segment& segment : toMeasure(mb)->segments()) {
            if (ignoreSegmentForSpacing(&segment) || segment.isRightAligned()) {
                room = 0.0; // only the leading space of the very next segment is kept out of the stretching
                continue;
            }
            auto pin = ctx.pins->x.find(&segment);
            if (pin != ctx.pins->x.end()) {
                if (hasFrom && stretch > 0.0) {
                    tension = std::min(tension, (pin->second - from + room) / stretch);
                }
                hasFrom = true;
                from = pin->second;
                stretch = 0.0;
            }
            room = 0.0;
            if (segment.isChordRestType()) {
                const double naturalWidth = chordRestSegmentNaturalWidth(&segment, ctx); // sets the stretch
                if (isStretchedByJustification(&segment)) {
                    stretch += segment.stretch();
                    room = PIN_ROOM * naturalWidth;
                }
            }
        }
    }

    return tension == DBL_MAX ? 0.0 : std::max(tension, 0.0);
}

//! Official export (see OfficialLayoutBaker): gives the segment that has just been placed, and has not
//! got its leading space added yet, the leading space that brings it to its pin.
//!
//! A pin says where the segment is to stand in the end, when justification has stretched the system.
//! Justification stretches the distance from a chord-rest segment to the next segment to the stretch of
//! the segment times a tension that is the same all over the system, unless the distance is larger
//! than that already. The leading space of the next segment is kept out of this and added afterwards, up to
//! the natural width of the note, and only if that segment follows directly. So the leading space
//! asked for is the distance to the pin less what the note before is going to be stretched to. This
//! holds for any tension, which shifts width between stretching and leading space, as long as the tension
//! leaves the leading space room to make up the difference; where it does not, ctx.pinTensionLimit says
//! which tension would.
void HorizontalSpacing::pinSegment(size_t index, std::vector<SegmentPosition>& placedSegments, PinState& state,
                                   HorizontalSpacingContext& ctx)
{
    static constexpr double GRID = 1e-4; // in spatiums: the leading space is rounded, for the file

    auto setLead = [&](size_t idx, double lead) {
        Segment* seg = placedSegments[idx].segment;
        PinRecord& rec = state.records[idx];
        seg->setExtraLeadingSpace(Spatium(std::round(lead / ctx.spatium / GRID) * GRID));
        rec.lead = seg->extraLeadingSpace().toMM(ctx.spatium);
        if (rec.leadOwner >= 0) {
            PinRecord& owner = state.records[rec.leadOwner];
            const double part = leadingSpacePart(seg, rec.lead, owner.naturalWidth);
            placedSegments[rec.leadOwner].segment->addWidthOffset(part - owner.leadPart);
            owner.leadPart = part;
        }
    };

    // Making room for this segment may have pushed the ones before it along, off their pins
    for (size_t i = index; i > 0; --i) {
        SegmentPosition& position = placedSegments[i - 1];
        if (position.ignoreForSpacing) {
            continue;
        }
        PinRecord& rec = state.records[i - 1];
        const double movement = position.xPosInSystemCoords - rec.x;
        if (muse::RealIsNull(movement)) {
            break;
        }
        rec.base += movement;
        if (rec.pinned) {
            setLead(i - 1, rec.lead - movement);
            position.xPosInSystemCoords = rec.base + rec.lead;
        }
        rec.x = position.xPosInSystemCoords;
    }

    Segment* segment = placedSegments[index].segment;
    PinRecord& record = state.records[index];
    record.base = placedSegments[index].xPosInSystemCoords;
    record.lead = segment->extraLeadingSpace().toMM(ctx.spatium);

    if (segment->isRightAligned()) {
        return; // is moved up against the segment after it later on, and the distance is counted to that one
    }

    // The distance to this segment from the one before, as justification will see it
    bool stretches = false;
    bool leadKeptOut = false;
    double width = 0.0;        // without the leading space of this segment
    double stretched = 0.0;    // what justification stretches it to if it is less
    double stretch = 0.0;
    double naturalWidth = 0.0;
    if (state.last >= 0) {
        const Segment* previous = placedSegments[state.last].segment;
        const PinRecord& previousRecord = state.records[state.last];
        stretches = isStretchedByJustification(previous);
        leadKeptOut = record.leadOwner == state.last;
        width = record.base - placedSegments[state.last].xPosInSystemCoords - previous->widthOffset()
                + (leadKeptOut ? previousRecord.leadPart : 0.0);
        stretch = previous->stretch();
        stretched = ctx.pinTension * stretch;
        naturalWidth = previousRecord.naturalWidth;
    }

    auto pin = ctx.pins->x.find(segment);
    if (pin != ctx.pins->x.end()) {
        // The leading space that does it if justification leaves the distance alone
        const double unstretched = pin->second - record.base - ctx.pinStretch;
        double lead = unstretched;
        if (stretches && leadKeptOut) {
            lead = unstretched - std::max(0.0, stretched - width);
            if (lead < -naturalWidth) {
                // Beyond what is kept out, leading space shortens the distance that is stretched
                lead = unstretched;
                if (stretched > width + unstretched + naturalWidth) {
                    ctx.pinTensionLimit = std::min(ctx.pinTensionLimit, (width + unstretched + PIN_ROOM * naturalWidth) / stretch);
                    lead = -naturalWidth;
                }
            }
        } else if (stretches && stretched > width + unstretched) {
            // The leading space is part of the distance that is stretched: it cannot make it any shorter
            ctx.pinTensionLimit = std::min(ctx.pinTensionLimit, (width + unstretched) / stretch);
            lead = stretched - width;
        }
        setLead(index, lead);
        record.pinned = true;
    }

    if (stretches) {
        const double kept = leadKeptOut ? leadingSpacePart(segment, record.lead, naturalWidth) : 0.0;
        ctx.pinStretch += std::max(0.0, stretched - (width + record.lead - kept));
    }
    state.last = int(index);
}

double HorizontalSpacing::computeAdaptiveSpacingRatio(System* system, double targetSystemWidth)
{
    const MStyle& style = system->style();
    if (!style.styleB(Sid::useAdaptiveSpacingRatio)) {
        return 0.0; // disabled: caller falls back to Sid::measureSpacing
    }

    const double rDense = style.styleD(Sid::spacingRatioDense);
    const double rSparse = style.styleD(Sid::spacingRatioSparse);

    // Note density = number of chord/rest segments per spatium of available width.
    // Dense (note-crowded) systems -> rDense (flatter curve, protects short notes);
    // sparse systems -> rSparse (long notes spread proportionally to fill the line).
    int noteCount = 0;
    for (MeasureBase* mb : system->measures()) {
        if (!mb->isMeasure()) {
            continue;
        }
        for (Segment& seg : toMeasure(mb)->segments()) {
            if (seg.isChordRestType() && seg.ticks() > Fraction(0, 1) && seg.visible()
                && seg.enabled() && !seg.allElementsInvisible()) {
                ++noteCount;
            }
        }
    }

    const double spatium = system->spatium();
    if (noteCount == 0 || targetSystemWidth <= 0.0 || spatium <= 0.0) {
        return rSparse;
    }

    const double density = noteCount / (targetSystemWidth / spatium); // notes per spatium

    // Empirical thresholds (notes per spatium); may need tuning on reference scores
    // (a line of whole notes is ~0.08, a line of sixteenths ~0.5).
    const double densitySparse = style.styleD(Sid::spacingRatioSparseThreshold);
    const double densityDense = style.styleD(Sid::spacingRatioDenseThreshold);
    double t = (density - densitySparse) / (densityDense - densitySparse);
    t = std::clamp(t, 0.0, 1.0);

    return rSparse + t * (rDense - rSparse);
}

double HorizontalSpacing::updateSpacingForLastAddedMeasure(System* system, bool startOfContinuousLayoutRegion)
{
    TRACEFUNC;

    HorizontalSpacingContext ctx;
    ctx.system = system;
    ctx.spatium = system->spatium();
    ctx.xLeftBarrier = system->leftMargin();
    ctx.spacingDensity = system->style().styleD(Sid::spacingDensity);

    size_t measureCount = system->measures().size();
    IF_ASSERT_FAILED(measureCount > 0) {
        return 0.0;
    }

    MeasureBase* secondToLast = measureCount >= 2 ? system->measures()[measureCount - 2] : nullptr;
    MeasureBase* last = system->measures()[measureCount - 1];

    if (secondToLast) {
        ctx.xCur = secondToLast->x();
        if (secondToLast->isHBox() || last->isHBox() || startOfContinuousLayoutRegion) {
            ctx.xCur += secondToLast->width();
        }
    } else {
        ctx.xCur = system->leftMargin();
    }

    if (last->isHBox()) {
        last->mutldata()->setPosX(ctx.xCur);
        last->computeMinWidth();
        ctx.xCur += last->width();
    } else if (!secondToLast || secondToLast->isHBox() || startOfContinuousLayoutRegion) {
        spaceMeasureGroup({ toMeasure(last) }, ctx);
    } else {
        ctx.startMeas = toMeasure(last);
        spaceMeasureGroup({ toMeasure(secondToLast), toMeasure(last) }, ctx);
    }

    return ctx.xCur;
}

//! To be called when the system has its spacing, before it is made to fit the page: see Measure::naturalWidth
void HorizontalSpacing::recordNaturalWidths(System* system)
{
    for (MeasureBase* mb : system->measures()) {
        if (!mb->isMeasure()) {
            continue;
        }
        Measure* measure = toMeasure(mb);
        double width = measure->width();
        for (const Segment& segment : measure->segments()) {
            if (segment.header() || segment.trailer()) {
                width -= segment.width();
            }
        }
        measure->setNaturalWidth(width);
    }
}

void HorizontalSpacing::squeezeSystemToFit(System* system, double& curSysWidth, double targetSysWidth)
{
    TRACEFUNC;

    Measure* firstMeasure = system->firstMeasure();
    if (!firstMeasure) {
        return;
    }

    static constexpr double STRETCH_REDUCTION_STEP = 0.33;
    static constexpr double SQUEEZE_STEP = 0.2;

    double squeezeFactor = 1 - SQUEEZE_STEP; // Reduces shape paddings
    double stretchReduction = 1 - STRETCH_REDUCTION_STEP; // Reduces duration stretch

    while (curSysWidth > targetSysWidth && muse::RealIsEqualOrMore(squeezeFactor, 0.0)) {
        curSysWidth = HorizontalSpacing::computeSpacingForFullSystem(system, stretchReduction, squeezeFactor, true);
        squeezeFactor -= SQUEEZE_STEP;
        stretchReduction -= STRETCH_REDUCTION_STEP;
    }

    if (curSysWidth < targetSysWidth) {
        return;
    }

    // Things don't fit without collisions, so give up and allow collisions
    double smallerStep = 0.25 * SQUEEZE_STEP;
    double widthReduction = 1 - smallerStep;
    while (curSysWidth > targetSysWidth && muse::RealIsEqualOrMore(widthReduction, 0.0)) {
        for (MeasureBase* mb : system->measures()) {
            if (!mb->isMeasure()) {
                continue;
            }

            Measure* m = toMeasure(mb);
            double prevWidth = m->width();
            for (Segment& segment : m->segments()) {
                if (!segment.isChordRestType()) {
                    continue;
                }
                double curSegmentWidth = segment.width();
                segment.setWidth(curSegmentWidth * widthReduction);
            }
            m->respaceSegments();
            curSysWidth += m->width() - prevWidth;
        }
        widthReduction -= smallerStep;
    }
}

void HorizontalSpacing::justifySystem(System* system, double curSysWidth, double targetSystemWidth)
{
    double rest = targetSystemWidth - curSysWidth;
    if (muse::RealIsNull(rest)) {
        return;
    }

    IF_ASSERT_FAILED(rest > 0) {
        return;
    }

    std::vector<Spring> springs;

    for (MeasureBase* mb : system->measures()) {
        if (!mb->isMeasure()) {
            continue;
        }
        for (Segment& s : toMeasure(mb)->segments()) {
            if (s.isChordRestType() && s.ticks() > Fraction(0, 1) && s.visible() && s.enabled() && !s.allElementsInvisible()) {
                double springConst = 1 / s.stretch();
                double width = s.width() - s.widthOffset();
                double preTension = width * springConst;
                springs.emplace_back(springConst, width, preTension, &s);
            }
        }
    }

    stretchSegmentsToWidth(springs, rest);

    double x = system->leftMargin();
    for (MeasureBase* mb : system->measures()) {
        if (mb->isMeasure()) {
            toMeasure(mb)->respaceSegments();
        }
        mb->mutldata()->setPosX(x);
        x += mb->width();
    }
}

void HorizontalSpacing::spaceMeasureGroup(const std::vector<Measure*>& measureGroup, HorizontalSpacingContext& ctx)
{
    if (measureGroup.empty()) {
        return;
    }

    measureGroup.front()->mutldata()->setPosX(ctx.xCur);

    std::vector<Segment*> segList;
    segList.reserve(2 * measureGroup.size());

    int startSegIdx = -1;
    for (Measure* measure : measureGroup) {
        if (measure == ctx.startMeas) {
            startSegIdx = int(segList.size());
        }
        for (Segment& segment : measure->segments()) {
            segList.push_back(&segment);
        }
    }

    IF_ASSERT_FAILED(!segList.empty()) {
        return;
    }

    std::vector<SegmentPosition> segmentPositions = spaceSegments(segList, startSegIdx, ctx);
    moveRightAlignedSegments(segmentPositions, ctx);
    applyMovements(segmentPositions, size_t(std::max(startSegIdx, 0)), ctx);

    setPositionsAndWidths(segmentPositions);

    if (!ctx.overrideMinMeasureWidth) {
        enforceMinimumMeasureWidths(measureGroup);
    }

    Measure* lastMeas = measureGroup.back();
    ctx.xCur = lastMeas->x() + lastMeas->width();
}

std::vector<HorizontalSpacing::SegmentPosition> HorizontalSpacing::spaceSegments(const std::vector<Segment*>& segList, int startSegIdx,
                                                                                 HorizontalSpacingContext& ctx)
{
    std::vector<SegmentPosition> placedSegments;
    placedSegments.reserve(segList.size());

    PinState pinState; // official export: see pinSegment()
    if (ctx.pins) {
        pinState.records.resize(segList.size());
    }

    for (size_t i = 0; i < segList.size(); ++i) {
        Segment* curSeg = segList[i];
        if (ignoreSegmentForSpacing(curSeg)) {
            placedSegments.emplace_back(curSeg, ctx.xCur, /*ignoreForSpacing*/ true);
            continue;
        }

        if (static_cast<int>(i) < startSegIdx) {
            placedSegments.emplace_back(curSeg, curSeg->xPosInSystemCoords());
            ctx.xCur = curSeg->xPosInSystemCoords() + curSeg->width();
            continue;
        }

        curSeg->clearWidthOffset();

        if (placedSegments.empty() || ignoreAllSegmentsForSpacing(placedSegments)) {
            double xFirst = getFirstSegmentXPos(curSeg, ctx);
            ctx.xCur += xFirst;
            placedSegments.emplace_back(curSeg, ctx.xCur);
        } else {
            spaceAgainstPreviousSegments(curSeg, placedSegments, ctx);
        }

        if (ctx.pins) {
            pinSegment(i, placedSegments, pinState, ctx);
        }

        // Hung leftmost extra widens the previous CR (nextSegLeadingSpace steal) and must
        // not also shift the EndBarLine itself — at system end that pushes the barline
        // past the right margin and the extra is lost.
        double leadingSpace = spacedLeadingSpace(curSeg);
        placedSegments.back().xPosInSystemCoords += leadingSpace;
        // Rigidly carry the leading-space shift into the running cursor so that every
        // following segment moves with it. Without this, a negative leading space (a note
        // dragged left with auto-place off) moves only its own segment while the next note
        // stays put, so the removed space leaks into the gap after it.
        // Upstream does neither this nor the look past TimeTick segments below.
        const bool upstreamRules = curSeg->score()->officialCompat();
        if (!upstreamRules) {
            ctx.xCur += leadingSpace;
        }

        if (curSeg->isChordRestType()) {
            bool isFirstCROfSystem = curSeg->rtick().isZero() && curSeg->measure()->isFirstInSystem();
            if (isFirstCROfSystem) {
                double xMinSystemHeaderDist = ctx.system->leftMargin() + curSeg->style().styleMM(Sid::systemHeaderMinStartOfSystemDistance);
                placedSegments.back().xPosInSystemCoords = std::max(placedSegments.back().xPosInSystemCoords, xMinSystemHeaderDist);
                ctx.xCur = std::max(ctx.xCur, xMinSystemHeaderDist);
            }

            double chordRestSegWidth = chordRestSegmentNaturalWidth(curSeg, ctx);

            // Skip TimeTick / disabled / fully-invisible segments. Dragging dynamics, hairpins
            // or staff text inserts TimeTick anchors between ChordRest segments; those must not
            // steal extraLeadingSpace or suppress applyCrossBeamSpacingCorrection.
            Segment* nextSeg = nullptr;
            for (size_t j = i + 1; j < segList.size(); ++j) {
                if (upstreamRules || !ignoreSegmentForSpacing(segList[j])) {
                    nextSeg = segList[j];
                    break;
                }
            }
            if (nextSeg) {
                double nextSegLeadingSpace = spacedLeadingSpace(nextSeg) + hungGraceLeftmostExtraMM(nextSeg);
                if (!muse::RealIsNull(nextSegLeadingSpace)) {
                    nextSegLeadingSpace = std::max(nextSegLeadingSpace, -chordRestSegWidth);
                    curSeg->addWidthOffset(nextSegLeadingSpace);
                }
                if (ctx.pins && nextSeg == segList[i + 1]) {
                    // pinSegment() is going to change that leading space
                    PinRecord& record = pinState.records[i];
                    record.naturalWidth = chordRestSegWidth;
                    record.leadPart = leadingSpacePart(nextSeg, nextSeg->extraLeadingSpace().toMM(ctx.spatium), chordRestSegWidth);
                    pinState.records[i + 1].leadOwner = int(i);
                }
                // A clef in between stands in the space before the note, and leaves the beam as it is
                Segment* nextNoteSeg = nextSeg;
                if (!upstreamRules && nextSeg->isClefType()) {
                    nextNoteSeg = nextSeg->nextActive();
                    while (nextNoteSeg && (nextNoteSeg->isClefType() || ignoreSegmentForSpacing(nextNoteSeg))) {
                        nextNoteSeg = nextNoteSeg->nextActive();
                    }
                }
                if (nextNoteSeg && nextNoteSeg->isChordRestType()
                    && (evenStemCorrection(curSeg, ctx) || !shouldIgnoreCollisionBoxes(curSeg, nextNoteSeg))) {
                    applyCrossBeamSpacingCorrection(curSeg, nextNoteSeg, ctx, chordRestSegWidth);
                }
            }

            ctx.xCur += chordRestSegWidth;
        }

        if (ctx.pins) {
            pinState.records[i].x = placedSegments.back().xPosInSystemCoords;
        }
    }

    if (ctx.systemIsFull) {
        checkLyricsAgainstRightMargin(placedSegments, ctx);
        checkLargeTimeSigAgainstRightMargin(placedSegments);
    }

    return placedSegments;
}

bool HorizontalSpacing::ignoreSegmentForSpacing(const Segment* segment)
{
    return !segment->enabled() || !segment->isActive() || segment->allElementsInvisible();
}

bool HorizontalSpacing::ignoreAllSegmentsForSpacing(const std::vector<SegmentPosition>& segmentPositions)
{
    for (const SegmentPosition& segPos : segmentPositions) {
        if (!segPos.ignoreForSpacing) {
            return false;
        }
    }

    return true;
}

void HorizontalSpacing::spaceAgainstPreviousSegments(Segment* segment, std::vector<SegmentPosition>& prevSegPositions,
                                                     HorizontalSpacingContext& ctx)
{
    double x = -DBL_MAX;
    int prevCRSegmentsCount = 0;

    if (segment->measure()->isFirstInSystem()) {
        checkLyricsAgainstLeftMargin(segment, x, ctx);
    }

    bool segmentHasTimeSigAboveStaff = segment->hasTimeSigAboveStaves();

    for (size_t i = prevSegPositions.size(); i > 0; --i) {
        const SegmentPosition& prevSegPos = prevSegPositions[i - 1];
        if (prevSegPos.ignoreForSpacing) {
            continue;
        }

        Segment* prevSeg = prevSegPos.segment;
        double xPrevSeg = prevSegPos.xPosInSystemCoords;

        if (prevSeg->isChordRestType()) {
            ++prevCRSegmentsCount;
        }

        bool timeSigAboveBarlineCase = segmentHasTimeSigAboveStaff && prevSeg->isEndBarLineType() && prevSeg->tick() == segment->tick();
        bool timeSigAboveKeySigCase = segmentHasTimeSigAboveStaff && prevSeg->isType(SegmentType::KeySig)
                                      && prevSeg->tick() == segment->tick();
        bool timeSigAboveRepeatKeySigCase = segmentHasTimeSigAboveStaff && prevSeg->isType(SegmentType::KeySigRepeatAnnounce)
                                            && prevSeg->tick() == segment->tick();

        if (timeSigAboveBarlineCase) {
            x = xPrevSeg + prevSeg->minRight() - 0.5 * prevSeg->style().styleMM(Sid::barWidth); // align to the preceding barline
        } else if (timeSigAboveKeySigCase) {
            x = xPrevSeg + segment->minLeft(); // align to the preceding keySig
        } else if (timeSigAboveRepeatKeySigCase) {
            x = xPrevSeg + prevSeg->minRight();
        } else {
            bool ignoreCollisionBoxes = shouldIgnoreCollisionBoxes(prevSeg, segment);
            double minHorDist = ignoreCollisionBoxes ? 0.0 : minHorizontalDistance(prevSeg, segment, ctx.squeezeFactor);
            if (!ignoreCollisionBoxes) {
                minHorDist = std::max(minHorDist, spaceLyricsAgainstBarlines(prevSeg, segment, ctx));
            }
            double xNonCollision = xPrevSeg + minHorDist;
            x = std::max(x, xNonCollision);
        }

        if (x > ctx.xCur || timeSigAboveBarlineCase) {
            if (prevCRSegmentsCount > 0) {
                double spaceIncrease = (x - ctx.xCur) / prevCRSegmentsCount;
                double xMovement = spaceIncrease;
                for (size_t j = i; j < prevSegPositions.size(); ++j) {
                    SegmentPosition& segPos = prevSegPositions[j];
                    if (segPos.ignoreForSpacing) {
                        continue;
                    }
                    segPos.xPosInSystemCoords += xMovement;
                    if (segPos.segment->isChordRestType()) {
                        xMovement += spaceIncrease;
                    }
                }
            }

            ctx.xCur = x;
        }

        if (stopCheckingPreviousSegments(prevSegPos, SegmentPosition(segment, ctx.xCur))) {
            break;
        }
    }

    double xSeg = segment->isRightAligned() ? x : ctx.xCur;

    prevSegPositions.emplace_back(segment, xSeg);
}

bool HorizontalSpacing::stopCheckingPreviousSegments(const SegmentPosition& prevSegPos, const SegmentPosition& curSegPos)
{
    Segment* prevSeg = prevSegPos.segment;
    Segment* curSeg = curSegPos.segment;

    Fraction prevSegEndTick = prevSeg->tick() + prevSeg->ticks();
    Fraction curSegTick = curSeg->tick();

    if (prevSegEndTick >= curSegTick || curSeg->hasTimeSigAboveStaves()) {
        return false;
    }

    if (!curSeg->isChordRestType()) {
        return true;
    }

    bool curHasLyricsOrHarmony = false;
    double curX = curSegPos.xPosInSystemCoords;
    double curMinLeft = DBL_MAX;
    for (const Shape& shape : curSeg->shapes()) {
        for (const ShapeElement& shapeEl : shape.elements()) {
            curMinLeft = std::min(curMinLeft, shapeEl.left());
            if (const EngravingItem* item = shapeEl.item()) {
                if (item->isLyrics() || item->isHarmony()) {
                    curHasLyricsOrHarmony = true;
                }
            }
        }
    }
    curMinLeft += curX;

    bool prevHasLyricsOrHarmony = false;
    double prevX = prevSegPos.xPosInSystemCoords;
    double prevMinRight = -DBL_MAX;
    for (const Shape& shape : prevSeg->shapes()) {
        for (const ShapeElement& shapeEl : shape.elements()) {
            prevMinRight = std::max(prevMinRight, shapeEl.right());
            if (const EngravingItem* item = shapeEl.item()) {
                if (item->isLyrics() || item->isHarmony()) {
                    prevHasLyricsOrHarmony = true;
                }
            }
        }
    }
    prevMinRight += prevX;

    if (curHasLyricsOrHarmony == prevHasLyricsOrHarmony && curMinLeft > prevMinRight) {
        return true;
    }

    if (prevSeg->measure() != curSeg->measure() && prevSeg->measure() != curSeg->measure()->prevMM()) {
        return true;
    }

    return false;
}

void HorizontalSpacing::checkLyricsAgainstLeftMargin(Segment* segment, double& x, HorizontalSpacingContext& ctx)
{
    for (const Shape& staffShape : segment->shapes()) {
        for (const ShapeElement& shapeEl : staffShape.elements()) {
            if (shapeEl.item() && shapeEl.item()->isLyrics()) {
                x = std::max(x, ctx.xLeftBarrier - shapeEl.left());
            }
        }
    }
}

void HorizontalSpacing::checkLyricsAgainstRightMargin(std::vector<SegmentPosition>& segPositions, const HorizontalSpacingContext& ctx)
{
    const double systemEdge = segPositions.back().xPosInSystemCoords + segPositions.back().segment->minRight();
    const MStyle& style = ctx.system->style();
    const bool lyricsDashForce = style.styleB(Sid::lyricsDashForce);
    const bool lyricsMelismaForce = style.styleB(Sid::lyricsMelismaForce);
    const double minSpaceForDash = lyricsDashForce ? style.styleMM(Sid::lyricsDashPad) + style.styleMM(Sid::lyricsDashMinLength)
                                   + style.styleMM(Sid::lineEndToBarlineDistance) + segPositions.back().segment->minRight() : 0.0;
    const double minSpaceForMelisma = lyricsMelismaForce ? style.styleMM(Sid::lyricsMelismaPad) + style.styleMM(Sid::lyricsMelismaMinLength)
                                      + style.styleMM(Sid::lineEndToBarlineDistance) + segPositions.back().segment->minRight() : 0.0;

    int chordRestSegmentsCount = 0;

    for (size_t i = segPositions.size(); i > 1; --i) {
        SegmentPosition& segPos = segPositions[i - 1];
        double x = segPos.xPosInSystemCoords;
        Segment* seg = segPos.segment;
        if (!seg->measure()->isLastInSystem()) {
            break;
        }
        if (seg->isChordRestType()) {
            ++chordRestSegmentsCount;
        } else {
            continue;
        }
        double xMaxLyrics = x;
        for (const Shape& shape : seg->shapes()) {
            for (const ShapeElement& shapeEl : shape.elements()) {
                if (shapeEl.item() && shapeEl.item()->isLyrics()) {
                    const Lyrics* lyrics = toLyrics(shapeEl.item());
                    bool hasMelisma = lyrics->separator() && lyrics->separator()->isEndMelisma();
                    bool hasDash = lyrics->syllabic() == LyricsSyllabic::BEGIN || lyrics->syllabic() == LyricsSyllabic::MIDDLE;
                    double rightEdge = x + shapeEl.right();
                    if (hasDash) {
                        rightEdge += minSpaceForDash;
                    } else if (hasMelisma) {
                        rightEdge += minSpaceForMelisma;
                    }
                    xMaxLyrics = std::max(xMaxLyrics, rightEdge);
                }
            }
        }
        if (xMaxLyrics > systemEdge) {
            double lyricsOvershoot = xMaxLyrics - systemEdge;
            double spaceIncrease = lyricsOvershoot / chordRestSegmentsCount;
            double xMovement = spaceIncrease;
            for (size_t j = i; j < segPositions.size(); ++j) {
                SegmentPosition& sp = segPositions[j];
                sp.xPosInSystemCoords += xMovement;
                if (sp.segment->isChordRestType()) {
                    xMovement += spaceIncrease;
                }
            }
        }
    }
}

double HorizontalSpacing::spaceLyricsAgainstBarlines(Segment* firstSeg, Segment* secondSeg, const HorizontalSpacingContext& ctx)
{
    if (!(firstSeg->isType(SegmentType::ChordRest) && secondSeg->isType(SegmentType::BarLineType))
        && !(firstSeg->isType(SegmentType::BarLineType) && secondSeg->isType(SegmentType::ChordRest))) {
        return 0.0;
    }

    double w = 0.0;

    bool crSegIsBefore = firstSeg->isChordRestType();
    Segment* crSegment = crSegIsBefore ? firstSeg : secondSeg;
    Segment* barlineSegment = crSegIsBefore ? secondSeg : firstSeg;

    staff_idx_t nstaves = crSegment->score()->nstaves();
    const double paddingXHeightRatio = crSegment->style().styleD(Sid::lyricsAvoidBarlinesPadding);

    for (staff_idx_t staffIdx = 0; staffIdx < nstaves; ++staffIdx) {
        if (!ctx.system->staff(staffIdx)->show()) {
            continue;
        }

        staff_idx_t nextStaff = ctx.system->nextVisibleStaff(staffIdx);
        if (nextStaff == muse::nidx) {
            continue;
        }

        BarLine* barline = toBarLine(barlineSegment->element(staff2track(staffIdx)));
        if (!barline || barline->spanStaff() == 0) {
            continue;
        }

        Shape barlineShape = barline->shape().translate(barline->pos());

        track_idx_t startTrack = staff2track(staffIdx);
        track_idx_t endTrack = staff2track(nextStaff) + VOICES;
        for (track_idx_t track = startTrack; track < endTrack; ++track) {
            ChordRest* chordRest = toChordRest(crSegment->element(track));
            if (!chordRest) {
                continue;
            }

            for (Lyrics* lyrics : chordRest->lyrics()) {
                if (!(lyrics->avoidBarlines() && lyrics->visible() && lyrics->autoplace())) {
                    continue;
                }
                staff_idx_t lyricsStaffIdx = lyrics->staffIdx();
                if ((lyricsStaffIdx == staffIdx && lyrics->placeBelow()) || (lyricsStaffIdx == nextStaff && lyrics->placeAbove())) {
                    Shape lyricsShape = lyrics->shape().translate(lyrics->pos());
                    double minDist = crSegIsBefore ? lyricsShape.right() + barlineShape.left() : lyricsShape.left() + barlineShape.right();
                    const double padding = paddingXHeightRatio * lyrics->fontMetrics().xHeight();
                    minDist += padding;
                    w = std::max(w, minDist);
                }
            }
        }
    }

    return w;
}

void HorizontalSpacing::checkLargeTimeSigAgainstRightMargin(std::vector<SegmentPosition>& segPositions)
{
    SegmentPosition& cautionaryTSSegPos = segPositions.back();
    if (!cautionaryTSSegPos.segment->hasTimeSigAboveStaves()) {
        return;
    }

    const MStyle& style = cautionaryTSSegPos.segment->style();
    TimeSigVSMargin timeSigVSMargin = style.styleB(Sid::timeSigCenterOnBarline)
                                      ? style.styleV(Sid::timeSigVSMarginCentered).value<TimeSigVSMargin>()
                                      : style.styleV(Sid::timeSigVSMarginNonCentered).value<TimeSigVSMargin>();
    if (timeSigVSMargin != TimeSigVSMargin::RIGHT_ALIGN_TO_BARLINE) {
        return;
    }

    double xMax = 0.0;
    for (auto iter = segPositions.rbegin(); iter != segPositions.rend(); ++iter) {
        if (iter->segment->isType(SegmentType::EndBarLine | SegmentType::KeySigAnnounce)) {
            xMax = std::max(xMax, iter->xPosInSystemCoords + iter->segment->minRight());
        }
    }

    if (muse::RealIsNull(xMax)) {
        return;
    }

    double curTSPos = cautionaryTSSegPos.xPosInSystemCoords;
    double xMaxPos = xMax - cautionaryTSSegPos.segment->minRight();
    if (xMaxPos < curTSPos) {
        cautionaryTSSegPos.xPosInSystemCoords = xMaxPos;
    }
}

//! Moves the segments the user moved, with everything after them (a rigid leading space) or on their own
//! (Pid::COLUMN_OFFSET). As this comes after the spacing, it changes no other distance. It is kept in the width
//! offsets of the segments, so that justification finds the same distances to stretch as without it
void HorizontalSpacing::applyMovements(std::vector<SegmentPosition>& placedSegments, size_t startIndex,
                                       const HorizontalSpacingContext& ctx)
{
    if (ctx.system->score()->officialCompat()) {
        return;
    }

    double shift = 0.0;
    for (size_t i = startIndex; i < placedSegments.size(); ++i) {
        SegmentPosition& position = placedSegments[i];
        position.xPosInSystemCoords += shift;
        if (position.ignoreForSpacing || !position.segment->isChordRestType()) {
            continue;
        }

        const double space = rigidLeadingSpace(position.segment);
        const double offset = position.segment->columnOffset().toMM(ctx.spatium);
        if (!muse::RealIsNull(space)) {
            shift += moveWithFollowing(placedSegments, i, startIndex, space, ctx);
        }
        if (!muse::RealIsNull(offset)) {
            position.xPosInSystemCoords += offset;
            position.segment->addWidthOffset(-offset);
            addWidthOffsetBefore(placedSegments, i, startIndex, offset);
        }
    }
}

//! Moves a segment, and the clef that stands before it, as far as to the notes before them. Returns how far it moved.
//!
//! The width offset takes the whole distance, also where the notes before stop the segment: these are only its places
//! before justification, which may push it away from them again
double HorizontalSpacing::moveWithFollowing(std::vector<SegmentPosition>& placedSegments, size_t index,
                                            size_t startIndex, double distance, const HorizontalSpacingContext& ctx)
{
    const Segment* segment = placedSegments[index].segment;

    size_t first = index;
    double least = ctx.system->leftMargin();
    bool hasPrevious = false;
    for (size_t i = index; i > 0; --i) {
        const SegmentPosition& previous = placedSegments[i - 1];
        if (previous.ignoreForSpacing) {
            continue;
        }
        if (previous.segment->measure() == segment->measure() && previous.segment->isColumn()) {
            least = previous.xPosInSystemCoords;
            break;
        }
        if (!hasPrevious && previous.segment->isRightAligned()) {
            first = i - 1;
            continue;
        }
        if (!hasPrevious) {
            least = previous.xPosInSystemCoords + previous.segment->minRight();
            hasPrevious = true;
        }
        if (previous.segment->measure() != segment->measure()) {
            break;
        }
    }

    const double x = placedSegments[index].xPosInSystemCoords;
    const double movement = std::max(distance, std::min(least - x, 0.0));
    for (size_t i = first; i <= index; ++i) {
        placedSegments[i].xPosInSystemCoords += movement;
    }
    addWidthOffsetBefore(placedSegments, first, startIndex, distance);

    return movement;
}

void HorizontalSpacing::addWidthOffsetBefore(const std::vector<SegmentPosition>& placedSegments, size_t index,
                                             size_t startIndex, double offset)
{
    for (size_t i = index; i > startIndex; --i) {
        const SegmentPosition& previous = placedSegments[i - 1];
        if (!previous.ignoreForSpacing) {
            if (previous.segment->isChordRestType()) {
                previous.segment->addWidthOffset(offset);
            }
            return;
        }
    }
}

//! A segment the user moved on its own stops at its neighbours, also when they come closer in another layout
void HorizontalSpacing::keepMovedColumnsInOrder(Measure* measure)
{
    bool changed = false;
    for (Segment& segment : measure->segments()) {
        if (!segment.isChordRestType() || segment.columnOffset().isZero() || ignoreSegmentForSpacing(&segment)
            || segment.score()->officialCompat()) {
            continue;
        }

        const double least = segment.minColumnX();
        const double x = std::max(std::min(segment.x(), segment.maxColumnX()), least);
        const double movement = x - segment.x();
        Segment* previous = segment.prev();
        while (previous && ignoreSegmentForSpacing(previous)) {
            previous = previous->prev();
        }
        if (muse::RealIsNull(movement) || !previous) {
            continue;
        }

        previous->setWidth(previous->width() + movement);
        segment.setWidth(segment.width() - movement);
        segment.mutldata()->moveX(movement);
        changed = true;
    }

    if (changed) {
        measure->respaceSegments();
    }
}

void HorizontalSpacing::moveRightAlignedSegments(std::vector<SegmentPosition>& placedSegments, const HorizontalSpacingContext& ctx)
{
    for (size_t i = 0; i < placedSegments.size(); ++i) {
        Segment* segment = placedSegments[i].segment;
        if (!segment->isRightAligned()) {
            continue;
        }

        double x = DBL_MAX;

        for (size_t j = i + 1; j < placedSegments.size(); ++j) {
            SegmentPosition& segPos = placedSegments[j];
            if (segPos.ignoreForSpacing) {
                continue;
            }

            Segment* followingSeg = segPos.segment;
            if (followingSeg->hasTimeSigAboveStaves()) {
                continue;
            }
            if (followingSeg->measure() != segment->measure() && followingSeg->rtick().isNotZero()) {
                break;
            }
            double followingSegX = segPos.xPosInSystemCoords;
            double minDist = minHorizontalDistance(segment, followingSeg, ctx.squeezeFactor);

            if (followingSeg->isRightAligned() && muse::RealIsNull(minDist)) {
                continue;
            }

            x = std::min(x, followingSegX - minDist);
        }

        if (x != DBL_MAX) {
            placedSegments[i].xPosInSystemCoords = x;
            SegmentPosition& nextSegPos = placedSegments[i + 1];
            for (size_t j = i + 2; nextSegPos.ignoreForSpacing && j < placedSegments.size(); ++j) {
                nextSegPos = placedSegments[j];
            }
            double nextSegX = nextSegPos.xPosInSystemCoords;
            Segment* prevCRSeg = segment->prev(SegmentType::ChordRest);
            if (prevCRSeg) {
                prevCRSeg->addWidthOffset(-nextSegX + x);
            }
        }
    }
}

void HorizontalSpacing::checkCollisionsWithCrossStaffStems(const Segment* thisSeg, const Segment* nextSeg, staff_idx_t staffIdx,
                                                           double& curMinDist)
{
    std::vector<ChordRest*> itemsToCheck;
    itemsToCheck.reserve(VOICES);

    for (EngravingItem* el : nextSeg->elist()) {
        if (el && el->vStaffIdx() == staffIdx) {
            ChordRest* cr = toChordRest(el);
            if (cr->beam() && cr->beam()->cross()) {
                itemsToCheck.push_back(toChordRest(el));
            }
        }
    }

    for (ChordRest* cr : itemsToCheck) {
        Chord* potentialCollidingChord = nullptr;
        for (ChordRest* beamElement : cr->beam()->elements()) {
            if (beamElement->isChord() && beamElement->parent() == thisSeg) {
                potentialCollidingChord = toChord(beamElement);
                break;
            }
        }

        if (!potentialCollidingChord || potentialCollidingChord->up() != cr->up() || !potentialCollidingChord->stem()) {
            return;
        }

        bool checkStemCollision = (cr->up() && potentialCollidingChord->vStaffIdx() > cr->vStaffIdx())
                                  || (!cr->up() && potentialCollidingChord->vStaffIdx() < cr->vStaffIdx());
        if (!checkStemCollision) {
            return;
        }

        Stem* stem = potentialCollidingChord->stem();
        Shape prevStemShape = stem->shape().translated(stem->pos() + potentialCollidingChord->pos());
        // We don't know where this stem is vertically, but we know from the beam arrangement that
        // it's going to be crossed anyway, so we can space to it as if it had infinite height.
        prevStemShape.adjust(0.0, -100000, 0.0, 100000);

        const Shape& staffShape = nextSeg->staffShape(staffIdx);

        double minDist = minHorizontalDistance(prevStemShape, staffShape, stem->spatium());

        curMinDist = std::max(curMinDist, minDist);
    }
}

double HorizontalSpacing::chordRestSegmentNaturalWidth(Segment* segment, HorizontalSpacingContext& ctx)
{
    double segTotalStretch = durationStretch(segment, ctx);
    if (const EvenStemCorrection* correction = evenStemCorrection(segment, ctx)) {
        segTotalStretch *= correction->stretchFactor;
    }

    Measure* measure = segment->measure();
    double userStretch = std::clamp(measure->userStretch(), 0.1, 10.0); // TODO: enforce via UI, not here

    segTotalStretch *= userStretch;
    segment->setStretch(segTotalStretch);

    const double quarterNoteSpace = measure->style().styleS(Sid::spacingQuarterNoteSpace).val();
    double defaultQuarterNoteSpace = measure->spatium() * quarterNoteSpace;

    double naturalWidth = defaultQuarterNoteSpace * segTotalStretch * ctx.stretchReduction / ctx.spacingDensity;

    return naturalWidth;
}

double HorizontalSpacing::durationStretch(const Segment* segment, HorizontalSpacingContext& ctx)
{
    double stretch = 0.0;
    if (!crossRhythmDurationStretch(segment, ctx, stretch)) {
        stretch = computeSegmentDurationStretch(segment, segment->prev(SegmentType::ChordRest), ctx.spacingRatio);
    }

    return stretch;
}

bool HorizontalSpacing::crossRhythmDurationStretch(const Segment* segment, HorizontalSpacingContext& ctx,
                                                   double& durationStretch)
{
    const Measure* measure = segment->measure();
    const MStyle& style = segment->style();
    if (!style.styleB(Sid::keepEqualDurationSpacing) || measure->isMMRest()) {
        return false;
    }

    auto measureStretches = ctx.crossRhythmStretches.find(measure);
    if (measureStretches == ctx.crossRhythmStretches.end()) {
        double slope = ctx.spacingRatio > 0.0 ? ctx.spacingRatio : style.styleD(Sid::measureSpacing);
        measureStretches = ctx.crossRhythmStretches.emplace(measure, computeCrossRhythmStretches(measure, slope)).first;
    }

    auto stretch = measureStretches->second.find(segment);
    if (stretch == measureStretches->second.end()) {
        return false;
    }

    durationStretch = stretch->second;
    return true;
}

// Japanese engraving spacing: equal-duration spacing gives every segment the width of its own duration. Where voices cross (a note of one
// voice starts inside a note of another voice and ends after it), segments cut notes into pieces that add up to more
// than the note gets whole, so equal notes came out uneven: a tuplet against plain notes, even notes against dotted
// ones. In such a cross-rhythm, the voice that fills it with notes of one length (the shortest such voice) rules: each
// of its notes gets the width it has on its own, and the segments inside a note share that width in the proportions
// of the other voices. If the other voices need more room, the whole cross-rhythm widens evenly. A cross-rhythm grows
// over every tuplet it touches, so that a tuplet is spaced in one piece. Nested rhythms (shorter notes inside a longer
// one) and cross-rhythms without such a voice keep the plain equal-duration spacing.
std::unordered_map<const Segment*, double> HorizontalSpacing::computeCrossRhythmStretches(const Measure* measure,
                                                                                          double slope)
{
    struct Span {
        const ChordRest* chordRest = nullptr;
        Fraction start;
        Fraction end;
    };
    using Interval = std::pair<Fraction, Fraction>;

    std::vector<Span> spans; // in time order
    for (const Segment* segment = measure->first(SegmentType::ChordRest); segment;
         segment = segment->next(SegmentType::ChordRest)) {
        for (const EngravingItem* item : segment->elist()) {
            if (!item || !item->isChordRest() || !item->visible() || !item->staff()->show()
                || (item->isRest() && toRest(item)->isGap())) {
                continue;
            }
            const ChordRest* chordRest = toChordRest(item);
            spans.push_back({ chordRest, chordRest->tick(), chordRest->tick() + chordRest->actualTicks() });
        }
    }

    std::vector<Interval> crossRhythms;
    for (size_t i = 0; i < spans.size(); ++i) {
        for (size_t j = i + 1; j < spans.size() && spans[j].start < spans[i].end; ++j) {
            if (spans[j].chordRest->track() != spans[i].chordRest->track() && spans[i].start < spans[j].start
                && spans[i].end < spans[j].end) {
                crossRhythms.emplace_back(spans[i].start, spans[j].end);
            }
        }
    }
    if (crossRhythms.empty()) {
        return {};
    }

    std::vector<Interval> tuplets;
    for (const Span& span : spans) {
        if (const Tuplet* tuplet = span.chordRest->topTuplet()) {
            tuplets.emplace_back(tuplet->tick(), tuplet->tick() + tuplet->actualTicks());
        }
    }
    std::sort(tuplets.begin(), tuplets.end());
    tuplets.erase(std::unique(tuplets.begin(), tuplets.end()), tuplets.end());

    bool grown = true;
    while (grown) {
        grown = false;
        for (Interval& crossRhythm : crossRhythms) {
            for (const Interval& tuplet : tuplets) {
                bool touches = tuplet.first < crossRhythm.second && crossRhythm.first < tuplet.second;
                if (touches && (tuplet.first < crossRhythm.first || crossRhythm.second < tuplet.second)) {
                    crossRhythm.first = std::min(crossRhythm.first, tuplet.first);
                    crossRhythm.second = std::max(crossRhythm.second, tuplet.second);
                    grown = true;
                }
            }
        }

        std::sort(crossRhythms.begin(), crossRhythms.end());
        std::vector<Interval> merged;
        for (const Interval& crossRhythm : crossRhythms) {
            if (!merged.empty() && crossRhythm.first < merged.back().second) {
                merged.back().second = std::max(merged.back().second, crossRhythm.second);
            } else {
                merged.push_back(crossRhythm);
            }
        }
        crossRhythms = std::move(merged);
    }

    const MStyle& style = measure->style();
    const bool scaleSmallNotes = style.styleB(Sid::scaleRythmicSpacingForSmallNotes);
    const double smallNoteMag = style.styleD(Sid::smallNoteMag);
    const size_t trackCount = measure->score()->ntracks();

    std::unordered_map<const Segment*, double> stretches;
    for (const Interval& crossRhythm : crossRhythms) {
        std::vector<std::vector<const Span*> > voices(trackCount);
        for (const Span& span : spans) {
            track_idx_t track = span.chordRest->track();
            if (track < trackCount && span.start >= crossRhythm.first && span.end <= crossRhythm.second) {
                voices[track].push_back(&span);
            }
        }

        const std::vector<const Span*>* ruler = nullptr;
        Fraction rulerLength;
        for (const std::vector<const Span*>& notes : voices) {
            if (notes.size() < 2 || notes.front()->start != crossRhythm.first
                || notes.back()->end != crossRhythm.second) {
                continue;
            }
            const Fraction length = notes.front()->end - notes.front()->start;
            bool fills = true;
            for (size_t i = 1; i < notes.size() && fills; ++i) {
                fills = notes[i]->start == notes[i - 1]->end && notes[i]->end - notes[i]->start == length;
            }
            if (fills && (!ruler || length < rulerLength)) {
                ruler = &notes;
                rulerLength = length;
            }
        }
        if (!ruler) {
            continue;
        }

        // The share of a segment: its time share of the shortest note of another voice that sounds through it
        const double rulerNoteWidth = durationStretchForTicks(slope, rulerLength);
        std::vector<std::vector<std::pair<const Segment*, double> > > shares(ruler->size());
        std::vector<double> shareTotals(ruler->size(), 0.0);
        double widening = 1.0;
        for (size_t n = 0; n < ruler->size(); ++n) {
            const Span* note = (*ruler)[n];
            for (const Segment* segment = note->chordRest->segment(); segment && segment->tick() < note->end;
                 segment = segment->next(SegmentType::ChordRest)) {
                if (ignoreSegmentForSpacing(segment)) {
                    continue;
                }
                const Fraction start = segment->tick();
                const Fraction end = start + segment->ticks();
                const Span* shortest = nullptr;
                for (const Span& other : spans) {
                    if (other.start > start) {
                        break;
                    }
                    if (other.chordRest->track() != note->chordRest->track() && other.end >= end
                        && (!shortest || other.end - other.start < shortest->end - shortest->start)) {
                        shortest = &other;
                    }
                }
                const Fraction length = shortest ? shortest->end - shortest->start : rulerLength;
                const double share = durationStretchForTicks(slope, length) * (segment->ticks() / length).toDouble();
                shares[n].emplace_back(segment, share);
                shareTotals[n] += share;
            }
            widening = std::max(widening, shareTotals[n] / rulerNoteWidth);
        }

        for (size_t n = 0; n < ruler->size(); ++n) {
            if (shareTotals[n] <= 0.0) {
                continue;
            }
            double noteWidth = widening * rulerNoteWidth;
            if (scaleSmallNotes && (*ruler)[n]->chordRest->isSmall()) {
                noteWidth *= smallNoteMag;
            }
            for (const auto& [segment, share] : shares[n]) {
                stretches[segment] = noteWidth * share / shareTotals[n];
            }
        }
    }

    return stretches;
}

double HorizontalSpacing::computeSegmentDurationStretch(const Segment* curSeg, const Segment* prevSeg, double spacingRatio)
{
    if (curSeg->isMMRestSegment()) {
        return durationStretchForMMRests(curSeg);
    }

    Fraction segTicks = curSeg->ticks();
    Fraction shortestCR = curSeg->shortestChordRest();
    Fraction prevShortestCR = prevSeg ? prevSeg->shortestChordRest() : Fraction(0, 1);

    bool hasAdjacent = curSeg->isChordRestType() && shortestCR == segTicks;
    bool prevHasAdjacent = prevSeg && (prevSeg->isChordRestType() && prevShortestCR == prevSeg->ticks());

    double durStretch;
    const MStyle& style = curSeg->style();
    double slope = spacingRatio > 0.0 ? spacingRatio : style.styleD(Sid::measureSpacing);

    // Japanese engraving spacing: when keeping equal spacing for equal durations, space purely by this
    // segment's own duration (skip the polyphony shortest-note scaling), so identical
    // note values get identical width within a system.
    bool equalDurationSpacing = style.styleB(Sid::keepEqualDurationSpacing) && curSeg->isChordRestType();

    if (equalDurationSpacing || hasAdjacent || curSeg->measure()->isMMRest()) {
        durStretch = durationStretchForTicks(slope, segTicks);
    } else {
        // Polyrythms
        if (prevSeg && !prevHasAdjacent && prevShortestCR < shortestCR) {
            durStretch = durationStretchForTicks(slope, prevShortestCR) * (segTicks / prevShortestCR).toDouble();
        } else {
            durStretch = durationStretchForTicks(slope, shortestCR) * (segTicks / shortestCR).toDouble();
        }
    }

    if (style.styleB(Sid::scaleRythmicSpacingForSmallNotes) && needsCueSizeSpacing(curSeg)) {
        durStretch *= curSeg->style().styleD(Sid::smallNoteMag);
    }

    return durStretch;
}

double HorizontalSpacing::durationStretchForMMRests(const Segment* segment)
{
    static constexpr Fraction QUARTER = Fraction(1, 4);

    const MStyle& style = segment->style();
    const Measure* measure = segment->measure();

    Fraction timeSig = measure->timesig();
    bool constantWidth = style.styleB(Sid::mmRestConstantWidth);
    int mmRestWidthIncrementCap = style.styleI(Sid::mmRestMaxWidthIncrease);

    Fraction baseDuration = constantWidth ? style.styleI(Sid::mmRestReferenceWidth) * QUARTER : timeSig;
    Fraction durationIncrement = constantWidth ? QUARTER : Fraction(1, timeSig.denominator());
    int incrementCount = std::max(measure->mmRestCount() - style.styleI(Sid::mmRestBaseWidthMeasures), 0);
    incrementCount = std::min(incrementCount, mmRestWidthIncrementCap);

    Fraction resultDuration = baseDuration + incrementCount * durationIncrement;

    return durationStretchForTicks(style.styleD(Sid::measureSpacing), resultDuration);
}

double HorizontalSpacing::durationStretchForTicks(double slope, const Fraction& ticks)
{
    static constexpr Fraction REFERENCE_DURATION = Fraction(1, 4);

    Fraction durationRatio = ticks / REFERENCE_DURATION;

    return pow(slope, log2(durationRatio.toDouble()));
}

bool HorizontalSpacing::needsCueSizeSpacing(const Segment* segment)
{
    IF_ASSERT_FAILED(segment->isChordRestType()) {
        return false;
    }

    bool hasCueSizedCR = false;
    for (EngravingItem* item : segment->elist()) {
        if (!item) {
            continue;
        }
        const ChordRest* cr = toChordRest(item);
        if (cr->isSmall()) {
            hasCueSizedCR = true;
        } else if (cr->actualTicks() == segment->ticks()) {
            return false;
        }
    }

    return hasCueSizedCR;
}

double HorizontalSpacing::stemCenterX(const Chord* chord)
{
    const double x = chord->ldata()->pos().x() + StemLayout::stemPosX(chord);
    const Stem* stem = chord->stem();
    const double stemWidth = stem ? stem->lineWidthMag() : chord->style().styleMM(Sid::stemWidth) * chord->mag();
    return chord->up() ? x - 0.5 * stemWidth : x + 0.5 * stemWidth;
}

const HorizontalSpacing::EvenStemCorrection* HorizontalSpacing::evenStemCorrection(const Segment* segment,
                                                                                   HorizontalSpacingContext& ctx)
{
    const Measure* measure = segment->measure();
    if (!segment->style().styleB(Sid::crossStaffBeamEvenStems) || segment->score()->officialCompat()
        || measure->isMMRest()) {
        return nullptr;
    }

    auto corrections = ctx.evenStemCorrections.find(measure);
    if (corrections == ctx.evenStemCorrections.end()) {
        corrections = ctx.evenStemCorrections.emplace(measure, computeEvenStemCorrections(measure, ctx)).first;
    }

    auto correction = corrections->second.find(segment);
    return correction != corrections->second.end() ? &correction->second : nullptr;
}

// Spacing sets the noteheads evenly. Under a beam with stems both ways, the stems then come in pairs: a stem up is on
// the right of its head, a stem down on the left. What the eye follows there are the stems, so each segment gets the
// difference between the two as a width offset. Justification leaves the width offsets alone, so the stems stay
// even in a stretched system. Where something else needs more room (an accidental, a clef), only that step gets wider:
// the others are not stretched to match it.
HorizontalSpacing::EvenStemCorrections HorizontalSpacing::computeEvenStemCorrections(const Measure* measure,
                                                                                     HorizontalSpacingContext& ctx)
{
    struct Step {
        std::vector<const Segment*> segments;
        Fraction ticks;
        double stretch = 0.0;
        double widthOffset = 0.0;
    };

    std::unordered_map<const Segment*, std::vector<EvenStemCorrection> > found;
    std::unordered_set<const Beam*> seenBeams;

    for (const Segment* segment = measure->first(SegmentType::ChordRest); segment;
         segment = segment->next(SegmentType::ChordRest)) {
        for (const EngravingItem* item : segment->elist()) {
            const Beam* beam = item && item->isChordRest() ? toChordRest(item)->beam() : nullptr;
            if (!beam || !item->staff()->show() || !seenBeams.insert(beam).second || !beam->cross()) {
                continue;
            }

            std::vector<const Chord*> chords; // a rest under the beam has no stem
            bool hasStemsBothWays = false;
            for (const ChordRest* chordRest : beam->elements()) {
                if (chordRest->isChord() && !chordRest->isGrace() && chordRest->measure() == measure) {
                    chords.push_back(toChord(chordRest));
                    hasStemsBothWays = hasStemsBothWays || chords.back()->up() != chords.front()->up();
                }
            }
            if (!hasStemsBothWays) {
                continue;
            }

            std::vector<Step> steps;
            for (size_t i = 1; i < chords.size(); ++i) {
                const Chord* from = chords[i - 1];
                const Chord* to = chords[i];

                Step step;
                for (const Segment* s = from->segment(); s && s != to->segment(); s = s->next(SegmentType::ChordRest)) {
                    if (!ignoreSegmentForSpacing(s)) {
                        step.segments.push_back(s);
                        step.stretch += durationStretch(s, ctx);
                    }
                }
                if (step.segments.empty() || step.stretch <= 0.0) {
                    continue;
                }
                step.ticks = to->tick() - from->tick();
                step.widthOffset = stemCenterX(from) - stemCenterX(to);
                steps.push_back(std::move(step));
            }

            for (const Step& step : steps) {
                double widest = step.stretch;
                for (const Step& other : steps) {
                    if (other.ticks == step.ticks) {
                        widest = std::max(widest, other.stretch);
                    }
                }
                for (const Segment* s : step.segments) {
                    EvenStemCorrection correction;
                    correction.stretchFactor = widest / step.stretch;
                    correction.widthOffset = step.widthOffset * durationStretch(s, ctx) / step.stretch;
                    correction.isWholeStep = step.segments.size() == 1;
                    found[s].push_back(correction);
                }
            }
        }
    }

    EvenStemCorrections corrections;
    for (const auto& [segment, ofBeams] : found) {
        // Two beams at once: what suits both, or nothing if they pull in opposite directions
        EvenStemCorrection result = ofBeams.front();
        for (size_t i = 1; i < ofBeams.size(); ++i) {
            const EvenStemCorrection& other = ofBeams[i];
            const bool isOpposite = result.widthOffset * other.widthOffset < 0.0;
            result.widthOffset = isOpposite ? 0.0 : (result.widthOffset * i + other.widthOffset) / (i + 1);
            result.stretchFactor = std::max(result.stretchFactor, other.stretchFactor);
            result.isWholeStep = result.isWholeStep && other.isWholeStep;
        }
        corrections.emplace(segment, result);
    }

    return corrections;
}

void HorizontalSpacing::applyCrossBeamSpacingCorrection(Segment* thisSeg, Segment* nextSeg, HorizontalSpacingContext& ctx,
                                                        double& width)
{
    CrossBeamSpacing crossBeamSpacing = computeCrossBeamSpacing(thisSeg, nextSeg);

    const Score* score = thisSeg->score();
    const PaddingTable& paddingTable = score->paddingTable();
    const MStyle& style = score->style();

    double displacement = score->noteHeadWidth() - style.styleMM(Sid::stemWidth);

    // The ±notehead offset (push apart for up→down, tuck together for down→up) is optional. The
    // anti-overlap safety below (preventCrossStaffKerning / ensureMinStemDistance) always applies.
    if (const EvenStemCorrection* correction = evenStemCorrection(thisSeg, ctx)) {
        thisSeg->addWidthOffset(correction->widthOffset);
        width += correction->widthOffset;
        if (correction->isWholeStep && correction->widthOffset > 0.0) {
            double minStemDistance = displacement;
            if (crossBeamSpacing.hasOpposingBeamlets) {
                minStemDistance = style.styleMM(Sid::beamMinLen) * 2.0 + paddingTable.at(ElementType::BEAM).at(ElementType::BEAM);
            }
            width = std::max(width, correction->widthOffset + minStemDistance);
        }
    } else if (style.styleB(Sid::crossStaffBeamSpacingOffset)) {
        if (crossBeamSpacing.upDown && crossBeamSpacing.canBeAdjusted) {
            thisSeg->addWidthOffset(displacement);
            width += displacement;
        } else if (crossBeamSpacing.downUp && crossBeamSpacing.canBeAdjusted) {
            thisSeg->addWidthOffset(-displacement);
            width -= displacement;
        }

        if (crossBeamSpacing.upDown) {
            if (crossBeamSpacing.hasOpposingBeamlets) {
                double minBeamletClearance = style.styleMM(Sid::beamMinLen) * 2.0 + paddingTable.at(ElementType::BEAM).at(ElementType::BEAM);
                width = std::max(width, displacement + minBeamletClearance);
            } else {
                width = std::max(width, 2 * displacement);
            }
        }
    }

    if (crossBeamSpacing.preventCrossStaffKerning) {
        double padding = crossBeamSpacing.ensureMinStemDistance ? paddingTable.at(ElementType::STEM).at(ElementType::STEM)
                         : style.styleMM(Sid::minNoteDistance);
        width = std::max(width, score->noteHeadWidth() + padding);
    } else if (crossBeamSpacing.ensureMinStemDistance) {
        width = std::max(width, score->paddingTable().at(ElementType::STEM).at(ElementType::STEM));
    }
}

double HorizontalSpacing::minStemDistOnNonAdjacentCross(const Segment* thisSeg, const Segment* nextSeg)
{
    // Extreme edge-case of chords that are a) adjacent in a cross-staff beam but b) on non-adjacent segments
    // (which causes them to escape the previous cross-staff spacing checks) c) stemmed up->down (see #27786)
    double dist = -DBL_MAX;
    for (EngravingItem* item : nextSeg->elist()) {
        if (!item || !item->isChord()) {
            continue;
        }

        Chord* chord = toChord(item);
        if (!chord->stem() || chord->up() || !(chord->beam() && chord->beam()->cross())) {
            continue;
        }

        Beam* beam = chord->beam();
        std::vector<ChordRest*> beamElements = beam->elements();
        Chord* prevChordOnBeam = nullptr;
        for (size_t i = 0; i < beamElements.size(); ++i) {
            if (beamElements[i] == chord) {
                if (i > 0) {
                    ChordRest* prevChordRest = beamElements[i - 1];
                    prevChordOnBeam = prevChordRest->isChord() ? toChord(prevChordRest) : nullptr;
                }
                break;
            }
        }

        if (!prevChordOnBeam || prevChordOnBeam->parent() != thisSeg || !prevChordOnBeam->up() || !prevChordOnBeam->stem()) {
            continue;
        }

        double minStemDist = prevChordOnBeam->x() + prevChordOnBeam->stem()->x() - (chord->x() + chord->stem()->x());
        minStemDist += chord->score()->paddingTable().at(ElementType::STEM).at(ElementType::STEM);

        dist = std::max(dist, minStemDist);
    }

    return dist;
}

HorizontalSpacing::CrossBeamSpacing HorizontalSpacing::computeCrossBeamSpacing(Segment* thisSeg, Segment* nextSeg)
{
    CrossBeamSpacing crossBeamType;

    if (!thisSeg->isChordRestType() || !nextSeg || !nextSeg->isChordRestType()) {
        return crossBeamType;
    }

    bool preventCrossStaffKerning = false;
    bool ensureMinStemDistance = false;
    for (EngravingItem* e : thisSeg->elist()) {
        if (!e || !e->isChord() || !e->visible() || !e->staff()->visible()) {
            continue;
        }

        Chord* thisChord = toChord(e);
        ChordRest* nextCR = toChordRest(nextSeg->element(thisChord->track()));
        Chord* nextChord = nextCR && nextCR->isChord() ? toChord(nextCR) : nullptr;
        if (!nextChord) {
            continue;
        }

        int thisStaffMove = thisChord->staffMove();
        int nextStaffMove = nextChord->staffMove();
        if (thisStaffMove == nextStaffMove) {
            continue;
        }

        preventCrossStaffKerning = thisStaffMove > nextStaffMove;
        ensureMinStemDistance = (thisStaffMove > nextStaffMove && thisChord->up() && !nextChord->up())
                                || (thisStaffMove < nextStaffMove && thisChord->up() == nextChord->up());
    }

    crossBeamType.preventCrossStaffKerning = preventCrossStaffKerning;
    crossBeamType.ensureMinStemDistance = ensureMinStemDistance;

    bool upDown = false;
    bool downUp = false;
    bool canBeAdjusted = true;
    bool hasOpposingBeamlets = false;

    // Spacing can be adjusted for cross-beam cases only if there aren't
    // chords in other voices in this or next segment.
    for (EngravingItem* e : thisSeg->elist()) {
        if (!e || !e->isChordRest() || !e->staff()->visible()) {
            continue;
        }
        ChordRest* thisCR = toChordRest(e);
        if (!thisCR->visible() || thisCR->isFullMeasureRest() || (thisCR->isRest() && toRest(thisCR)->isGap())) {
            continue;
        }
        Beam* beam = thisCR->beam();
        if (!beam && thisCR->actualTicks() <= thisSeg->ticks()) {
            canBeAdjusted = false;
        }
        if (!beam || (beam->elements().size() == 2 && thisCR->up())) {
            continue;
        }
        for (EngravingItem* ee : nextSeg->elist()) {
            if (!ee || !ee->isChordRest() || !ee->staff()->visible()) {
                continue;
            }
            ChordRest* nextCR = toChordRest(ee);
            if (!nextCR->visible() || nextCR->isFullMeasureRest() || (thisCR->isRest() && toRest(thisCR)->isGap())) {
                continue;
            }
            if (!nextCR->beam()) {
                canBeAdjusted = false;
                continue;
            }
            if (nextCR->beam() != beam) {
                continue;
            }
            if (thisCR->up() == nextCR->up()) {
                return crossBeamType;
            }
            if (thisCR->up() && !nextCR->up()) {
                if (thisCR->beamlet() && nextCR->beamlet()) {
                    hasOpposingBeamlets = true;
                }
                upDown = true;
            }
            if (!thisCR->up() && nextCR->up()) {
                downUp = true;
            }
            if (upDown && downUp) {
                return crossBeamType;
            }
        }
    }

    crossBeamType.upDown = upDown;
    crossBeamType.downUp = downUp;
    crossBeamType.canBeAdjusted = canBeAdjusted;
    crossBeamType.hasOpposingBeamlets = hasOpposingBeamlets;

    return crossBeamType;
}

double HorizontalSpacing::computeMinMeasureWidth(Measure* m)
{
    const MStyle& style = m->style();
    double minWidth = style.styleMM(Sid::minMeasureWidth);
    double maxSysWidth = m->system()->width() - m->system()->leftMargin();

    if (maxSysWidth <= 0) {
        maxSysWidth = minWidth;
    }
    minWidth = std::min(minWidth, maxSysWidth);

    if (m->ticks() < m->timesig()) {
        minWidth *= (m->ticks() / m->timesig()).toDouble();
    }

    Segment* firstCRSegment = m->findFirstR(SegmentType::ChordRest, Fraction(0, 1));
    if (!firstCRSegment) {
        return minWidth;
    }
    if (firstCRSegment == m->firstEnabled()) {
        return minWidth;
    }

    double startPosition = firstCRSegment->x() - firstCRSegment->minLeft() - rigidLeadingSpace(firstCRSegment);
    if (firstCRSegment->hasAccidentals()) {
        startPosition -= style.styleMM(Sid::barAccidentalDistance);
    } else {
        startPosition -= style.styleMM(Sid::barNoteDistance);
    }

    minWidth += startPosition;
    minWidth = std::min(minWidth, maxSysWidth);

    return minWidth;
}

void HorizontalSpacing::enforceMinimumMeasureWidths(const std::vector<Measure*> measureGroup)
{
    for (size_t i = 0; i < measureGroup.size(); ++i) {
        Measure* measure = measureGroup[i];
        if (measure->isMMRest()) {
            continue; // minimum mmRest width is already enforced during spacing
        }
        double minWidth = computeMinMeasureWidth(measure);
        for (const Segment& segment : measure->segments()) {
            if (!ignoreSegmentForSpacing(&segment)) {
                minWidth += rigidLeadingSpace(&segment); // the measure gets wider by it, or narrower
            }
        }
        double diff = minWidth - measure->width();
        if (diff > 0) {
            stretchMeasureToTargetWidth(measure, minWidth);
            for (size_t j = i + 1; j < measureGroup.size(); ++j) {
                measureGroup[j]->mutldata()->moveX(diff);
            }
        }
    }
}

void HorizontalSpacing::stretchMeasureToTargetWidth(Measure* m, double targetWidth)
{
    IF_ASSERT_FAILED(targetWidth > m->width()) {
        return;
    }

    std::vector<Spring> springs;
    for (Segment& s : m->segments()) {
        if (s.isChordRestType() && s.visible() && s.enabled() && !s.allElementsInvisible()) {
            double springConst = 1 / s.stretch();
            double width = s.width() - s.widthOffset();
            double preTension = width * springConst;
            springs.emplace_back(springConst, width, preTension, &s);
        }
    }

    stretchSegmentsToWidth(springs, targetWidth - m->width());

    m->respaceSegments();
}

void HorizontalSpacing::stretchSegmentsToWidth(std::vector<Spring>& springs, double width)
{
    if (springs.empty() || muse::RealIsEqualOrLess(width, 0.0)) {
        return;
    }

    std::sort(springs.begin(), springs.end(), [](const Spring& a, const Spring& b) { return a.preTension < b.preTension; });
    double inverseSpringConst = 0.0;
    double force = 0.0;

    //! NOTE springs.cbegin() != springs.cend() because of the emptiness check at the top
    auto spring = springs.cbegin();
    do {
        inverseSpringConst += 1 / spring->springConst;
        width += spring->width;
        force = width / inverseSpringConst;
        ++spring;
    } while (spring != springs.cend() && !(force < spring->preTension));

    for (const Spring& spring2 : springs) {
        if (force > spring2.preTension) {
            double newWidth = force / spring2.springConst;
            spring2.segment->setWidth(newWidth + spring2.segment->widthOffset());
        }
    }
}

void HorizontalSpacing::setPositionsAndWidths(const std::vector<SegmentPosition>& segmentPositions)
{
    size_t segmentsSize = segmentPositions.size();
    for (size_t i = 0; i < segmentsSize; ++i) {
        const SegmentPosition& segPos = segmentPositions[i];
        Segment* curSeg = segPos.segment;
        double curX = segPos.xPosInSystemCoords;

        if (segPos.ignoreForSpacing) {
            curSeg->setWidth(0.0);
            continue;
        }

        Segment* nextSeg = curSeg;
        double nextX = curX;
        for (size_t j = i + 1; j < segmentsSize; ++j) {
            const SegmentPosition& nextSegPos = segmentPositions[j];
            if (!nextSegPos.ignoreForSpacing) {
                nextSeg = nextSegPos.segment;
                nextX = nextSegPos.xPosInSystemCoords;
                break;
            }
        }

        Measure* curSegMeasure = curSeg->measure();
        Measure* nextSegMeasure = nextSeg->measure();

        bool leadingNonCRException = ((nextSeg->isKeySigType() || nextSeg->isTimeSigType()
                                       || nextSeg->isClefType()) && !curSeg->isType(SegmentType::BarLineType));
        bool computeWidthByDifferenceFromNext = curSegMeasure == nextSegMeasure || nextSeg->isStartRepeatBarLineType()
                                                || leadingNonCRException;

        double segWidth = computeWidthByDifferenceFromNext ? nextX - curX : curSeg->minRight();

        curSeg->setWidth(segWidth);

        if (curSegMeasure != nextSegMeasure) {
            curSegMeasure->setWidth(curX + segWidth - curSegMeasure->x());
            nextSegMeasure->mutldata()->setPosX(curX + segWidth);
        }

        curSeg->setXPosInSystemCoords(curX);

        if (nextSeg == curSeg) {
            double nextSegWidth = 0.0;
            if (nextSeg->hasTimeSigAboveStaves()) {
                assert(i > 0);
                if (nextSeg->makeSpaceForTimeSigAboveStaves()) {
                    nextSegWidth = nextSeg->minRight();
                }
                Segment* prevSeg = segmentPositions[i - 1].segment;
                double xDiff = segmentPositions[i - 1].xPosInSystemCoords - curX;
                double minSpaceForPrevSeg = xDiff + prevSeg->minRight();
                if (prevSeg->trailer()) {
                    minSpaceForPrevSeg += prevSeg->style().styleMM(Sid::systemTrailerRightMargin);
                }
                nextSegWidth = std::max(nextSegWidth, minSpaceForPrevSeg);
            } else if (nextSeg->trailer()) {
                nextSegWidth = nextSeg->minRight() + nextSeg->style().styleMM(Sid::systemTrailerRightMargin);
            } else {
                nextSegWidth = nextSeg->minRight();
            }
            nextSeg->setWidth(nextSegWidth);
            nextSegMeasure->setWidth(nextX + nextSegWidth - nextSegMeasure->x());
            nextSeg->setXPosInSystemCoords(nextX);
        }
    }
}

double HorizontalSpacing::getFirstSegmentXPos(Segment* segment, HorizontalSpacingContext& ctx)
{
    const MStyle& style = segment->style();

    double x = 0.0;
    switch (segment->segmentType()) {
    case SegmentType::BeginBarLine:
        return 0.0;
    case SegmentType::ChordRest:
    {
        Shape leftBarrier(RectF(0.0, -0.5 * DBL_MAX, 0.0, DBL_MAX));
        x = minLeft(segment, leftBarrier);
        x += style.styleMM(segment->hasAccidentals() ? Sid::barAccidentalDistance : Sid::barNoteDistance);
        x = std::max(x, style.styleMM(Sid::systemHeaderMinStartOfSystemDistance).val());
        break;
    }
    case SegmentType::Clef:
    case SegmentType::HeaderClef:
        x = style.styleMM(Sid::clefLeftMargin);
        break;
    case SegmentType::KeySig:
        x = style.styleMM(Sid::keysigLeftMargin);
        break;
    case SegmentType::TimeSig:
        x = style.styleMM(Sid::timesigLeftMargin);
        break;
    default:
        x = 0.0;
    }

    return x * ctx.squeezeFactor;
}

//! The padding table of the score that the items of a shape belong to
static const PaddingTable* paddingTableOfShape(const Shape& shape)
{
    for (const ShapeElement& element : shape.elements()) {
        if (const EngravingItem* item = element.item()) {
            return &item->score()->paddingTable();
        }
    }
    return nullptr;
}

double HorizontalSpacing::minHorizontalDistance(const Shape& f, const Shape& s, double spatium, double squeezeFactor)
{
    double dist = -DBL_MAX;        // min real
    // The least padding and the kerning clearances only count between two items, one of each shape
    const PaddingTable* paddingTable = paddingTableOfShape(f);
    const double absoluteMinPaddingSp = paddingTable ? paddingTable->absoluteMinPadding() : 0.0;
    const KerningClearance clearance = paddingTable ? paddingTable->kerningClearance() : KerningClearance();
    double absoluteMinPadding = absoluteMinPaddingSp * spatium * squeezeFactor;
    for (const ShapeElement& r2 : s.elements()) {
        if (r2.isNull()) {
            continue;
        }

        const EngravingItem* item2 = r2.item();
        if (shouldIgnoreHorizontalSpacingItem(item2)) {
            continue;
        }

        double by1 = r2.top();
        double by2 = r2.bottom();
        for (const ShapeElement& r1 : f.elements()) {
            if (r1.isNull()) {
                continue;
            }

            const EngravingItem* item1 = r1.item();
            if (shouldIgnoreHorizontalSpacingItem(item1) || shouldIgnoreLedgerLinePair(item1, item2)) {
                continue;
            }

            double ay1 = r1.top();
            double ay2 = r1.bottom();
            double verticalClearance = computeVerticalClearance(item1, item2, spatium, clearance) * squeezeFactor;
            bool intersection = mu::engraving::intersects(ay1, ay2, by1, by2, verticalClearance);
            double padding = 0;
            KerningType kerningType = KerningType::NON_KERNING;
            if (item1 && item2) {
                padding = computePadding(item1, item2);
                padding *= squeezeFactor;
                padding = std::max(padding, absoluteMinPadding);
                kerningType = computeKerning(item1, item2);
            }

            if (kerningType == KerningType::ALLOW_COLLISION) {
                continue;
            }

            if (kerningType == KerningType::NON_KERNING
                || intersection
                || (r1.width() == 0 || r2.width() == 0)  // Temporary hack: shapes of zero-width are assumed to collide with everyghin
                || (!item1 && item2 && item2->isLyrics())) {
                dist = std::max(dist, r1.right() - r2.left() + padding);
                continue;
            }

            switch (kerningType) {
            case KerningType::KERN_UNTIL_LEFT_EDGE:
                dist = std::max(dist, r1.left() - r2.left());
                break;
            case KerningType::KERN_UNTIL_CENTER:
                dist = std::max(dist, r1.left() + 0.5 * r1.width() - r2.left());
                break;
            case KerningType::KERN_UNTIL_RIGHT_EDGE:
                dist = std::max(dist, r1.right() - r2.left());
                break;
            default:
                break;
            }
        }
    }
    return dist;
}

// Logic moved from Shape
double HorizontalSpacing::shapeSpatium(const Shape& s)
{
    for (auto it = s.elements().begin(); it != s.elements().end(); ++it) {
        if (it->item()) {
            return it->item()->spatium();
        }
    }
    return 0.0;
}

//---------------------------------------------------------
//   minHorizontalDistance
//    calculate the minimum layout distance to Segment ns
//---------------------------------------------------------

double HorizontalSpacing::minHorizontalDistance(const Segment* f, const Segment* ns, double squeezeFactor)
{
    if (shouldIgnoreCollisionBoxes(f, ns)) {
        return 0.0;
    }

    if (f->segmentType() & SegmentType::BarLineType) {
        if (ns->isStartRepeatBarLineType()) {
            if (f->isBeginBarLineType()) {
                return 0.0;
            }
            double prevBarlineWidth = f->minRight();
            double thickBarlineWidth = f->style().styleMM(Sid::endBarWidth);
            return std::max(prevBarlineWidth - thickBarlineWidth, 0.0);
        }
        if (ns->isMMRestSegment()) {
            return f->minRight() + f->style().styleMM(Sid::barNoteDistance);
        }
    }

    if (f->isHeaderClefType() && ns->hasTimeSigAboveStaves()) {
        Segment* possibleKeySig = f->nextActive();
        if (possibleKeySig && possibleKeySig->isKeySigType() && !ignoreSegmentForSpacing(possibleKeySig)) {
            return 0.0;
        }
        return f->minRight() + ns->minLeft() + f->style().styleMM(Sid::headerToLineStartDistance);
    }

    bool systemHeaderGap = needsHeaderSpacingExceptions(f, ns);

    double ww = -DBL_MAX;          // can remain negative
    double d = 0.0;
    Score* score = f->score();
    for (unsigned staffIdx = 0; staffIdx < f->shapes().size(); ++staffIdx) {
        if (score->staff(staffIdx) && !score->staff(staffIdx)->show()) {
            continue;
        }

        const Shape& fshape = f->staffShape(staffIdx);
        double sp = shapeSpatium(fshape);
        d = minHorizontalDistance(fshape, ns->staffShape(staffIdx), sp, squeezeFactor);
        if (systemHeaderGap) {
            // first chordrest of a staff should clear the widest header for any staff
            // so make sure segment is as wide as it needs to be
            d = std::max(d, f->staffShape(staffIdx).right());
        }

        if (f->isChordRestType() && ns->isChordRestType()) {
            checkCollisionsWithCrossStaffStems(f, ns, staffIdx, d);
        }

        ww = std::max(ww, d);
    }
    double w = std::max(ww, 0.0);        // non-negative

    // Header exceptions that need additional space (more than the padding)
    const double minClearDistance = f->style().styleS(Sid::systemHeaderMinClearDistance).val();
    double absoluteMinHeaderDist = minClearDistance * f->spatium() * squeezeFactor;
    if (systemHeaderGap) {
        if (f->isTimeSigType()) {
            double timeSigHeaderDist = squeezeFactor * f->style().styleMM(Sid::systemHeaderTimeSigDistance);
            w = std::max(w, f->minRight() + timeSigHeaderDist);
        } else {
            double headerDist = squeezeFactor * f->style().styleMM(Sid::systemHeaderDistance);
            w = std::max(w, f->minRight() + headerDist);
        }
        if (ns && ns->isStartRepeatBarLineType()) {
            // Align the thin barline of the start repeat to the header
            w -= f->style().styleMM(Sid::endBarWidth) + f->style().styleMM(Sid::endBarDistance);
        }
        double diff = w - f->minRight() - ns->minLeft();
        if (diff < absoluteMinHeaderDist) {
            w += absoluteMinHeaderDist - diff;
        }
    }

    // Multimeasure rest exceptions that need special handling
    if (f->measure() && f->measure()->isMMRest()) {
        if (ns->isChordRestType()) {
            double minDist = f->minRight();
            if (f->isClefType()) {
                minDist += f->score()->paddingTable().at(ElementType::CLEF).at(ElementType::REST);
            } else if (f->isKeySigType()) {
                minDist += f->score()->paddingTable().at(ElementType::KEYSIG).at(ElementType::REST);
            } else if (f->isTimeSigType()) {
                minDist += f->score()->paddingTable().at(ElementType::TIMESIG).at(ElementType::REST);
            }
            w = std::max(w, minDist);
        } else if (f->isChordRestType()) {
            double minWidth = f->style().styleMM(Sid::minMMRestWidth).val();
            if (!f->style().styleB(Sid::oldStyleMultiMeasureRests)) {
                minWidth += f->style().styleMM(Sid::multiMeasureRestMargin).val();
            }
            w = std::max(w, minWidth);
        }
    }

    // Allocate space to ensure minimum length of hanging ties or gliss at start of system
    // These only occur when one segment is a ChordRest and the other isn't
    // Allocate space to ensure minimum length of partial ties
    const double boxEdges = MusicShapeLayout::edgeSpace(f, ns);
    if (f->isChordRestType() == ns->isChordRestType()) {
        w = std::max(w, minStemDistOnNonAdjacentCross(f, ns));
        return w + boxEdges;
    }

    const bool repeatSeg = f->isStartRepeatBarLineType() || ns->isStartRepeatBarLineType();
    const bool endOfSystem = f->isChordRestType() && !(ns->isChordRestType() || ns->isStartRepeatBarLineType())
                             && (f->measure()->isLastInSystem() || f->measure()->next()->isHBox());
    const bool systemEnd = repeatSeg || endOfSystem;

    computeHangingLineWidth(f, ns, w, systemHeaderGap, systemEnd);

    return w + boxEdges;
}

bool HorizontalSpacing::needsHeaderSpacingExceptions(const Segment* seg, const Segment* nextSeg)
{
    static const std::unordered_set<SegmentType> HEADER_SEGMENT_TYPES = { SegmentType::HeaderClef,
                                                                          SegmentType::KeySig,
                                                                          SegmentType::KeySigStartRepeatAnnounce,
                                                                          SegmentType::Ambitus,
                                                                          SegmentType::TimeSig,
                                                                          SegmentType::TimeSigStartRepeatAnnounce };

    return muse::contains(HEADER_SEGMENT_TYPES, seg->segmentType())
           && seg->rtick().isZero() && !seg->hasTimeSigAboveStaves()
           && (nextSeg->measure()->isFirstInSystem() || nextSeg->measure()->prev()->isHBox())
           && (nextSeg->isStartRepeatBarLineType() || nextSeg->isChordRestType());
}

//---------------------------------------------------------
//   minLeft
//    Calculate minimum distance needed to the left shape
//    sl. Sl is the same for all staves.
//---------------------------------------------------------

double HorizontalSpacing::minLeft(const Segment* seg, const Shape& ls)
{
    double distance = 0.0;
    double sp = shapeSpatium(ls);
    for (const Shape& sh : seg->shapes()) {
        double d = minHorizontalDistance(ls, sh, sp, 1.0);
        if (d > distance) {
            distance = d;
        }
    }
    return distance;
}

double HorizontalSpacing::computePadding(const EngravingItem* item1, const EngravingItem* item2)
{
    if (item1->isParenthesis() != item2->isParenthesis()) {
        return ParenthesisLayout::computeParenthesisPadding(item1, item2);
    }
    const PaddingTable& paddingTable = item1->score()->paddingTable();
    ElementType type1 = item1->type();
    ElementType type2 = item2->type();

    double padding = paddingTable.at(type1).at(type2);
    double scaling = (item1->mag() + item2->mag()) / 2;

    if (type1 == ElementType::NOTE && isSpecialNotePaddingType(type2)) {
        computeNotePadding(toNote(item1), item2, padding, scaling);
    } else if (type1 == ElementType::LYRICS && isSpecialLyricsPaddingType(type2)) {
        computeLyricsPadding(toLyrics(item1), item2, padding);
    } else {
        padding *= scaling;
    }

    if (!item1->isLedgerLine() && item2->isRest()) {
        computeLedgerRestPadding(toRest(item2), padding);
    }

    return padding;
}

bool HorizontalSpacing::isSpecialNotePaddingType(ElementType type)
{
    switch (type) {
    case ElementType::NOTE:
    case ElementType::REST:
    case ElementType::STEM:
        return true;
    default:
        return false;
    }
}

void HorizontalSpacing::computeNotePadding(const Note* note, const EngravingItem* item2, double& padding, double scaling)
{
    const MStyle& style = note->style();

    bool sameVoiceNoteOrStem = (item2->isNote() || item2->isStem()) && note->track() == item2->track();
    bool areAdjacentByDuration = (note->rtick() + note->chord()->actualTicks()) == item2->rtick();
    if (sameVoiceNoteOrStem || areAdjacentByDuration) {
        bool intersection = note->shape().translate(note->pos()).intersects(item2->shape().translate(item2->pos()));
        if (intersection) {
            padding = std::max(padding, static_cast<double>(style.styleMM(Sid::minNoteDistance)));
        }
    }

    padding *= scaling;

    if (!(item2->isNote() || item2->isRest())) {
        return;
    }

    if (note->isGrace() && item2->isNote() && toNote(item2)->isGrace()) {
        // Grace-to-grace
        padding = std::max(padding, static_cast<double>(style.styleMM(Sid::graceToGraceNoteDist)));
    } else if (note->isGrace() && (item2->isRest() || (item2->isNote() && !toNote(item2)->isGrace()))) {
        // Grace-to-main
        padding = std::max(padding, static_cast<double>(style.styleMM(Sid::graceToMainNoteDist)));
    } else if (!note->isGrace() && item2->isNote() && toNote(item2)->isGrace()) {
        // Main-to-grace
        padding = std::max(padding, static_cast<double>(style.styleMM(Sid::graceToMainNoteDist)));
    }

    if (!note->fretString().empty() && item2->isNote()) { // This is a TAB fret mark
        padding *= style.styleD(Sid::tabFretPaddingScale);
    }

    if (!item2->isNote()) {
        return;
    }

    const Note* note2 = toNote(item2);
    if (note->lineAttachPoints().empty() || note2->lineAttachPoints().empty()) {
        return;
    }

    // Allocate space for minTieLength, minGlissandoLength & minBendLength
    const double minGuitarBendLength = style.styleS(Sid::minGuitarBendLength).val();
    for (LineAttachPoint laPoint1 : note->lineAttachPoints()) {
        if (!laPoint1.line()->addToSkyline()) {
            continue;
        }
        for (LineAttachPoint laPoint2 : note2->lineAttachPoints()) {
            if (laPoint1.line() != laPoint2.line()) {
                continue;
            }

            double minEndPointsDistance = 0.0;
            if (laPoint1.line()->isTie()) {
                minEndPointsDistance = style.styleMM(Sid::minTieLength);
            } else if (laPoint1.line()->isGlissando()) {
                bool straight = toGlissando(laPoint1.line())->glissandoType() == GlissandoType::STRAIGHT;
                double minGlissandoLength = straight
                                            ? style.styleMM(Sid::minStraightGlissandoLength)
                                            : style.styleMM(Sid::minWigglyGlissandoLength);
                minEndPointsDistance = minGlissandoLength;
            } else if (laPoint1.line()->isGuitarBend()) {
                double minBendLength = minGuitarBendLength * note->spatium();
                minEndPointsDistance = minBendLength;
            } else if (laPoint1.line()->isNoteLine()) {
                minEndPointsDistance = style.styleMM(Sid::minStraightGlissandoLength);
            }

            double lapPadding = (laPoint1.pos().x() - note->width()) + minEndPointsDistance - laPoint2.pos().x();
            lapPadding *= scaling;

            padding = std::max(padding, lapPadding);
        }
    }
}

void HorizontalSpacing::computeLedgerRestPadding(const Rest* rest2, double& padding)
{
    SymId restSym = rest2->ldata()->sym();
    switch (restSym) {
    case SymId::restWholeLegerLine:
    case SymId::restDoubleWholeLegerLine:
    case SymId::restHalfLegerLine:
        padding += rest2->ldata()->bbox().left();
        return;
    default:
        return;
    }
}

bool HorizontalSpacing::isSpecialLyricsPaddingType(ElementType type)
{
    switch (type) {
    case ElementType::NOTE:
    case ElementType::REST:
    case ElementType::LYRICS:
        return true;
    default:
        return false;
    }
}

void HorizontalSpacing::computeLyricsPadding(const Lyrics* lyrics1, const EngravingItem* item2, double& padding)
{
    const MStyle& style = lyrics1->style();

    bool leaveSpaceForMelisma = lyrics1->separator() && lyrics1->separator()->isEndMelisma() && style.styleB(Sid::lyricsMelismaForce);
    if (leaveSpaceForMelisma) {
        double spaceForMelisma = style.styleMM(Sid::lyricsMelismaMinLength).val() + 2 * style.styleMM(Sid::lyricsMelismaPad).val();
        padding = std::max(padding, spaceForMelisma);
        return;
    }

    if (item2->isLyrics()) {
        LyricsSyllabic syllabicType = lyrics1->syllabic();
        bool leaveSpaceForDash = (syllabicType == LyricsSyllabic::BEGIN || syllabicType == LyricsSyllabic::MIDDLE)
                                 && style.styleB(Sid::lyricsDashForce);
        if (leaveSpaceForDash) {
            double spaceForDash = style.styleMM(Sid::lyricsDashMinLength).val() + 2 * style.styleMM(Sid::lyricsDashPad).val();
            padding = std::max(padding, spaceForDash);
        }
    }
}

KerningType HorizontalSpacing::computeKerning(const EngravingItem* item1, const EngravingItem* item2)
{
    if (item1->isArticulationOrFermata() || item2->isArticulationOrFermata()) {
        return computeArticulationAndFermataKerning(item1, item2);
    }

    if (ignoreItems(item1, item2)) {
        return KerningType::ALLOW_COLLISION;
    }

    if (isSameVoiceKerningLimited(item1) && isSameVoiceKerningLimited(item2) && item1->track() == item2->track()) {
        return KerningType::NON_KERNING;
    }

    if ((isNeverKernable(item1) || isNeverKernable(item2))
        && !(isAlwaysKernable(item1) || isAlwaysKernable(item2))) {
        return KerningType::NON_KERNING;
    }

    return doComputeKerningType(item1, item2);
}

double HorizontalSpacing::computeVerticalClearance(const EngravingItem* item1, const EngravingItem* item2,
                                                   double spatium, const KerningClearance& clearance)
{
    // To be possibly expanded to more cases
    if (item2 && item2->isAccidental()) {
        return clearance.accidental * spatium;
    } else if ((item1 && item1->isParenthesis()) || (item2 && item2->isParenthesis())) {
        return clearance.parenthesis * spatium;
    }

    return clearance.standard * spatium;
}

bool HorizontalSpacing::isSameVoiceKerningLimited(const EngravingItem* item)
{
    ElementType type = item->type();

    switch (type) {
    case ElementType::NOTE:
    case ElementType::NOTEDOT:
    case ElementType::REST:
    case ElementType::STEM:
    case ElementType::CHORDLINE:
    case ElementType::BREATH:
        return true;
    default:
        return false;
    }
}

bool HorizontalSpacing::isNeverKernable(const EngravingItem* item)
{
    ElementType type = item->type();

    switch (type) {
    case ElementType::CLEF:
        if (toClef(item)->isMidMeasureClef()) {
            return false;
        }
    // fall through
    case ElementType::KEYSIG:
    case ElementType::BAR_LINE:
        return true;
    case ElementType::TIMESIG:
        return !toTimeSig(item)->isAboveStaves();
    default:
        return false;
    }
}

bool HorizontalSpacing::isAlwaysKernable(const EngravingItem* item)
{
    return item->isTextBase() || item->isChordLine() || item->isParenthesis() || item->isFretDiagram();
}

bool HorizontalSpacing::ignoreItems(const EngravingItem* item1, const EngravingItem* item2)
{
    if (item1->isRest() && toRest(item1)->isFullMeasureRest()) {
        // Full-measure rest must ignore cross-stave notes
        return item1->staffIdx() != item2->staffIdx();
    }

    return false;
}

KerningType HorizontalSpacing::doComputeKerningType(const EngravingItem* item1, const EngravingItem* item2)
{
    ElementType type1 = item1->type();
    switch (type1) {
    case ElementType::BAR_LINE:
        return item2->isLyrics() || item2->isHarmony() || item2->isFretDiagram() ? KerningType::ALLOW_COLLISION : KerningType::NON_KERNING;
    case ElementType::CHORDLINE:
        return item2->isBarLine() ? KerningType::ALLOW_COLLISION : KerningType::KERNING;
    case ElementType::HARMONY:
    case ElementType::FRET_DIAGRAM:
        return item2->isHarmony() || item2->isFretDiagram() ? KerningType::NON_KERNING : KerningType::KERNING;
    case ElementType::LYRICS
        : return computeLyricsKerningType(toLyrics(item1), item2);
    case ElementType::NOTE:
        return computeNoteKerningType(toNote(item1), item2);
    case ElementType::CLEF:
        return item2->isNote() ? KerningType::KERN_UNTIL_RIGHT_EDGE : KerningType::KERNING;
    case ElementType::STEM_SLASH:
        return computeStemSlashKerningType(toStemSlash(item1), item2);
    case ElementType::PARENTHESIS:
        return item2->isBarLine() ? KerningType::NON_KERNING : KerningType::KERNING;
    case ElementType::GUITAR_BEND_SEGMENT:
        return item2->isNote() || item2->isRest() ? KerningType::NON_KERNING : KerningType::KERNING;
    default:
        return KerningType::KERNING;
    }
}

//! Whether the item is above the note. A beam has no system yet when its notes are spaced, so its page position does
//! not tell: its shape does, from the top of its staff.
static bool isAboveNote(const EngravingItem* item, const Note* note)
{
    if (!item->isBeam() || item->score()->officialCompat()) {
        return item->canvasPos().y() < note->canvasPos().y();
    }

    const Chord* chord = note->chord();
    if (item->staffIdx() != chord->vStaffIdx()) {
        return item->staffIdx() < chord->vStaffIdx();
    }
    return item->shape().bbox().center().y() < chord->pos().y() + note->pos().y();
}

KerningType HorizontalSpacing::computeNoteKerningType(const Note* note, const EngravingItem* item2)
{
    if (item2->isClef()) {
        return KerningType::KERN_UNTIL_RIGHT_EDGE;
    }

    EngravingItem* nextParent = item2->parentItem(true);
    if (nextParent && nextParent->isNote() && toNote(nextParent)->isTrillCueNote()) {
        return KerningType::NON_KERNING;
    }

    Chord* c = note->chord();
    if (!c) {
        return KerningType::KERNING;
    }
    if (item2->isLyrics() && c->isMelismaEnd()) {
        Note* melismaEndNote = c->up() ? c->downNote() : c->upNote();
        return note == melismaEndNote ? KerningType::NON_KERNING : KerningType::KERNING;
    }
    if (c->allowKerningAbove() && c->allowKerningBelow()) {
        return KerningType::KERNING;
    }

    if (c->up() && note->ldata()->pos().x() > 0) {
        // Offset seconds can always be kerned into
        return KerningType::KERNING;
    }

    bool kerningAbove = isAboveNote(item2, note);
    if (kerningAbove && !c->allowKerningAbove()) {
        return KerningType::NON_KERNING;
    }
    if (!kerningAbove && !c->allowKerningBelow()) {
        return KerningType::NON_KERNING;
    }

    return KerningType::KERNING;
}

KerningType HorizontalSpacing::computeStemSlashKerningType(const StemSlash* stemSlash, const EngravingItem* item2)
{
    if (!stemSlash->chord() || !stemSlash->chord()->beam() || !item2->parentItem()) {
        return KerningType::KERNING;
    }

    EngravingItem* nextParent = item2->parentItem();
    Chord* nextChord = nullptr;
    if (nextParent->isChord()) {
        nextChord = toChord(nextParent);
    } else if (nextParent->isNote()) {
        nextChord = toChord(nextParent->parentItem());
    }
    if (!nextChord) {
        return KerningType::KERNING;
    }

    if (nextChord->beam() && nextChord->beam() == stemSlash->chord()->beam()) {
        // Stem slash is allowed to collide with items from the same grace notes group
        return KerningType::ALLOW_COLLISION;
    }

    return KerningType::KERNING;
}

KerningType HorizontalSpacing::computeLyricsKerningType(const Lyrics* lyrics1, const EngravingItem* item2)
{
    if (item2->isLyrics()) {
        const Lyrics* lyrics2 = toLyrics(item2);
        if (lyrics1->no() == lyrics2->no()) {
            return KerningType::NON_KERNING;
        }
    }

    if ((item2->isNote() || item2->isRest()) && lyrics1->style().styleB(Sid::lyricsMelismaForce)) {
        LyricsLine* melismaLine = lyrics1->separator();
        if (melismaLine && melismaLine->isEndMelisma() && item2->tick() >= melismaLine->tick2()) {
            return KerningType::NON_KERNING;
        }
    }

    return KerningType::ALLOW_COLLISION;
}

KerningType HorizontalSpacing::computeArticulationAndFermataKerning(const EngravingItem* item1, const EngravingItem* item2)
{
    if (item1->isArticulationOrFermata()) {
        if (item2->isArticulationOrFermata()) {
            bool firstAbove = item1->isArticulationFamily() ? toArticulation(item1)->up() : item1->placeAbove();
            bool secondAbove = item2->isArticulationFamily() ? toArticulation(item2)->up() : item2->placeAbove();
            if (firstAbove == secondAbove) {
                return KerningType::NON_KERNING;
            }
        }
    }

    return KerningType::KERNING;
}

void HorizontalSpacing::computeHangingLineWidth(const Segment* firstSeg, const Segment* nextSeg, double& width, bool systemHeaderGap,
                                                bool systemEnd)
{
    const MStyle& style = firstSeg->style();
    const Segment* crSeg = firstSeg->isChordRestType() ? firstSeg : nextSeg;
    const Segment* otherSeg = firstSeg->isChordRestType() ? nextSeg : firstSeg;
    const bool incoming = !firstSeg->isChordRestType();
    const Measure* crMeasure = crSeg->measure();
    const size_t ntracks = crSeg->score()->ntracks();

    std::vector<double> tieLengths;

    for (track_idx_t track = 0; track < ntracks; track++) {
        // Hanging lines only occur at start or end of a measure
        const ChordRest* cr = incoming ? crMeasure->firstChordRest(track) : crMeasure->lastChordRest(track);
        if (!cr || !cr->isChord() || cr->segment() != crSeg) {
            continue;
        }

        const double headerLineMargin = systemHeaderGap ? otherSeg->style().styleMM(Sid::headerToLineStartDistance)
                                        : otherSeg->style().styleMM(Sid::repeatBarlineDotSeparation);
        const double endSystemMargin = style.styleMM(Sid::lineEndToBarlineDistance);

        for (const Note* note : toChord(cr)->notes()) {
            const bool lineBack = note->spannerBack().size()
                                  || (note->tieBack() && !note->tieBack()->segmentsEmpty());
            const bool lineFor = note->spannerFor().size()
                                 || (note->tieFor() && !note->tieFor()->segmentsEmpty());
            if (!(lineBack || lineFor) || note->lineAttachPoints().empty()) {
                continue;
            }

            for (const LineAttachPoint& lap : note->lineAttachPoints()) {
                if (lap.start() == incoming) {
                    continue;
                }
                const Spanner* attachedLine = toSpanner(lap.line());
                if (!attachedLine->addToSkyline()) {
                    continue;
                }

                // Partial ties are adjusted wherever they are in the system, other spanners are only adjusted over system breaks
                if (!(systemEnd || systemHeaderGap) && !attachedLine->isPartialTie()) {
                    continue;
                }

                double minLength = 0.0;
                if (attachedLine->isGlissando()) {
                    bool straight = toGlissando(attachedLine)->glissandoType() == GlissandoType::STRAIGHT;
                    minLength = straight ? style.styleMM(Sid::minStraightGlissandoLength)
                                : style.styleMM(Sid::minWigglyGlissandoLength);
                } else if (attachedLine->isNoteLine()) {
                    minLength = style.styleMM(Sid::minStraightGlissandoLength);
                }

                const double notePosX = note->pos().x() + toChord(cr)->pos().x();
                const double lineNoteEndPos = (incoming ? width : 0.0) + notePosX + lap.pos().x();
                const double lineSegEndPos
                    = (incoming ? otherSeg->minRight() + headerLineMargin : width + otherSeg->minLeft() - endSystemMargin);

                const double lineStartPointX = incoming ? lineSegEndPos : lineNoteEndPos;
                const double lineEndPointX = incoming ? lineNoteEndPos : lineSegEndPos;
                const double lineLength = lineEndPointX - lineStartPointX;

                if (attachedLine->isTie()) {
                    tieLengths.push_back(lineLength);
                    continue;
                }

                if (lineLength < minLength) {
                    width += minLength - lineLength;
                }
            }
        }
    }

    if (tieLengths.empty()) {
        return;
    }

    const double maxLength = *std::max_element(tieLengths.begin(), tieLengths.end());
    const double oldWidth = width;
    for (double& tieLength : tieLengths) {
        // Adjust for new width
        tieLength += width - oldWidth;
        const double minLength = muse::RealIsEqual(tieLength, maxLength) ? style.styleMM(Sid::minHangingTieLength) : style.styleMM(
            Sid::minTieLength);

        if (tieLength < minLength) {
            width += minLength - tieLength;
        }
    }
}
