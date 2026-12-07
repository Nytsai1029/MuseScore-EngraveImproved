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

#ifndef MU_ENGRAVING_BSP_H
#define MU_ENGRAVING_BSP_H

#include <vector>

#include "global/allocator.h"
#include "types/string.h"
#include "../types/types.h"

namespace mu::engraving {
class EngravingItem;

//---------------------------------------------------------
//   BspTree
//    binary space partitioning
//---------------------------------------------------------

class BspTree
{
public:
    struct Node {
        enum class Type : char {
            HORIZONTAL, VERTICAL, LEAF
        };
        union {
            double offset;
            int leafIndex;
        };
        Type type;
    };

    struct BspLeafEntry {
        EngravingItem* item = nullptr;
        RectF pageBbox;
    };

private:

    void initialize(const RectF& rect, int depth, int index);
    void insertEntry(const BspLeafEntry& entry, int index = 0);
    void removeEntry(EngravingItem* element, const RectF& rect, int index = 0);
    void findItems(std::vector<EngravingItem*>& foundItems, const RectF& rect, int index) const;
    void findItems(std::vector<EngravingItem*>& foundItems, const PointF& pos, int index) const;

    bool isOversized(const RectF& rect) const
    {
        return (m_oversizedWidth > 0.0 && rect.width() > m_oversizedWidth)
               || (m_oversizedHeight > 0.0 && rect.height() > m_oversizedHeight);
    }

    void nearestNeighbor(const PointF& pos, EngravingItem** bestItem, double& bestDistance, double& bestDistSq, int nodeIndex = 0) const;

    RectF rectForIndex(int index) const;

    unsigned int m_depth = 0;
    std::vector<Node> m_nodes;
    std::vector<std::vector<BspLeafEntry> > m_leaves;
    std::vector<BspLeafEntry> m_oversizedItems;
    int m_leafCnt = 0;
    RectF m_rect;
    double m_oversizedWidth = 0.0;
    double m_oversizedHeight = 0.0;
    size_t m_lastQuerySize = 0;

public:
    BspTree();

    void initialize(const RectF& rect, int depth);
    void clear();

    void insert(EngravingItem* item);
    void remove(EngravingItem* item);

    std::vector<EngravingItem*> items(const RectF& rect);
    std::vector<EngravingItem*> items(const PointF& pos);

    EngravingItem* nearestNeighbor(const PointF& pos);

    int leafCount() const { return m_leafCnt; }
    inline int firstChildIndex(int index) const { return index * 2 + 1; }

    inline int parentIndex(int index) const
    {
        return index > 0 ? ((index & 1) ? ((index - 1) / 2) : ((index - 2) / 2)) : -1;
    }

#ifndef NDEBUG
    String debug(int index) const;
#endif
};
} // namespace mu::engraving
#endif
