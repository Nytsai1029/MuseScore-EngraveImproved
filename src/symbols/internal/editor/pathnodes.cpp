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
#include "pathnodes.h"

#include <cmath>
#include <limits>

using namespace mu::symbols;
using namespace muse;
using namespace muse::draw;

static double lengthOf(const PointF& vector)
{
    return std::hypot(vector.x(), vector.y());
}

static PointF between(const PointF& a, const PointF& b, double t)
{
    return a + (b - a) * t;
}

bool PathNode::isSmooth() const
{
    if (!in || !out) {
        return false;
    }
    const PointF a = pos - *in;
    const PointF b = *out - pos;
    const double lengths = lengthOf(a) * lengthOf(b);
    return lengths > 0.0 && (a.x() * b.x() + a.y() * b.y()) / lengths > 0.9995;
}

PathNodes::PathNodes(const PainterPath& path)
{
    for (size_t i = 0; i < path.elementCount(); ++i) {
        const PainterPath::Element element = path.elementAt(i);
        if (element.isMoveTo() || m_contours.empty()) {
            m_contours.push_back({ { { element, std::nullopt, std::nullopt } }, false });
            continue;
        }
        std::vector<PathNode>& nodes = m_contours.back().nodes;
        if (element.isCurveTo() && i + 2 < path.elementCount()) {
            nodes.back().out = element;
            nodes.push_back({ path.elementAt(i + 2), path.elementAt(i + 1), std::nullopt });
            i += 2;
        } else {
            nodes.push_back({ element, std::nullopt, std::nullopt });
        }
    }

    // A closed contour ends where it starts
    for (PathContour& contour : m_contours) {
        std::vector<PathNode>& nodes = contour.nodes;
        if (nodes.size() > 2 && lengthOf(nodes.back().pos - nodes.front().pos) < 1e-6) {
            nodes.front().in = nodes.back().in;
            nodes.pop_back();
            contour.isClosed = true;
        }
    }
}

size_t PathNodes::segmentCount(const PathContour& contour) const
{
    return contour.isClosed ? contour.nodes.size() : contour.nodes.size() - 1;
}

PainterPath PathNodes::toPath() const
{
    PainterPath path;
    for (const PathContour& contour : m_contours) {
        if (contour.nodes.empty()) {
            continue;
        }
        path.moveTo(contour.nodes.front().pos);
        for (size_t i = 0; i < segmentCount(contour); ++i) {
            const PathNode& from = contour.nodes.at(i);
            const PathNode& to = contour.nodes.at((i + 1) % contour.nodes.size());
            if (from.out || to.in) {
                path.cubicTo(from.out.value_or(from.pos), to.in.value_or(to.pos), to.pos);
            } else {
                path.lineTo(to.pos);
            }
        }
        if (contour.isClosed) {
            path.closeSubpath();
        }
    }
    return path;
}

void PathNodes::moveNode(const Ref& ref, const PointF& pos)
{
    PathNode& node = m_contours.at(ref.contour).nodes.at(ref.node);
    const PointF delta = pos - node.pos;
    node.pos = pos;
    if (node.in) {
        node.in = *node.in + delta;
    }
    if (node.out) {
        node.out = *node.out + delta;
    }
}

void PathNodes::moveHandle(const Ref& ref, Handle handle, const PointF& pos, bool isMirrored)
{
    PathNode& node = m_contours.at(ref.contour).nodes.at(ref.node);
    std::optional<PointF>& moved = handle == Handle::In ? node.in : node.out;
    std::optional<PointF>& other = handle == Handle::In ? node.out : node.in;

    moved = pos;
    const PointF direction = node.pos - pos;
    const double length = lengthOf(direction);
    if (isMirrored && other && length > 0.0) {
        other = node.pos + direction * (lengthOf(*other - node.pos) / length);
    }
}

