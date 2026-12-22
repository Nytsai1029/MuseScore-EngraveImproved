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

#include "rastrumclef.h"

#include <algorithm>
#include <cmath>
#include <iterator>

#include <QLinearGradient>
#include <QPainter>
#include <QPolygonF>

#include "rastrumclefdata.h"

namespace mu::appshell::rastrumclef {
static constexpr int SAMPLE_COUNT = static_cast<int>(std::size(SAMPLES));

//! Samples at which the sections end; each of them lies clear of the crossings
static constexpr int PEN_BEGIN = 54;                // before the clef
static constexpr int LEFT_SIDE = 178;
static constexpr int HEAD = 276;

static constexpr int SHADOW_BEGIN = 76;             // hidden by the left side of the clef
static constexpr int SHADOW_LAYERS = 5;
static constexpr int SHADOW_STEP = 3;               // samples between the ends of two layers
static constexpr qreal SHADOW_SPREAD = 22.0;
static constexpr qreal SHADOW_OFFSET = 14.0;

static qreal smooth(qreal x)
{
    const qreal t = std::clamp(x, 0.0, 1.0);
    return t * t * (3.0 - 2.0 * t);
}

static qreal visibility(const Cover& c, int i)
{
    if (i <= c.start || i >= c.end) {
        return 1.0;
    }
    if (i >= c.from && i <= c.to) {
        return 0.0;
    }
    return smooth(i < c.from ? qreal(c.from - i) / (c.from - c.start) : qreal(i - c.to) / (c.end - c.to));
}

static QColor mixed(const QColor& a, const QColor& b, qreal k)
{
    k = std::clamp(k, 0.0, 1.0);
    return QColor::fromRgbF(a.redF() + (b.redF() - a.redF()) * k,
                            a.greenF() + (b.greenF() - a.greenF()) * k,
                            a.blueF() + (b.blueF() - a.blueF()) * k,
                            a.alphaF() + (b.alphaF() - a.alphaF()) * k);
}

static QColor faded(QColor c, qreal opacity)
{
    c.setAlphaF(c.alphaF() * opacity);
    return c;
}

//! The outline of a band beside the center line
template<typename Stations, typename Lower, typename Upper>
static QPolygonF band(const Stations& stations, int from, int to, Lower lower, Upper upper)
{
    QPolygonF outline;
    for (int i = from; i <= to; ++i) {
        outline << stations[i].point + stations[i].normal * upper(stations[i]);
    }
    for (int i = to; i >= from; --i) {
        outline << stations[i].point + stations[i].normal * lower(stations[i]);
    }
    return outline;
}
}

using namespace mu::appshell;

RastrumClef::Look RastrumClef::lookFor(bool isDark, const QColor& singleInk)
{
    Look look;
    if (singleInk.isValid()) {
        look.inkTop = look.inkBottom = look.gLine = singleInk;
        look.trace = rastrumclef::faded(singleInk, 0.25);
    } else if (isDark) {
        look.inkTop = QColor("#FFFDF5");
        look.inkBottom = QColor("#E6DCC4");
        look.gLine = QColor("#F4553A");
        look.trace = QColor(255, 250, 235, 26);
        look.shadow = QColor(0, 0, 0, 96);
    } else {
        look.inkTop = QColor("#2F6ACB");
        look.inkBottom = QColor("#123374");
        look.gLine = QColor("#D9381E");
        look.trace = QColor(30, 80, 162, 30);
        look.shadow = QColor(20, 50, 110, 34);
    }
    return look;
}

RastrumClef::RastrumClef(const Look& look)
    : m_look(look)
{
    using namespace rastrumclef;

    m_scale = look.height / HEIGHT;
    const QPointF origin = look.position - QPointF(CENTER, STAFF_Y) * m_scale;
    const qreal spacing = (SAMPLES[1].x - SAMPLES[0].x) * m_scale;

    // The samples, and before them as much straight staff as is needed
    m_staff = std::max(0, static_cast<int>(std::ceil((origin.x() + SAMPLES[0].x * m_scale - look.staffLeft) / spacing)));
    m_stations.reserve(m_staff + SAMPLE_COUNT);
    for (int i = -m_staff; i < SAMPLE_COUNT; ++i) {
        const Sample& s = SAMPLES[std::max(i, 0)];
        const QPointF p = origin + QPointF(s.x, s.y) * m_scale + QPointF(std::min(i, 0) * spacing, 0.0);
        m_stations.push_back({ p, QPointF(), s.half * m_scale, s.line * m_scale });
    }

    const int last = static_cast<int>(m_stations.size()) - 1;
    for (int i = 0; i <= last; ++i) {
        const QPointF d = m_stations[std::min(i + 1, last)].point - m_stations[std::max(i - 1, 0)].point;
        m_stations[i].normal = QPointF(-d.y(), d.x()) / std::hypot(d.x(), d.y());
    }

    while (m_stations[m_first + 1].point.x() <= look.staffLeft) {
        ++m_first;
    }
    m_stations[m_first].point.setX(look.staffLeft);

    m_sections = { { m_staff + PEN_BEGIN, m_staff + LEFT_SIDE }, { m_staff + LEFT_SIDE, m_staff + HEAD }, { m_staff + HEAD, last } };
}

