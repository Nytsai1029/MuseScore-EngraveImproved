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

#ifndef MU_ENGRAVING_CONSTANTS_H
#define MU_ENGRAVING_CONSTANTS_H

#include "bps.h"

namespace mu::engraving {
struct Constants
{
    static constexpr int MSC_VERSION = 460;
    static constexpr const char* MSC_VERSION_STR = "4.60";

// History:
//    1.3   added staff->_barLineSpan
//    1.4   (Version 0.9)
//    1.5   save xoff/yoff in mm instead of pixel
//    1.6   save harmony base/root as tpc value
//    1.7   invert semantic of page fill limit
//    1.8   slur id, slur anchor in in Note
//    1.9   image size stored in mm instead of pixel (Versions 0.9.2 -0.9.3)
//    1.10  TextLine properties changed (Version 0.9.4)
//    1.11  Instrument name in part saved as TextC (Version 0.9.5)
//    1.12  use durationType, remove tickLen
//    1.13  Clefs: userOffset is not (mis)used for vertical layout position
//    1.14  save user modified beam position as spatium value (Versions 0.9.6 - 1.3)

//    1.15  save timesig inline; Lyrics "endTick" replaced by "ticks"
//    1.16  spanners (hairpin, trill etc.) are now inline and have no ticks anymore
//    1.17  new <Score> toplevel structure to support linked parts (excerpts)
//    1.18  save lyrics as subtype to chord/rest to allow them associated with
//          grace notes
//    1.19  replace text style numbers by text style names; box margins are now
//          used
//    1.20  instrument names are saved as html again
//    1.21  no cleflist anymore
//    1.22  timesig changed
//    1.23  measure property for actual length
//    1.24  default image size is spatium dependent
//      -   symbol numbers in TextLine() replaced by symbol names
//          TextStyle: frameWidth, paddingWidth are now in Spatium units (instead of mm)

//    2.00  (Version 2.0)
//    2.01  save SlurSegment position relative to staff
//    2.02  save instrumentId, note slashes
//    2.03  save Box topGap, bottomGap in spatium units
//    2.04  added hideSystemBarLine flag to Staff
//    2.05  breath segment changed to use tick of following chord rather than preceding chord
//    2.06  Glissando moved from final chord to start note (Version 2.0.x)
//
//    2.07  irregular, breakMMrest, more style options, system divider, bass string for tab (3.0)

//    3.00  (Version 3.0 alpha)
//    3.01  -
//    3.02  Engraving improvements for 3.6

//    4.00 (Version 4.0)
//       - The style is stored in a separate file (inside mscz)
//       - The ChordList is stored in a separate file (inside mscz)

//    4.10 (Version 4.1)
//       - New "Expression" item
//       - A bunch of new options for dynamics
//       - Clefs carry a "header" tag in the file (istead of trying to guess it from context)
//       - New "Ornament" item with new properties and options
//       - New "Capo" item

//    4.20 (Version 4.2)
//       - By default, frames are not cloned to parts
//       - Corrections to key signature and transposition (#18998)
//       - New inside/outside style for ties

//    4.40 (Version 4.4)
//       - New property for cross-staff beam positioning
//       - Copyrights and page numbers now have styles of their own (separate from header/footer)
//
//    4.50 (Version 4.5)
//       - New property to set mergeMatchingRests at score level, with staff level changed to AutoOnOff from bool
//       - New mmRest options and offset property
//       - New EID implementation

//    4.60 (Version 4.6)
//       - New link system which uses EIDs

    //! The format version of this fork (MuseScore Engrave Improved). It is written as the attribute
    //! `engraveImprovedVersion` of the root element, next to `version`, which stays upstream's: official
    //! MuseScore Studio and builds of the fork older than the marker ignore the attribute.
    //! In a file that was read, 0 stands for no marker: an official file, or one of the fork older than it.
    //! Raise it whenever an earlier build of the fork would no longer read correctly what this one writes.
    static constexpr int FORK_FORMAT_VERSION = 6;
    static constexpr const char* FORK_FORMAT_VERSION_ATTRIBUTE = "engraveImprovedVersion";

// History of the fork's format:
//    1  - The marker itself. Everything the fork added to the file before it has no version.
//       - The layout fingerprint (layoutfingerprint.json inside msdz) came with it, but is a file of its own
//         with a format number of its own: see LayoutFingerprintFile

//    2  - <columnOffset> of a <Segment>: moves the notes of a segment without the ones after it
//       - <rigidLeadingSpace> of a <Segment>: the part of its <leadingSpace> that leaves all other distances alone
//       - <ignoreCollisions> of a <Segment>: what auto-place off did to its spacing before, see CompatUtils

//    3  - <SymbolDefinitions> of a <Score>: the user's symbols that are used in it, see SymbolDefinitionRW
//       - <definition> of a <Symbol>, <Note>, <TextLine> or <NoteLine>: the id of the one that is drawn in its place
//       - <headDefinition> of a <Drum>: the same for its notes
//       - <MusicShape>: a box or a contour
//       - <lineProfile> of a <TextLine> or <NoteLine>: its thickness from one end to the other

//    4  - <shapeLeft>, <shapeRight>, <shapeEnd> and <shapeLineY> of a <MusicShape>: how far the edges of a box and the line
//         behind it are moved from where they would be
//       - <Body>, <StartCap> and <EndCap> of a <Definition> of a box: the line behind it
//       - <Text> and other layers in a <Body>: what is in the middle of the line. <beginText> of a line with a <definition>
//         replaces that text

//    5  - <MiddleText> of a line with texts: one that stands between its ends, and where it begins
//       - <lineAtTextMiddle> of a line with texts: it is as high as a hyphen beside them, and not on their baseline

//    6  - Attributes of a <Definition> and of its <Body>, <StartCap>, <EndCap>, <Shape>, <Glyph>, <Text> and <Path>: colors,
//         the shape of line ends, lengths of dashes, parallel lines, waves, frames and spacing of texts, the sides of a box.
//         New types of a line ("wave") and of its ends. See SymbolDefinitionRW

    constexpr static int DIVISION = 480;
    constexpr static BeatsPerSecond DEFAULT_TEMPO = 2.0; //default tempo is equal 120 bpm
};
}

#endif // MU_ENGRAVING_CONSTANTS_H
