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
#include "notationnotespacing.h"

#include <algorithm>
#include <cmath>
#include <unordered_set>

#include "draw/painter.h"

#include "engraving/dom/beam.h"
#include "engraving/dom/chord.h"
#include "engraving/dom/measure.h"
#include "engraving/dom/note.h"
#include "engraving/dom/page.h"
#include "engraving/dom/rest.h"
#include "engraving/dom/score.h"
#include "engraving/dom/segment.h"
#include "engraving/dom/staff.h"
#include "engraving/dom/system.h"
#include "engraving/rendering/score/horizontalspacing.h"

#include "engravemode.h"
#include "notationinteraction.h"

using namespace mu::notation;
using namespace mu::engraving;
using namespace muse;
using namespace muse::draw;

using HorizontalSpacing = mu::engraving::rendering::score::HorizontalSpacing;

//! NOTE The accent and the vermilion of the guides of the Atelier skin
static const Color COLUMN_COLOR(76, 136, 255);
static const Color MOVED_COLOR(217, 56, 30);

// In pixels
static constexpr double HANDLE_SIZE = 9.0;
static constexpr double HANDLE_ROW_DISTANCE = 12.0;
static constexpr double LABEL_HEIGHT = 15.0;
static constexpr double LABEL_FONT_SIZE = 10.0;

NotationNoteSpacing::NotationNoteSpacing(const IGetScore* getScore, NotationInteraction* interaction,
                                         const muse::modularity::ContextPtr& iocCtx)
    : muse::Injectable(iocCtx), m_getScore(getScore), m_interaction(interaction)
{
}

Score* NotationNoteSpacing::score() const
{
    return m_getScore->score();
}

bool NotationNoteSpacing::isActive() const
{
    return score() && configuration()->isNoteSpacingToolSelected() && isEngraveModeOpened(interactive());
}

// ------------------------------------ Distances ------------------------------------

static bool hasStemsBothWays(const Beam* beam)
{
    bool hasUp = false;
    bool hasDown = false;
    for (const ChordRest* chordRest : beam->elements()) {
        if (chordRest->isChord()) {
            (chordRest->up() ? hasUp : hasDown) = true;
        }
    }
    return hasUp && hasDown;
}

//! What is added to the distance of two columns to get the one from stem to stem, if the stems count
static double stemShift(const Segment* left, const Segment* right)
{
    for (const EngravingItem* item : left->elist()) {
        const Beam* beam = item && item->isChord() ? toChord(item)->beam() : nullptr;
        if (!beam || !beam->cross()) {
            continue;
        }

        const Chord* from = toChord(item);
        const std::vector<ChordRest*>& elements = beam->elements();
        auto it = std::find(elements.begin(), elements.end(), from);
        if (it != elements.end()) {
            it = std::find_if(std::next(it), elements.end(), [](const ChordRest* cr) { return cr->isChord(); });
        }
        if (it != elements.end() && (*it)->segment() == right) {
            return HorizontalSpacing::stemCenterX(toChord(*it)) - HorizontalSpacing::stemCenterX(from);
        }
    }

    return 0.0;
}

double NotationNoteSpacing::gap(const Segment* left, const Segment* right)
{
    return right->pageX() - left->pageX() + stemShift(left, right);
}

static const Segment* columnBefore(const Segment* column)
{
    return column ? column->neighbourColumn(false) : nullptr;
}

static const Segment* columnAfter(const Segment* column)
{
    return column ? column->neighbourColumn(true) : nullptr;
}

static bool isEquallyLong(const Segment* a, const Segment* b, const Segment* c, const Segment* d)
{
    return a && b && c && d && b->tick() - a->tick() == d->tick() - c->tick();
}