void RastrumClef::paint(QPainter* painter) const
{
    paintStrands(painter, m_first, m_sections.front().first + 1, Ink::Normal);
    for (int i = 0; i < static_cast<int>(m_sections.size()); ++i) {
        paintSection(painter, i);
    }

    painter->save();
    painter->setRenderHint(QPainter::Antialiasing);
    painter->setPen(Qt::NoPen);
    painter->setBrush(ballColor());
    painter->drawEllipse(ballCenter(), ballRadius(), ballRadius());
    painter->restore();
}

void RastrumClef::paintBegin(QPainter* painter) const
{
    paintStrands(painter, m_first, m_sections.front().first + 1, Ink::Normal);
    paintStrands(painter, m_sections.front().first + 1, m_sections.back().second, Ink::Trace);
}

void RastrumClef::paintSection(QPainter* painter, int section) const
{
    using namespace rastrumclef;

    const auto [from, to] = m_sections.at(section);

    if (m_look.shadow.isValid()) {
        painter->save();
        painter->setRenderHint(QPainter::Antialiasing);
        painter->setPen(Qt::NoPen);
        painter->setBrush(faded(m_look.shadow, 1.0 / SHADOW_LAYERS));
        painter->translate(0.0, SHADOW_OFFSET * m_scale);
        const bool isLast = section == static_cast<int>(m_sections.size()) - 1;
        for (int k = 0; k < SHADOW_LAYERS; ++k) {
            // The layers of a section end one after another, and those of the next one begin there
            const int begin = section == 0 ? m_staff + SHADOW_BEGIN + 2 * k : from + SHADOW_STEP * (k + 1);
            const int end = isLast ? to : to + SHADOW_STEP * (k + 1);
            const qreal spread = SHADOW_SPREAD * m_scale * (1.0 - 1.25 * k / SHADOW_LAYERS);
            painter->drawPolygon(band(m_stations, begin, end,
                                      [&](const Station& s) { return -s.half - s.line / 2 - spread; },
                                      [&](const Station& s) { return s.half + s.line / 2 + spread; }), Qt::WindingFill);
        }
        painter->restore();
    }

    // Reaches into the section before it, so that no seam shows
    paintStrands(painter, from - 1, to, Ink::Normal);
}

std::vector<RastrumClef::Crossing> RastrumClef::crossings() const
{
    using namespace rastrumclef;

    std::vector<Crossing> result;
    for (int c = 0; c < CROSSINGS; ++c) {
        int section = 0;
        while (m_staff + COVERS[0][c].from > m_sections.at(section).second) {
            ++section;
        }
        result.push_back({ section, m_staff + CROSSED_AT[c] });
    }
    return result;
}

void RastrumClef::paintInterruption(QPainter* painter, int crossing) const
{
    paintStrands(painter, m_sections.front().first, m_sections.back().second, Ink::Interruption, crossing);
}

