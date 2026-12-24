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

#include "draw/types/geometry.h"
#include "draw/types/painterpath.h"

namespace mu::symbols {
//! A point of an outline which a line or a curve goes through. The handles tell how a curve leaves it and arrives
struct PathNode {
    muse::PointF pos;
    std::optional<muse::PointF> in;
    std::optional<muse::PointF> out;

    //! Whether the curve goes on in the same direction, so that both handles turn together
    bool isSmooth() const;
};

struct PathContour {
    std::vector<PathNode> nodes;
    bool isClosed = false;
};

//! An outline taken apart into its nodes, and put together again
class PathNodes
{
public:
    struct Ref {
        size_t contour = 0;
        size_t node = 0;
        bool operator==(const Ref& other) const { return contour == other.contour && node == other.node; }
    };

    enum class Handle : unsigned char {
        In,
        Out
    };

    PathNodes() = default;
    explicit PathNodes(const muse::draw::PainterPath& path);

    muse::draw::PainterPath toPath() const;

    const std::vector<PathContour>& contours() const { return m_contours; }
    const PathNode& node(const Ref& ref) const { return m_contours.at(ref.contour).nodes.at(ref.node); }

    //! The handles go with the node
    void moveNode(const Ref& ref, const muse::PointF& pos);
    //! \p isMirrored: the other handle turns with it, with the length it has
    void moveHandle(const Ref& ref, Handle handle, const muse::PointF& pos, bool isMirrored);
    //! A corner becomes smooth, a smooth node a corner
    void toggleSmooth(const Ref& ref);
    //! Contours that have less than two nodes left are removed
    void removeNode(const Ref& ref);

    //! The place of the outline nearest to the point: the node before it, how far from there to the next one, and the distance
    struct Place {
        Ref ref;
        double t = 0.0;
        double distance = 0.0;
    };
    std::optional<Place> nearest(const muse::PointF& pos) const;
    //! The shape stays as it is
    Ref insertNode(const Place& place);

private:
    size_t segmentCount(const PathContour& contour) const;
    std::vector<PathContour> m_contours;
};
}