void NotationNoteSpacing::spaceEvenly(const std::vector<Segment*>& columns)
{
    if (columns.size() < 3) {
        return;
    }

    const double ratio = columns.front()->style().styleD(Sid::measureSpacing);
    const double spatium = columns.front()->spatium();

    std::vector<double> weights;
    double totalWeight = 0.0;
    double totalGap = 0.0;
    for (size_t i = 1; i < columns.size(); ++i) {
        const Fraction length = columns[i]->tick() - columns[i - 1]->tick();
        weights.push_back(std::pow(ratio, std::log2((length / Fraction(1, 4)).toDouble())));
        totalWeight += weights.back();
        totalGap += gap(columns[i - 1], columns[i]);
    }

    double x = columns.front()->pageX();
    for (size_t i = 1; i + 1 < columns.size(); ++i) {
        x += totalGap * weights[i - 1] / totalWeight - stemShift(columns[i - 1], columns[i]);
        const Spatium offset = columns[i]->columnOffset() + Spatium((x - columns[i]->pageX()) / spatium);
        if (!muse::RealIsEqual(offset.val(), columns[i]->columnOffset().val())) {
            columns[i]->undoChangeProperty(Pid::COLUMN_OFFSET, offset);
        }
    }
}

// ------------------------------------ Selection ------------------------------------

static std::vector<EngravingItem*> itemsOf(const Segment* column)
{
    std::vector<EngravingItem*> items;
    for (EngravingItem* item : column->elist()) {
        if (!item || !item->visible() || !item->staff()->show()) {
            continue;
        }
        if (item->isChord()) {
            for (Note* note : toChord(item)->notes()) {
                items.push_back(note);
            }
        } else if (item->isRest() && !toRest(item)->isGap()) {
            items.push_back(item);
        }
    }
    return items;
}

std::vector<Segment*> NotationNoteSpacing::selectedColumns() const
{
    if (!score()) {
        return {};
    }

    std::set<Segment*> found;
    for (EngravingItem* item : score()->selection().elements()) {
        ChordRest* chordRest = nullptr;
        if (item && item->isNote()) {
            chordRest = toNote(item)->chord();
        } else if (item && item->isChordRest()) {
            chordRest = toChordRest(item);
        }
        if (chordRest && !chordRest->isGrace() && chordRest->segment() && chordRest->segment()->isColumn()) {
            found.insert(chordRest->segment());
        }
    }

    std::vector<Segment*> columns(found.begin(), found.end());
    std::sort(columns.begin(), columns.end(), [](const Segment* a, const Segment* b) { return a->tick() < b->tick(); });
    return columns;
}

void NotationNoteSpacing::selectColumns(const std::vector<Segment*>& columns)
{
    std::vector<EngravingItem*> items;
    for (const Segment* column : columns) {
        const std::vector<EngravingItem*> ofColumn = itemsOf(column);
        items.insert(items.end(), ofColumn.begin(), ofColumn.end());
    }

    if (items.empty()) {
        m_interaction->clearSelection();
    } else {
        m_interaction->select(items, SelectType::REPLACE, items.front()->staffIdx());
    }
}

bool NotationNoteSpacing::selectColumnAt(const PointF& pos, double tolerance, ColumnSelectType type)
{
    m_pressedColumn = columnAt(pos, tolerance);
    if (!m_pressedColumn) {
        return false;
    }

    const std::vector<Segment*> selected = selectedColumns();
    const bool isSelected = std::find(selected.begin(), selected.end(), m_pressedColumn) != selected.end();

    std::vector<Segment*> columns = { m_pressedColumn };
    if (type == ColumnSelectType::Add) {
        columns = selected;
        if (isSelected) {
            columns.erase(std::remove(columns.begin(), columns.end(), m_pressedColumn), columns.end());
        } else {
            columns.push_back(m_pressedColumn);
        }
    } else if (type == ColumnSelectType::Range && !selected.empty()) {
        Segment* first = m_pressedColumn->tick() < selected.front()->tick() ? m_pressedColumn : selected.front();
        const Segment* last = m_pressedColumn->tick() < selected.front()->tick() ? selected.back() : m_pressedColumn;
        columns.clear();
        for (Segment* s = first; s && s->tick() <= last->tick(); s = s->next1(SegmentType::ChordRest)) {
            if (s->isColumn()) {
                columns.push_back(s);
            }
        }
    }

    selectColumns(columns);
    return true;
}

