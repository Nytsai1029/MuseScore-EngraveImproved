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

#include <algorithm>
#include <cmath>
#include <limits>

#include "bsp.h"
#include "engravingitem.h"
#include "mscore.h"

using namespace mu;

namespace mu::engraving {
static constexpr int MAX_BSP_DEPTH = 14;
static constexpr double MIN_BSP_CELL_SIZE = 4.0 * SPATIUM20;

//---------------------------------------------------------
//   BspTree
//---------------------------------------------------------

BspTree::BspTree()
    : m_leafCnt(0)
{
    m_depth = 0;
}

//---------------------------------------------------------
//   intmaxlog
//---------------------------------------------------------

static inline int intmaxlog(int n)
{
    return n > 0 ? std::max(int(::ceil(::log(double(n)) / ::log(double(2)))), 5) : 0;
}

//---------------------------------------------------------
//   initialize
//---------------------------------------------------------

void BspTree::initialize(const RectF& rec, int n)
{
    m_depth           = static_cast<unsigned int>(std::min(intmaxlog(n), MAX_BSP_DEPTH));
    m_rect            = rec;
    m_oversizedWidth  = rec.width() * 0.25;
    m_oversizedHeight = rec.height() * 0.25;
    m_leafCnt         = 0;

    m_oversizedItems.clear();
    m_nodes.resize((1u << (m_depth + 1)) - 1);
    m_leaves.clear();
    m_leaves.reserve(1u << m_depth);
    initialize(rec, static_cast<int>(m_depth), 0);
}

//---------------------------------------------------------
//   clear
//---------------------------------------------------------

void BspTree::clear()
{
    m_leafCnt = 0;
    m_nodes.clear();
    m_leaves.clear();
    m_oversizedItems.clear();
    m_oversizedWidth = 0.0;
    m_oversizedHeight = 0.0;
}

//---------------------------------------------------------
//   insert
//---------------------------------------------------------

void BspTree::insert(EngravingItem* element)
{
    if (m_nodes.empty()) {
        return;
    }

    const RectF bbox = element->pageBoundingRect();
    const BspLeafEntry entry { element, bbox };
    if (isOversized(bbox)) {
        m_oversizedItems.push_back(entry);
        return;
    }
    insertEntry(entry, 0);
}

//---------------------------------------------------------
//   remove
//---------------------------------------------------------

void BspTree::remove(EngravingItem* element)
{
    if (m_nodes.empty()) {
        return;
    }

    const RectF bbox = element->pageBoundingRect();
    if (isOversized(bbox)) {
        m_oversizedItems.erase(
            std::remove_if(m_oversizedItems.begin(), m_oversizedItems.end(),
                           [element](const BspLeafEntry& e) { return e.item == element; }),
            m_oversizedItems.end());
        return;
    }
    removeEntry(element, bbox, 0);
}

//---------------------------------------------------------
//   items
//---------------------------------------------------------

std::vector<EngravingItem*> BspTree::items(const RectF& rec)
{
    std::vector<EngravingItem*> result;
    if (m_nodes.empty()) {
        return result;
    }

    if (m_lastQuerySize > 0) {
        result.reserve(m_lastQuerySize);
    }

    for (const BspLeafEntry& entry : m_oversizedItems) {
        if (!entry.item->itemDiscovered && entry.pageBbox.intersects(rec)) {
            entry.item->itemDiscovered = true;
            result.push_back(entry.item);
        }
    }

    findItems(result, rec, 0);

    for (EngravingItem* e : result) {
        e->itemDiscovered = false;
    }

    m_lastQuerySize = result.size();
    return result;
}

//---------------------------------------------------------
//   items
//---------------------------------------------------------

std::vector<EngravingItem*> BspTree::items(const PointF& pos)
{
    std::vector<EngravingItem*> result;
    if (m_nodes.empty()) {
        return result;
    }

    for (const BspLeafEntry& entry : m_oversizedItems) {
        if (!entry.item->itemDiscovered && entry.item->contains(pos)) {
            entry.item->itemDiscovered = true;
            result.push_back(entry.item);
        }
    }

    findItems(result, pos, 0);

    for (EngravingItem* e : result) {
        e->itemDiscovered = false;
    }

    return result;
}

//---------------------------------------------------------
//   nearestNeighbor (public)
//---------------------------------------------------------

EngravingItem* BspTree::nearestNeighbor(const PointF& pos)
{
    if (m_nodes.empty()) {
        return nullptr;
    }

    EngravingItem* nn = nullptr;
    double bestDistance = std::numeric_limits<double>::max();
    double bestDistSq = std::numeric_limits<double>::max();

    for (const BspLeafEntry& entry : m_oversizedItems) {
        const PointF itemPos = entry.pageBbox.center();
        const double dx = pos.x() - itemPos.x();
        const double dy = pos.y() - itemPos.y();
        const double distSq = dx * dx + dy * dy;
        if (distSq < bestDistSq) {
            bestDistSq = distSq;
            bestDistance = std::sqrt(distSq);
            nn = entry.item;
        }
    }

    nearestNeighbor(pos, &nn, bestDistance, bestDistSq);
    return nn;
}

//---------------------------------------------------------
//   nearestNeighbor (private)
//---------------------------------------------------------

void BspTree::nearestNeighbor(const PointF& pos, EngravingItem** bestItem, double& bestDistance, double& bestDistSq,
                              int nodeIndex) const
{
    const Node& node = m_nodes[nodeIndex];

    // Base case: go through the items in the leaf node (if any), and update bestItem/bestDistance accordingly
    if (node.type == Node::Type::LEAF) {
        for (const BspLeafEntry& entry : m_leaves[node.leafIndex]) {
            const PointF itemPos = entry.pageBbox.center();
            const double dx = pos.x() - itemPos.x();
            const double dy = pos.y() - itemPos.y();
            const double distSq = dx * dx + dy * dy;
            if (distSq < bestDistSq) {
                bestDistSq = distSq;
                bestDistance = std::sqrt(distSq);
                *bestItem = entry.item;
            }
        }
        return;
    }

    // Find which child contains pos and which is the "sibling"
    int containerIdx = firstChildIndex(nodeIndex);
    int siblingIdx = containerIdx + 1;
    if (node.type == Node::Type::VERTICAL) {
        if (pos.x() >= node.offset) {
            ++containerIdx;
            --siblingIdx;
        }
    } else if (pos.y() >= node.offset) {
        ++containerIdx;
        --siblingIdx;
    }

    // Recursion on container node
    nearestNeighbor(pos, bestItem, bestDistance, bestDistSq, containerIdx);

    // If the distance to the "offset" is shorter than the best distance we've found so far, then it's possible that the nearest
    // neighbour is in the sibling node (so we should search there too).
    double distanceToOffset;
    if (node.type == Node::Type::HORIZONTAL) {
        distanceToOffset = std::abs(pos.y() - node.offset);
    } else {
        distanceToOffset = std::abs(pos.x() - node.offset);
    }

    if (distanceToOffset < bestDistance) {
        // Recursion on sibling node
        nearestNeighbor(pos, bestItem, bestDistance, bestDistSq, siblingIdx);
    }
}

#ifndef NDEBUG
//---------------------------------------------------------
//   debug
//---------------------------------------------------------

String BspTree::debug(int index) const
{
    const Node* node = &m_nodes.at(index);

    String tmp;
    if (node->type == Node::Type::LEAF) {
        RectF rec = rectForIndex(index);
        if (!m_leaves[node->leafIndex].empty()) {
            tmp += String(u"[%1, %2, %3, %4] contains %5 items\n")
                   .arg(rec.left()).arg(rec.top())
                   .arg(rec.width()).arg(rec.height())
                   .arg(m_leaves[node->leafIndex].size());
        }
    } else {
        tmp += debug(firstChildIndex(index));
        tmp += debug(firstChildIndex(index) + 1);
    }
    return tmp;
}

#endif

//---------------------------------------------------------
//   initialize
//---------------------------------------------------------

void BspTree::initialize(const RectF& rec, int dep, int index)
{
    Node* node = &m_nodes[index];

    if (dep <= 0 || (rec.width() <= MIN_BSP_CELL_SIZE && rec.height() <= MIN_BSP_CELL_SIZE)) {
        node->type = Node::Type::LEAF;
        node->leafIndex = m_leafCnt++;
        m_leaves.emplace_back();
        return;
    }

    RectF rect1;
    RectF rect2;

    // Split along the longest axis: VERTICAL divides X (width), HORIZONTAL divides Y (height).
    if (rec.width() >= rec.height()) {
        const double halfW = rec.width() * 0.5;
        node->type = Node::Type::VERTICAL;
        node->offset = rec.left() + halfW;
        rect1.setRect(rec.left(), rec.top(), halfW, rec.height());
        rect2.setRect(node->offset, rec.top(), rec.width() - halfW, rec.height());
    } else {
        const double halfH = rec.height() * 0.5;
        node->type = Node::Type::HORIZONTAL;
        node->offset = rec.top() + halfH;
        rect1.setRect(rec.left(), rec.top(), rec.width(), halfH);
        rect2.setRect(rec.left(), node->offset, rec.width(), rec.height() - halfH);
    }

    const int childIndex = firstChildIndex(index);
    initialize(rect1, dep - 1, childIndex);
    initialize(rect2, dep - 1, childIndex + 1);
}

//---------------------------------------------------------
//   insertEntry
//---------------------------------------------------------

void BspTree::insertEntry(const BspLeafEntry& entry, int index)
{
    const Node& node = m_nodes[index];
    const int childIndex = firstChildIndex(index);

    switch (node.type) {
    case Node::Type::LEAF:
        m_leaves[node.leafIndex].push_back(entry);
        break;
    case Node::Type::VERTICAL:
        if (entry.pageBbox.left() < node.offset) {
            insertEntry(entry, childIndex);
            if (entry.pageBbox.right() >= node.offset) {
                insertEntry(entry, childIndex + 1);
            }
        } else {
            insertEntry(entry, childIndex + 1);
        }
        break;
    case Node::Type::HORIZONTAL:
        if (entry.pageBbox.top() < node.offset) {
            insertEntry(entry, childIndex);
            if (entry.pageBbox.bottom() >= node.offset) {
                insertEntry(entry, childIndex + 1);
            }
        } else {
            insertEntry(entry, childIndex + 1);
        }
        break;
    }
}

//---------------------------------------------------------
//   removeEntry
//---------------------------------------------------------

void BspTree::removeEntry(EngravingItem* element, const RectF& rec, int index)
{
    const Node& node = m_nodes[index];
    const int childIndex = firstChildIndex(index);

    switch (node.type) {
    case Node::Type::LEAF: {
        auto& leaf = m_leaves[node.leafIndex];
        leaf.erase(std::remove_if(leaf.begin(), leaf.end(),
                                  [element](const BspLeafEntry& e) { return e.item == element; }),
                   leaf.end());
        break;
    }
    case Node::Type::VERTICAL:
        if (rec.left() < node.offset) {
            removeEntry(element, rec, childIndex);
            if (rec.right() >= node.offset) {
                removeEntry(element, rec, childIndex + 1);
            }
        } else {
            removeEntry(element, rec, childIndex + 1);
        }
        break;
    case Node::Type::HORIZONTAL:
        if (rec.top() < node.offset) {
            removeEntry(element, rec, childIndex);
            if (rec.bottom() >= node.offset) {
                removeEntry(element, rec, childIndex + 1);
            }
        } else {
            removeEntry(element, rec, childIndex + 1);
        }
        break;
    }
}

//---------------------------------------------------------
//   findItems
//---------------------------------------------------------

void BspTree::findItems(std::vector<EngravingItem*>& foundItems, const PointF& pos, int index) const
{
    int cur = index;
    for (;;) {
        const Node& node = m_nodes[cur];
        if (node.type == Node::Type::LEAF) {
            for (const BspLeafEntry& entry : m_leaves[node.leafIndex]) {
                if (!entry.item->itemDiscovered && entry.item->contains(pos)) {
                    entry.item->itemDiscovered = true;
                    foundItems.push_back(entry.item);
                }
            }
            return;
        }
        const int childIndex = firstChildIndex(cur);
        if (node.type == Node::Type::VERTICAL) {
            cur = (pos.x() < node.offset) ? childIndex : (childIndex + 1);
        } else {
            cur = (pos.y() < node.offset) ? childIndex : (childIndex + 1);
        }
    }
}

void BspTree::findItems(std::vector<EngravingItem*>& foundItems, const RectF& rec, int index) const
{
    const Node& node = m_nodes[index];

    switch (node.type) {
    case Node::Type::LEAF:
        for (const BspLeafEntry& entry : m_leaves[node.leafIndex]) {
            if (!entry.item->itemDiscovered && entry.pageBbox.intersects(rec)) {
                entry.item->itemDiscovered = true;
                foundItems.push_back(entry.item);
            }
        }
        break;
    case Node::Type::VERTICAL: {
        const int childIndex = firstChildIndex(index);
        if (rec.left() < node.offset) {
            findItems(foundItems, rec, childIndex);
            if (rec.right() >= node.offset) {
                findItems(foundItems, rec, childIndex + 1);
            }
        } else {
            findItems(foundItems, rec, childIndex + 1);
        }
        break;
    }
    case Node::Type::HORIZONTAL: {
        const int childIndex = firstChildIndex(index);
        if (rec.top() < node.offset) {
            findItems(foundItems, rec, childIndex);
            if (rec.bottom() >= node.offset) {
                findItems(foundItems, rec, childIndex + 1);
            }
        } else {
            findItems(foundItems, rec, childIndex + 1);
        }
        break;
    }
    }
}

//---------------------------------------------------------
//   rectForIndex
//---------------------------------------------------------

RectF BspTree::rectForIndex(int index) const
{
    if (index <= 0) {
        return m_rect;
    }

    int parentIdx = parentIndex(index);
    RectF rec   = rectForIndex(parentIdx);
    const Node* parent = &m_nodes.at(parentIdx);

    if (parent->type == Node::Type::VERTICAL) {
        if (index & 1) {
            rec.setRight(parent->offset);
        } else {
            rec.setLeft(parent->offset);
        }
    } else {
        if (index & 1) {
            rec.setBottom(parent->offset);
        } else {
            rec.setTop(parent->offset);
        }
    }
    return rec;
}
}
