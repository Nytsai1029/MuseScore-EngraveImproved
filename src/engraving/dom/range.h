/*
 * SPDX-License-Identifier: GPL-3.0-only
 * MuseScore-Studio-CLA-applies
 *
 * MuseScore Studio
 * Music Composition & Notation
 *
 * Copyright (C) 2021 MuseScore Limited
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

#ifndef MU_ENGRAVING_RANGE_H
#define MU_ENGRAVING_RANGE_H

#include <list>
#include <vector>

#include "global/allocator.h"

#include "../types/fraction.h"
#include "../types/types.h"

#include "musicshape.h"

namespace mu::engraving {
class EngravingItem;
class Measure;
class Tuplet;
class Segment;
class Spanner;
class ScoreRange;
class ChordRest;
class Score;
class Tie;

//---------------------------------------------------------
//   TrackList
//---------------------------------------------------------

class TrackList : public std::vector<EngravingItem*>
{
    OBJECT_ALLOCATOR(engraving, TrackList)

public:
    TrackList(ScoreRange* r) { m_range = r; }
    ~TrackList();

    Fraction ticks() const { return m_duration; }
    ScoreRange* range() const { return m_range; }

    track_idx_t track() const { return m_track; }
    void setTrack(track_idx_t val) { m_track = val; }

    void read(const Segment* fs, const Segment* ls);
    bool write(Score*, const Fraction&) const;

    void appendGap(const Fraction&, Score* score);
    bool truncate(const Fraction&);
    void dump() const;

private:

    Tuplet* writeTuplet(Tuplet* parent, Tuplet* tuplet, Measure*& measure, Fraction& rest) const;
    void append(EngravingItem*);
    void appendTuplet(Tuplet* srcTuplet, Tuplet* dstTuplet);
    void combineTuplet(Tuplet* dst, Tuplet* src);

    Fraction m_duration;
    ScoreRange* m_range = nullptr;
    track_idx_t m_track = 0;
};

//---------------------------------------------------------
//   Annotation
//---------------------------------------------------------

struct Annotation {
    Fraction tick;
    EngravingItem* e = nullptr;
};

//---------------------------------------------------------
//   ScoreRange
//---------------------------------------------------------

class ScoreRange
{
public:
    ScoreRange() {}
    ~ScoreRange();
    void read(Segment* first, Segment* last, bool readSpanners = true);
    void readSpanner(const Spanner*);
    bool write(Score*, const Fraction&) const;
    Fraction ticks() const;
    Segment* first() const { return m_first; }
    Segment* last() const { return m_last; }
    void fill(const Fraction&);
    bool truncate(const Fraction&);

protected:
    std::list<Spanner*> m_spanner;
    std::list<Annotation> m_annotations;

private:

    friend class TrackList;

    std::list<TrackList*> m_tracks;
    std::vector<Tie*> m_startTies;
    Segment* m_first = nullptr;
    Segment* m_last = nullptr;
};

//---------------------------------------------------------
//   RangeSpanners
//---------------------------------------------------------

//! The lines at measures that are split or joined, in the score and its parts. Those within these measures are written
//! anew with them. Those that reach out of them stay, and are as long as before
class RangeSpanners
{
public:
    //! Before anything is changed. The lines within are added to the range
    RangeSpanners(ScoreRange& range, Score* score, const Fraction& start, const Fraction& end);

    //! After ScoreRange::write
    void undoRestore();

private:
    struct Line {
        Spanner* spanner = nullptr; // of the score or of a part
        Fraction tick;
        Fraction ticks;
        EngravingItem* startElement = nullptr;
        EngravingItem* endElement = nullptr;
        LineMiddleTexts middleTexts;
        bool isBeginningHere = false; // so what it begins at is written anew
        bool isEndingHere = false;
    };

    std::vector<Line> m_lines;
    std::vector<MusicShape::Beats> m_shapes;
};
} // namespace mu::engraving
#endif
