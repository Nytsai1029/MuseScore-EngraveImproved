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

#pragma once

#include <utility>
#include <vector>

#include <QColor>
#include <QPointF>
#include <QRectF>

class QPainter;

namespace mu::appshell {
//! The clef of the app icon: a staff which winds into a G clef, made in one stroke with a five-nibbed pen.
//! The stroke is measured in stations, which follow each other at the same distance.
class RastrumClef
{
public:
    struct Look {
        qreal height = 0.0;       // of the clef
        QPointF position;         // center of the clef, middle line of the staff
        qreal staffLeft = 0.0;
        qreal staffFade = 0.0;    // length over which the staff appears at its left
        bool fiveStrands = true;  // otherwise three, for small sizes
        QColor inkTop;
        QColor inkBottom;
        QColor gLine;
        QColor trace;             // of the clef before it is drawn
        QColor shadow;
    };

    //! The colors for a light or dark surface; with a `singleInk` (high contrast) everything has that color.
    static Look lookFor(bool isDark, const QColor& singleInk = QColor());

    explicit RastrumClef(const Look& look);

    void paint(QPainter* painter) const;

    //! The parts of the clef, for an animation which draws it

    //! The staff, and a faint trace of the clef
    void paintBegin(QPainter* painter) const;

    //! No section crosses itself; each one passes over those before it.
    using Section = std::pair<int, int>;
    const std::vector<Section>& sections() const { return m_sections; }
    void paintSection(QPainter* painter, int section) const;

    //! Below a crossing the strands are interrupted. This is what is missing there as long as nothing passes over them.
    struct Crossing {
        int under = 0;            // section
        int over = 0;             // station
    };
    std::vector<Crossing> crossings() const;
    void paintInterruption(QPainter* painter, int crossing) const;

    QRectF bounds() const;
    QPointF center(int station) const { return m_stations.at(station).point; }
    qreal width() const;          // which contains all the strands and their shadow
    int shadowLength() const;     // stations by which the shadow of a section goes beyond its end

    int strandCount() const;
    QPointF strandCenter(int strand, qreal station) const;
    QColor strandColor(int strand, qreal station) const;
    qreal strandWidth(int strand, int station) const;

    QPointF ballCenter() const { return m_stations.back().point; }
    qreal ballRadius() const;
    QColor ballColor() const { return m_look.gLine; }

private:
    struct Station {
        QPointF point;
        QPointF normal;
        qreal half = 0.0;
        qreal line = 0.0;
    };

    enum class Ink {
        Normal,
        Trace,
        Interruption
    };

    qreal place(int strand) const;
    qreal strandWeight(int strand) const;
    qreal opacity(int strand, int station) const;
    void paintStrands(QPainter* painter, int from, int to, Ink ink, int crossing = 0) const;

    Look m_look;
    qreal m_scale = 0.0;
    int m_staff = 0;              // stations before the first sample
    int m_first = 0;              // station at which the staff begins
    std::vector<Station> m_stations;
    std::vector<Section> m_sections;
};
}