void NotationNoteSpacing::selectNextColumn(MoveDirection direction)
{
    const std::vector<Segment*> selected = selectedColumns();
    if (selected.empty()) {
        return;
    }

    const bool isRight = direction == MoveDirection::Right;
    Segment* column = isRight ? selected.back() : selected.front();
    do {
        column = isRight ? column->next1(SegmentType::ChordRest) : column->prev1(SegmentType::ChordRest);
    } while (column && !column->isColumn());

    if (column) {
        selectColumns({ column });
        m_interaction->showItem(itemsOf(column).front());
    }
}

// ------------------------------------ Changes ------------------------------------

void NotationNoteSpacing::change(const TranslatableString& actionName, const std::function<bool()>& makeChanges)
{
    m_interaction->startEdit(actionName);
    if (makeChanges()) {
        m_interaction->apply();
    } else {
        m_interaction->rollback();
    }
}

bool NotationNoteSpacing::isDragStarted() const
{
    return m_drag.has_value();
}

void NotationNoteSpacing::drag(double distance, const DragOptions& options)
{
    if (!m_pressedColumn) {
        return;
    }

    if (!m_drag) {
        m_interaction->startEdit(TranslatableString("undoableAction", "Change note spacing"));
        m_drag = ColumnDrag(m_pressedColumn);
    }

    Segment* column = m_drag->segment();
    const Segment* before = columnBefore(column);
    const Segment* after = columnAfter(column);
    const Segment* twoBefore = columnBefore(before);
    const Segment* twoAfter = columnAfter(after);

    // Where the column would be spaced as its surroundings are, or where it stands by itself
    struct Place {
        double x = 0.0;
        std::vector<std::pair<const Segment*, const Segment*> > evenGaps;
    };
    std::vector<Place> places;
    if (isEquallyLong(twoBefore, before, before, column)) {
        places.push_back({ before->pageX() + gap(twoBefore, before) - stemShift(before, column),
                           { { twoBefore, before }, { before, column } } });
    }
    if (!options.columnOnly) {
        if (isEquallyLong(before, column, column, after)) {
            // The column after it moves along
            places.push_back({ before->pageX() + gap(column, after) - stemShift(before, column),
                               { { before, column }, { column, after } } });
        }
    } else {
        if (isEquallyLong(before, column, column, after)) {
            places.push_back({ 0.5 * (before->pageX() + after->pageX() + stemShift(column, after) - stemShift(before, column)),
                               { { before, column }, { column, after } } });
        }
        if (isEquallyLong(column, after, after, twoAfter)) {
            places.push_back({ after->pageX() - gap(after, twoAfter) + stemShift(column, after),
                               { { column, after }, { after, twoAfter } } });
        }
        places.push_back({ column->pageX() - column->columnOffset().toMM(column->spatium()), {} });
    }

    m_evenGaps.clear();
    double nearest = options.snapDistance;
    double snapped = distance;
    for (const Place& place : places) {
        const double distanceToPlace = m_drag->distanceTo(place.x);
        const double away = std::abs(distanceToPlace - distance);
        if (away < nearest) {
            nearest = away;
            snapped = distanceToPlace;
            m_evenGaps = place.evenGaps;
        }
    }

    m_drag->moveTo(snapped, options.columnOnly ? ColumnMove::ThisColumn : ColumnMove::ThisAndFollowing);
    score()->update();
    m_interaction->notifyAboutDragChanged();
}

void NotationNoteSpacing::endDrag()
{
    if (!m_drag) {
        return;
    }

    m_drag.reset();
    m_evenGaps.clear();
    m_interaction->apply();
    m_interaction->notifyAboutDragChanged();
}

