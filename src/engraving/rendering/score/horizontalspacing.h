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
#pragma once

#include <unordered_map>
#include <vector>

#include "types/types.h"

namespace mu::engraving {
class Chord;
class EngravingItem;
class Fraction;
class Lyrics;
class Note;
class Rest;
class Shape;
class StemSlash;
class Segment;
class Measure;
class System;
struct KerningClearance;
struct SegmentPins;
enum class ElementType : unsigned char;
enum class KerningType : unsigned char;
}

namespace mu::engraving::rendering::score {
class HorizontalSpacing
{
public:

    static double computeSpacingForFullSystem(System* system, double stretchReduction = 1.0, double squeezeFactor = 1.0,
                                              bool overrideMinMeasureWidth = false, double spacingRatio = 0.0,
                                              bool willBeJustified = true);
    static double updateSpacingForLastAddedMeasure(System* system, bool startOfContinuousLayoutRegion = false);
    static void recordNaturalWidths(System* system);
    static void squeezeSystemToFit(System* system, double& curSysWidth, double targetSysWidth);
    static void justifySystem(System* system, double curSysWidth, double targetSystemWidth);
    static double computeAdaptiveSpacingRatio(System* system, double targetSystemWidth);
    static void keepMovedColumnsInOrder(Measure* measure);

    //! Where the middle of the stem stands in its segment. An offset the user gave to the chord does not count
    static double stemCenterX(const Chord* chord);

    static double minHorizontalDistance(const Shape& f, const Shape& s, double spatium, double squeezeFactor = 1.0);
    //! NOTE Temporary solution
    static double shapeSpatium(const Shape& s);

    static double minHorizontalDistance(const Segment* f, const Segment* ns, double squeezeFactor);
    static double minLeft(const Segment* seg, const Shape& ls);

    static double computePadding(const EngravingItem* item1, const EngravingItem* item2);
    static KerningType computeKerning(const EngravingItem* item1, const EngravingItem* item2);
    static double computeVerticalClearance(const EngravingItem* item1, const EngravingItem* item2, double spatium,
                                           const KerningClearance& clearance);

private:
    //! What makes the stems of a cross-staff beam stand evenly
    struct EvenStemCorrection {
        double widthOffset = 0.0;   // from the noteheads being evenly spaced to the stems being so
        double stretchFactor = 1.0; // brings a step of the beam which another voice splits up to the width of the others
        bool isWholeStep = false;   // from one stem right to the next
    };
    using EvenStemCorrections = std::unordered_map<const Segment*, EvenStemCorrection>;

    struct HorizontalSpacingContext {
        System* system = nullptr;
        double spatium = 0.0;
        double xCur = 0.0;
        double xLeftBarrier = 0.0;
        bool systemIsFull = false;
        Measure* startMeas = nullptr;
        double stretchReduction = 1.0;
        double squeezeFactor = 1.0;
        double spacingDensity = 1.0;
        double spacingRatio = 0.0; // Japanese engraving spacing: effective spacing ratio R for this system; 0 = use Sid::measureSpacing
        bool overrideMinMeasureWidth = false;
        // Japanese engraving spacing: duration stretches of the segments that lie in a cross-rhythm, worked out once per measure
        std::unordered_map<const Measure*, std::unordered_map<const Segment*, double> > crossRhythmStretches;
        // Sid::crossStaffBeamEvenStems: what the segments under a cross-staff beam need, worked out once per measure
        std::unordered_map<const Measure*, EvenStemCorrections> evenStemCorrections;

        // Official export: see pinSegment()
        const SegmentPins* pins = nullptr;
        double pinTension = 0.0;      // the width per unit of stretch justification is expected to end at
        double pinTensionLimit = 0.0; // the highest that leaves no pin of the system out of reach
        double pinStretch = 0.0;      // by how much justification will move the segment that is placed next
    };

    struct SegmentPosition {
        Segment* segment;
        double xPosInSystemCoords;
        bool ignoreForSpacing;
        SegmentPosition(Segment* s, double x, bool ignoreForSpacing = false)
            : segment(s), xPosInSystemCoords(x), ignoreForSpacing(ignoreForSpacing) {}
    };

    struct Spring
    {
        double springConst = 0.0;
        double width = 0.0;
        double preTension = 0.0;
        Segment* segment = nullptr;
        Spring(double sc, double w, double pt, Segment* s)
            : springConst(sc), width(w), preTension(pt),  segment(s) {}
    };

    //! Official export: what pinSegment() keeps of a segment that has been placed
    struct PinRecord {
        double base = 0.0;         // where it was placed, before its leading space
        double lead = 0.0;         // its leading space
        double x = 0.0;            // where it stands
        bool pinned = false;
        int leadOwner = -1;        // the chord-rest segment that holds that leading space in its width offset
        double naturalWidth = 0.0; // of a chord-rest segment
        double leadPart = 0.0;     // what its width offset holds of the leading space of the segment after it
    };

    struct PinState {
        std::vector<PinRecord> records; // one for each segment of the list being spaced
        int last = -1;                  // the last one the next is at a distance from
    };

    struct CrossBeamSpacing
    {
        bool upDown = false;
        bool downUp = false;
        bool canBeAdjusted = true;
        bool hasOpposingBeamlets = false;
        bool preventCrossStaffKerning = false;
        bool ensureMinStemDistance = false;
    };