void RastrumClef::paintStrands(QPainter* painter, int from, int to, Ink ink, int crossing) const
{
    using namespace rastrumclef;

    painter->save();
    painter->setRenderHint(QPainter::Antialiasing);
    painter->setPen(Qt::NoPen);

    for (int n = 0; n < strandCount(); ++n) {
        const qreal weight = strandWeight(n);
        auto piece = [&](int a, int b) {
            return band(m_stations, a, b,
                        [&](const Station& s) { return s.half * place(n) - s.line * weight / 2; },
                        [&](const Station& s) { return s.half * place(n) + s.line * weight / 2; });
        };
        auto color = [&](int i) { return ink == Ink::Trace ? m_look.trace : strandColor(n, i); };

        if (ink == Ink::Interruption) {
            const Cover& c = COVERS[m_look.fiveStrands ? n : 2 * n][crossing];
            const int a = m_staff + c.start;
            const int b = m_staff + c.end;
            QLinearGradient gradient(strandCenter(n, a), strandCenter(n, b));
            gradient.setColorAt(0.0, color(a));
            gradient.setColorAt(1.0, color(b));
            painter->setBrush(gradient);
            painter->drawPolygon(piece(a, b));
            continue;
        }

        for (int i = from; i < to;) {
            int j = i + 1;
            if (opacity(n, i) >= 1.0 && opacity(n, j) >= 1.0) {
                while (j < to && opacity(n, j + 1) >= 1.0) {
                    ++j;
                }
                const qreal top = m_look.position.y() + (TOP - STAFF_Y) * m_scale;
                QLinearGradient gradient(0.0, top, 0.0, top + m_look.height);
                const bool plain = ink == Ink::Trace || (m_look.fiveStrands ? n == G_LINE : n == 1);
                gradient.setColorAt(0.0, plain ? color(i) : m_look.inkTop);
                gradient.setColorAt(1.0, plain ? color(i) : m_look.inkBottom);
                painter->setBrush(gradient);
                painter->drawPolygon(piece(i, j));
            } else {
                while (j < to && opacity(n, j) < 1.0) {
                    ++j;
                }
                // Reaches into the opaque piece before it, so that no seam shows
                const int a = ink == Ink::Trace ? i : std::max(i - 1, from);
                const QPointF begin = strandCenter(n, a);
                const QPointF axis = strandCenter(n, j) - begin;
                QGradientStops stops;
                qreal previous = 0.0;
                for (int m = a; m <= j; ++m) {
                    const qreal along = QPointF::dotProduct(strandCenter(n, m) - begin, axis) / QPointF::dotProduct(axis, axis);
                    previous = std::clamp(along, previous, 1.0);
                    stops << QGradientStop(previous, faded(color(m), opacity(n, m)));
                }
                QLinearGradient gradient(begin, begin + axis);
                gradient.setStops(stops);
                painter->setBrush(gradient);
                painter->drawPolygon(piece(a, j));
            }
            i = j;
        }
    }

    painter->restore();
}

QRectF RastrumClef::bounds() const
{
    const qreal margin = width() / 2;
    QPolygonF line;
    for (int i = m_sections.front().first; i <= m_sections.back().second; ++i) {
        line << m_stations[i].point;
    }
    return line.boundingRect().adjusted(-margin, -margin, margin, margin);
}

qreal RastrumClef::width() const
{
    using namespace rastrumclef;

    qreal widest = 0.0;
    for (int i = m_sections.front().first; i <= m_sections.back().second; ++i) {
        widest = std::max(widest, 2.0 * m_stations[i].half + 2.5 * m_stations[i].line);
    }
    return widest + 2.0 * (SHADOW_SPREAD + SHADOW_OFFSET) * m_scale;
}

int RastrumClef::shadowLength() const
{
    return rastrumclef::SHADOW_LAYERS * rastrumclef::SHADOW_STEP;
}

int RastrumClef::strandCount() const
{
    return m_look.fiveStrands ? rastrumclef::STRANDS : 3;
}

qreal RastrumClef::place(int strand) const
{
    return 2.0 * strand / (strandCount() - 1) - 1.0;
}

qreal RastrumClef::opacity(int strand, int station) const
{
    using namespace rastrumclef;

    qreal result = 1.0;
    for (const Cover& c : COVERS[m_look.fiveStrands ? strand : 2 * strand]) {
        result = std::min(result, visibility(c, station - m_staff));
    }
    if (m_look.staffFade > 0.0) {
        result *= smooth((m_stations[station].point.x() - m_look.staffLeft) / m_look.staffFade);
    }
    return result;
}

QPointF RastrumClef::strandCenter(int strand, qreal station) const
{
    const int last = static_cast<int>(m_stations.size()) - 1;
    const int i = std::clamp(static_cast<int>(station), 0, last);
    auto at = [&](const Station& s) { return s.point + s.normal * (s.half * place(strand)); };
    const QPointF p = at(m_stations[i]);
    return p + (at(m_stations[std::min(i + 1, last)]) - p) * (station - i);
}

QColor RastrumClef::strandColor(int strand, qreal station) const
{
    if (m_look.fiveStrands ? strand == rastrumclef::G_LINE : strand == 1) {
        return m_look.gLine;
    }
    const qreal top = m_look.position.y() + (rastrumclef::TOP - rastrumclef::STAFF_Y) * m_scale;
    return rastrumclef::mixed(m_look.inkTop, m_look.inkBottom, (strandCenter(strand, station).y() - top) / m_look.height);
}

qreal RastrumClef::strandWeight(int strand) const
{
    return m_look.fiveStrands ? 1.0 : (strand == 1 ? 1.5 : 2.5);
}

qreal RastrumClef::strandWidth(int strand, int station) const
{
    return m_stations.at(station).line * strandWeight(strand);
}

qreal RastrumClef::ballRadius() const
{
    return rastrumclef::BALL_RADIUS * m_scale;
}