void NotationNoteSpacing::nudge(MoveDirection direction, double stepSp, bool columnOnly)
{
    if (direction != MoveDirection::Left && direction != MoveDirection::Right) {
        return;
    }

    const Spatium delta(direction == MoveDirection::Left ? -stepSp : stepSp);
    std::vector<Segment*> columns = selectedColumns();
    if (direction == MoveDirection::Right) {
        // The last one first, so that columns next to each other do not stop at each other
        std::reverse(columns.begin(), columns.end());
    }

    change(TranslatableString("undoableAction", "Change note spacing"), [this, &columns, delta, columnOnly]() {
        bool changed = false;
        if (columnOnly) {
            for (Segment* column : columns) {
                changed |= column->nudge(delta, ColumnMove::ThisColumn);
            }
            return changed;
        }

        // In a justified system, the other notes make room, so the distance is right only after some corrections
        static constexpr int PASSES = 3;
        std::vector<ColumnDrag> moves(columns.begin(), columns.end());
        for (int pass = 0; pass < PASSES; ++pass) {
            for (ColumnDrag& move : moves) {
                changed |= move.moveTo(delta.toMM(move.segment()->spatium()), ColumnMove::ThisAndFollowing);
            }
            score()->update();
        }
        return changed;
    });
}

std::vector<std::vector<Segment*> > NotationNoteSpacing::columnsToSpread() const
{
    std::vector<std::vector<Segment*> > spread;
    const std::vector<Segment*> selected = selectedColumns();

    for (size_t i = 0; i < selected.size();) {
        const Measure* measure = selected[i]->measure();
        size_t end = i;
        while (end < selected.size() && selected[end]->measure() == measure) {
            ++end;
        }

        Segment* first = selected[i];
        Segment* last = selected[end - 1];
        if (columnAfter(first) == last || first == last) {
            // Nothing between them to be moved: between their neighbours
            first = first->neighbourColumn(false) ? first->neighbourColumn(false) : first;
            last = last->neighbourColumn(true) ? last->neighbourColumn(true) : last;
        }

        std::vector<Segment*> columns;
        for (Segment* s = first; s; s = s->neighbourColumn(true)) {
            columns.push_back(s);
            if (s == last) {
                break;
            }
        }
        if (columns.size() > 2) {
            spread.push_back(std::move(columns));
        }
        i = end;
    }

    return spread;
}

bool NotationNoteSpacing::canSpaceEvenly() const
{
    return !columnsToSpread().empty();
}

void NotationNoteSpacing::spaceEvenly()
{
    const std::vector<std::vector<Segment*> > spread = columnsToSpread();
    if (spread.empty()) {
        return;
    }

    change(TranslatableString("undoableAction", "Space notes evenly"), [&spread]() {
        for (const std::vector<Segment*>& columns : spread) {
            spaceEvenly(columns);
        }
        return true;
    });
}

static bool isMoved(const Segment* column)
{
    return !column->columnOffset().isZero() || !column->extraLeadingSpace().isZero();
}

static bool canReset(const Segment* column)
{
    return isMoved(column) || column->ignoresCollisions();
}

bool NotationNoteSpacing::canResetSpacing() const
{
    const std::vector<Segment*> columns = selectedColumns();
    return std::any_of(columns.begin(), columns.end(), canReset);
}

void NotationNoteSpacing::resetSpacing()
{
    change(TranslatableString("undoableAction", "Reset note spacing"), [this]() {
        bool changed = false;
        for (Segment* column : selectedColumns()) {
            changed |= canReset(column);
            column->undoResetSpacing();
        }
        return changed;
    });
}

// ------------------------------------ Handles ------------------------------------

double NotationNoteSpacing::columnX(const Segment* column) const
{
    // On the stem where the distances are counted from stem to stem, else in the middle of the notehead
    for (const EngravingItem* item : column->elist()) {
        const Beam* beam = item && item->isChord() && item->visible() ? toChord(item)->beam() : nullptr;
        if (beam && beam->cross() && hasStemsBothWays(beam)) {
            return column->canvasPos().x() + HorizontalSpacing::stemCenterX(toChord(item));
        }
    }

    return column->canvasPos().x() + 0.5 * score()->noteHeadWidth();
}