    static void spaceMeasureGroup(const std::vector<Measure*>& measureGroup, HorizontalSpacingContext& ctx);
    static double getFirstSegmentXPos(Segment* segment, HorizontalSpacingContext& ctx);
    static std::vector<SegmentPosition> spaceSegments(const std::vector<Segment*>& segList, int startSegIdx, HorizontalSpacingContext& ctx);
    static bool ignoreSegmentForSpacing(const Segment* segment);
    static double pinTensionFor(System* system, HorizontalSpacingContext& ctx);
    static void pinSegment(size_t index, std::vector<SegmentPosition>& placedSegments, PinState& state,
                           HorizontalSpacingContext& ctx);
    static bool ignoreAllSegmentsForSpacing(const std::vector<SegmentPosition>& segmentPositions);
    static void spaceAgainstPreviousSegments(Segment* segment, std::vector<SegmentPosition>& prevSegPositions,
                                             HorizontalSpacingContext& ctx);
    static bool stopCheckingPreviousSegments(const SegmentPosition& prev, const SegmentPosition& curSegPos);
    static void checkLyricsAgainstLeftMargin(Segment* segment, double& x, HorizontalSpacingContext& ctx);
    static void checkLyricsAgainstRightMargin(std::vector<SegmentPosition>& segPositions, const HorizontalSpacingContext& ctx);
    static double spaceLyricsAgainstBarlines(Segment* firstSeg, Segment* secondSeg, const HorizontalSpacingContext& ctx);
    static void checkLargeTimeSigAgainstRightMargin(std::vector<SegmentPosition>& segPositions);
    static void applyMovements(std::vector<SegmentPosition>& placedSegments, size_t startIndex,
                               const HorizontalSpacingContext& ctx);
    static double moveWithFollowing(std::vector<SegmentPosition>& placedSegments, size_t index, size_t startIndex,
                                    double distance, const HorizontalSpacingContext& ctx);
    static void addWidthOffsetBefore(const std::vector<SegmentPosition>& placedSegments, size_t index, size_t startIndex,
                                     double offset);
    static void moveRightAlignedSegments(std::vector<SegmentPosition>& placedSegments, const HorizontalSpacingContext& ctx);
    static void checkCollisionsWithCrossStaffStems(const Segment* thisSeg, const Segment* nextSeg, staff_idx_t staffIdx,
                                                   double& curMinDist);

    static double chordRestSegmentNaturalWidth(Segment* segment, HorizontalSpacingContext& ctx);
    static bool crossRhythmDurationStretch(const Segment* segment, HorizontalSpacingContext& ctx,
                                           double& durationStretch);
    static std::unordered_map<const Segment*, double> computeCrossRhythmStretches(const Measure* measure, double slope);
    static double durationStretch(const Segment* segment, HorizontalSpacingContext& ctx);
    static double computeSegmentDurationStretch(const Segment* curSeg, const Segment* prevSeg, double spacingRatio = 0.0);
    static double durationStretchForMMRests(const Segment* segment);
    static double durationStretchForTicks(double slope, const Fraction& ticks);
    static bool needsCueSizeSpacing(const Segment* segment);
    static bool needsHeaderSpacingExceptions(const Segment* seg, const Segment* nextSeg);

    static void applyCrossBeamSpacingCorrection(Segment* thisSeg, Segment* nextSeg, HorizontalSpacingContext& ctx, double& width);
    static const EvenStemCorrection* evenStemCorrection(const Segment* segment, HorizontalSpacingContext& ctx);
    static EvenStemCorrections computeEvenStemCorrections(const Measure* measure, HorizontalSpacingContext& ctx);
    static CrossBeamSpacing computeCrossBeamSpacing(Segment* thisSeg, Segment* nextSeg);
    static double minStemDistOnNonAdjacentCross(const Segment* thisSeg, const Segment* nextSeg);

    static void enforceMinimumMeasureWidths(const std::vector<Measure*> measureGroup);
    static double computeMinMeasureWidth(Measure* m);
    static void stretchMeasureToTargetWidth(Measure* m, double targetWidth);

    static void stretchSegmentsToWidth(std::vector<Spring>& springs, double width);

    static void setPositionsAndWidths(const std::vector<SegmentPosition>& segmentPositions);

    static bool isSpecialNotePaddingType(ElementType type);
    static void computeNotePadding(const Note* note, const EngravingItem* item2, double& padding, double scaling);
    static void computeLedgerRestPadding(const Rest* rest2, double& padding);
    static bool isSpecialLyricsPaddingType(ElementType type);
    static void computeLyricsPadding(const Lyrics* lyrics1, const EngravingItem* item2, double& padding);

    static bool isSameVoiceKerningLimited(const EngravingItem* item);
    static bool isNeverKernable(const EngravingItem* item);
    static bool isAlwaysKernable(const EngravingItem* item);
    static bool ignoreItems(const EngravingItem* item1, const EngravingItem* item2);

    static KerningType doComputeKerningType(const EngravingItem* item1, const EngravingItem* item2);
    static KerningType computeNoteKerningType(const Note* note, const EngravingItem* item2);
    static KerningType computeStemSlashKerningType(const StemSlash* stemSlash, const EngravingItem* item2);
    static KerningType computeLyricsKerningType(const Lyrics* lyrics1, const EngravingItem* item2);
    static KerningType computeArticulationAndFermataKerning(const EngravingItem* item1, const EngravingItem* item2);

    static void computeHangingLineWidth(const Segment* firstSeg, const Segment* nextSeg, double& width, bool systemHeaderGap,
                                        bool systemEnd);
};
}