void PathNodes::toggleSmooth(const Ref& ref)
{
    PathContour& contour = m_contours.at(ref.contour);
    const size_t count = contour.nodes.size();
    PathNode& node = contour.nodes.at(ref.node);
    const bool hasPrevious = contour.isClosed || ref.node > 0;
    const bool hasNext = contour.isClosed || ref.node + 1 < count;

    if (node.isSmooth() || (node.in && !hasNext) || (node.out && !hasPrevious)) {
        node.in.reset();
        node.out.reset();
        return;
    }

    // Along the line from the node before to the one after, a third of the way to each
    const PointF previous = hasPrevious ? contour.nodes.at((ref.node + count - 1) % count).pos : node.pos;
    const PointF next = hasNext ? contour.nodes.at((ref.node + 1) % count).pos : node.pos;
    const PointF along = next - previous;
    const double length = lengthOf(along);
    if (length <= 0.0) {
        return;
    }
    if (hasPrevious) {
        node.in = node.pos - along * (lengthOf(node.pos - previous) / length / 3.0);
    }
    if (hasNext) {
        node.out = node.pos + along * (lengthOf(next - node.pos) / length / 3.0);
    }
}

void PathNodes::removeNode(const Ref& ref)
{
    PathContour& contour = m_contours.at(ref.contour);
    contour.nodes.erase(contour.nodes.begin() + ref.node);
    if (contour.nodes.size() < 2) {
        m_contours.erase(m_contours.begin() + ref.contour);
        return;
    }
    if (contour.nodes.size() == 2 && !contour.nodes.at(0).in && !contour.nodes.at(0).out
               && !contour.nodes.at(1).in && !contour.nodes.at(1).out) {
        contour.isClosed = false; // nothing but a line there and back
    }
    if (!contour.isClosed) {
        contour.nodes.front().in.reset();
        contour.nodes.back().out.reset();
    }
}

std::optional<PathNodes::Place> PathNodes::nearest(const PointF& pos) const
{
    static constexpr int STEPS = 48;

    auto pointAt = [this](const Ref& ref, double t) {
        const PathContour& contour = m_contours.at(ref.contour);
        const PathNode& from = contour.nodes.at(ref.node);
        const PathNode& to = contour.nodes.at((ref.node + 1) % contour.nodes.size());
        if (!from.out && !to.in) {
            return between(from.pos, to.pos, t);
        }
        const PointF p1 = from.out.value_or(from.pos);
        const PointF p2 = to.in.value_or(to.pos);
        const PointF a = between(from.pos, p1, t);
        const PointF b = between(p1, p2, t);
        const PointF c = between(p2, to.pos, t);
        return between(between(a, b, t), between(b, c, t), t);
    };

    std::optional<Place> best;
    for (size_t c = 0; c < m_contours.size(); ++c) {
        const PathContour& contour = m_contours.at(c);
        for (size_t i = 0; i < segmentCount(contour); ++i) {
            for (int step = 0; step <= STEPS; ++step) {
                const double t = static_cast<double>(step) / STEPS;
                const double distance = lengthOf(pointAt({ c, i }, t) - pos);
                if (!best || distance < best->distance) {
                    best = Place { { c, i }, t, distance };
                }
            }
        }
    }

    // Closer, between the steps
    for (double step = 0.5 / STEPS; best && step > 1e-6; step *= 0.5) {
        for (double t : { best->t - step, best->t + step }) {
            const double distance = t >= 0.0 && t <= 1.0 ? lengthOf(pointAt(best->ref, t) - pos) : best->distance;
            if (distance < best->distance) {
                best->t = t;
                best->distance = distance;
            }
        }
    }
    return best;
}

PathNodes::Ref PathNodes::insertNode(const Place& place)
{
    PathContour& contour = m_contours.at(place.ref.contour);
    PathNode& from = contour.nodes.at(place.ref.node);
    PathNode& to = contour.nodes.at((place.ref.node + 1) % contour.nodes.size());

    PathNode node;
    if (!from.out && !to.in) {
        node.pos = between(from.pos, to.pos, place.t);
    } else {
        // De Casteljau: both halves together are the curve that was there
        const PointF p1 = from.out.value_or(from.pos);
        const PointF p2 = to.in.value_or(to.pos);
        const PointF a = between(from.pos, p1, place.t);
        const PointF b = between(p1, p2, place.t);
        const PointF c = between(p2, to.pos, place.t);
        node.in = between(a, b, place.t);
        node.out = between(b, c, place.t);
        node.pos = between(*node.in, *node.out, place.t);
        from.out = a;
        to.in = c;
    }
    contour.nodes.insert(contour.nodes.begin() + place.ref.node + 1, node);
    return { place.ref.contour, place.ref.node + 1 };
}