NotationNoteSpacing::Handles NotationNoteSpacing::handlesOf(const System* system) const
{
    const double spatium = system->spatium();
    const PointF origin = system->canvasPos();

    Handles handles;
    bool isFirst = true;
    for (size_t i = 0; i < system->staves().size(); ++i) {
        const SysStaff* staff = system->staff(i);
        if (!staff->show() || !score()->staff(i)->show()) {
            continue;
        }
        if (isFirst) {
            // Above everything the notes have there, but not far away from them
            double top = 0.0;
            for (const ShapeElement& element : staff->skyline().north().elements()) {
                top = std::min(top, element.top());
            }
            handles.y = origin.y() + staff->y() + std::max(top, -7.0 * spatium);
            isFirst = false;
        }
        handles.bottom = origin.y() + staff->y() + staff->bbox().height() + spatium;
    }

    return handles;
}

static bool isInView(const System* system, const RectF& viewRect)
{
    const RectF rect = system->canvasBoundingRect();
    const double margin = 10.0 * system->spatium();
    return !viewRect.isValid() || rect.adjusted(-margin, -margin, margin, margin).intersects(viewRect);
}

template<typename Func>
static void forEachColumn(const System* system, Func func)
{
    for (MeasureBase* measureBase : system->measures()) {
        if (!measureBase->isMeasure()) {
            continue;
        }
        for (Segment& segment : toMeasure(measureBase)->segments()) {
            if (segment.isChordRestType() && segment.isColumn()) {
                func(&segment);
            }
        }
    }
}

Segment* NotationNoteSpacing::columnAt(const PointF& pos, double tolerance) const
{
    if (!score()) {
        return nullptr;
    }

    for (const System* system : score()->systems()) {
        if (!system->page() || !isInView(system, RectF(pos.x(), pos.y(), 1.0, 1.0))) {
            continue;
        }

        const Handles handles = handlesOf(system);
        if (pos.y() < handles.y - 5.0 * tolerance || pos.y() > handles.bottom) {
            continue;
        }

        // The handles take the whole space up to the next one, the notes and the line below them only what they cover
        const bool isInHandleRow = pos.y() < handles.y;
        double nearest = isInHandleRow ? 2.5 * tolerance : std::max(tolerance, 0.6 * score()->noteHeadWidth());
        Segment* found = nullptr;
        forEachColumn(system, [&](Segment* column) {
            const double away = std::abs(columnX(column) - pos.x());
            if (away <= nearest) {
                nearest = away;
                found = column;
            }
        });
        if (found) {
            return found;
        }
    }

    return nullptr;
}

void NotationNoteSpacing::paint(Painter* painter, double scaling, const RectF& viewRect) const
{
    if (!isActive() || scaling <= 0.0) {
        return;
    }

    const double pixel = 1.0 / scaling;
    const std::vector<Segment*> selected = selectedColumns();
    const std::unordered_set<const Segment*> selection(selected.begin(), selected.end());

    // The labels: next to a column on its own, else between the columns which are selected
    std::vector<std::pair<const Segment*, const Segment*> > labels = m_evenGaps;
    auto isEvenGap = [this](const Segment* left, const Segment* right) {
        return std::find(m_evenGaps.begin(), m_evenGaps.end(), std::make_pair(left, right)) != m_evenGaps.end();
    };
    auto addLabel = [&labels, &isEvenGap](const Segment* left, const Segment* right) {
        if (left && right && !isEvenGap(left, right)) {
            labels.emplace_back(left, right);
        }
    };
    if (selected.size() == 1) {
        addLabel(columnBefore(selected.front()), selected.front());
        addLabel(selected.front(), columnAfter(selected.front()));
    } else {
        for (size_t i = 1; i < selected.size(); ++i) {
            if (columnAfter(selected[i - 1]) == selected[i]) {
                addLabel(selected[i - 1], selected[i]);
            }
        }
    }

    std::sort(labels.begin(), labels.end(), [](const auto& a, const auto& b) { return a.first->tick() < b.first->tick(); });

    Font font(String::fromStdString(uiConfiguration()->fontFamily()), Font::Type::Text);
    font.setPixelSize(int(LABEL_FONT_SIZE));

    painter->save();
    painter->setAntialiasing(true);

    for (const System* system : score()->systems()) {
        if (!system->page() || !isInView(system, viewRect)) {
            continue;
        }

        const Handles handles = handlesOf(system);
        const double rowY = handles.y - HANDLE_ROW_DISTANCE * pixel;

        std::vector<const Segment*> columns;
        forEachColumn(system, [&columns](const Segment* column) { columns.push_back(column); });

        for (size_t i = 0; i < columns.size(); ++i) {
            const Segment* column = columns[i];
            const double x = columnX(column);
            const bool isSelected = selection.find(column) != selection.end();
            Color color = isMoved(column) ? MOVED_COLOR : COLUMN_COLOR;

            Color lineColor = color;
            lineColor.setAlpha(isSelected ? 255 : 90);
            painter->setPen(isSelected ? Pen(lineColor, 1.5 * pixel) : Pen(lineColor, pixel, PenStyle::DashLine));
            painter->drawLine(LineF(x, rowY, x, handles.bottom));

            // Handles do not touch each other, however close the notes are
            double width = HANDLE_SIZE * pixel;
            if (i > 0) {
                width = std::min(width, x - columnX(columns[i - 1]) - 2.0 * pixel);
            }
            if (i + 1 < columns.size()) {
                width = std::min(width, columnX(columns[i + 1]) - x - 2.0 * pixel);
            }
            width = std::max(width, 3.0 * pixel);
            const double height = HANDLE_SIZE * pixel;
            painter->setPen(Pen(color, 1.5 * pixel));
            painter->setBrush(Brush(isSelected || isMoved(column) ? color : Color::WHITE));
            painter->drawRoundedRect(RectF(x - 0.5 * width, rowY - 0.5 * height, width, height), 2.5 * pixel, 2.5 * pixel);
            if (isSelected) {
                Color halo = color;
                halo.setAlpha(70);
                painter->setPen(Pen(halo, 3.0 * pixel));
                painter->setBrush(BrushStyle::NoBrush);
                painter->drawRoundedRect(RectF(x - 0.5 * width - 2.5 * pixel, rowY - 0.5 * height - 2.5 * pixel,
                                               width + 5.0 * pixel, height + 5.0 * pixel), 4.5 * pixel, 4.5 * pixel);
            }
        }

        std::vector<double> labelRowEnds; // labels which would cover each other go into rows above each other
        for (const auto& [left, right] : labels) {
            if (left->system() != system) {
                continue;
            }

            const bool isEven = isEvenGap(left, right);
            const Color color = isEven ? MOVED_COLOR : COLUMN_COLOR;
            const String text = (isEven ? u"= " : u"") + String::number(gap(left, right) / system->spatium(), 2);

            const double width = 8.0 + 6.0 * text.size();
            const double x = 0.5 * (columnX(left) + columnX(right));
            size_t row = 0;
            while (row < labelRowEnds.size() && x - 0.5 * width * pixel < labelRowEnds[row]) {
                ++row;
            }
            labelRowEnds.resize(std::max(labelRowEnds.size(), row + 1));
            labelRowEnds[row] = x + (0.5 * width + 2.0) * pixel;

            // In pixels from here on, so that the text has the same size at every zoom
            painter->save();
            painter->translate(x, rowY - (0.5 * (HANDLE_SIZE + LABEL_HEIGHT) + 5.0 + row * (LABEL_HEIGHT + 2.0)) * pixel);
            painter->scale(pixel, pixel);
            const RectF rect(-0.5 * width, -0.5 * LABEL_HEIGHT, width, LABEL_HEIGHT);
            painter->setNoPen();
            painter->setBrush(Brush(color));
            painter->drawRoundedRect(rect, 0.5 * LABEL_HEIGHT, 0.5 * LABEL_HEIGHT);
            painter->setFont(font);
            painter->setPen(Color::WHITE);
            painter->drawText(rect, AlignCenter, text);
            painter->restore();
        }
    }

    painter->restore();
}
