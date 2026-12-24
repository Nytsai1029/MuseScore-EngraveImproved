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
#include "symbolpreviewscore.h"

#include <algorithm>

#include <QPainter>

#include "engraving/compat/scoreaccess.h"
#include "engraving/dom/chord.h"
#include "engraving/dom/factory.h"
#include "engraving/dom/masterscore.h"
#include "engraving/dom/measure.h"
#include "engraving/dom/mscore.h"
#include "engraving/dom/note.h"
#include "engraving/dom/page.h"
#include "engraving/dom/segment.h"
#include "engraving/dom/symbol.h"
#include "engraving/dom/system.h"
#include "engraving/iengravingfontsprovider.h"
#include "engraving/infrastructure/localfileinfoprovider.h"
#include "engraving/infrastructure/mscreader.h"
#include "engraving/rw/mscloader.h"
#include "engraving/symbols/symbollibrary.h"
#include "io/buffer.h"
#include "io/file.h"

#include "symbolpainter.h"

#include "log.h"

using namespace mu::symbols;
using namespace mu::engraving;
using namespace mu::engraving::rendering;
using namespace muse;
using namespace muse::draw;

static const io::path_t MUSIC_FILE(":/symbols/preview.mscx");
static constexpr double PAGE_SIZE_INCH = 80.0; // room enough that nothing is broken into lines
static constexpr double MARGIN = 0.75; // spatium

SymbolPreviewScore::SymbolPreviewScore(const modularity::ContextPtr& iocCtx)
    : Injectable(iocCtx)
{
}

SymbolPreviewScore::~SymbolPreviewScore() = default;

void SymbolPreviewScore::load()
{
    ByteArray music;
    if (!io::File::readFile(MUSIC_FILE, music)) {
        LOGE() << "the music of the preview is missing";
        return;
    }
    ByteArray container = ByteArray::fromQByteArray("<files><file name=\"score.mscx\"><![CDATA[" + music.toQByteArray() + "]]></file></files>");
    io::Buffer buffer(&container);
    buffer.open(io::IODevice::ReadOnly);

    MscReader::Params params;
    params.device = &buffer;
    params.mode = MscIoMode::XmlFile;
    MscReader reader(params);
    if (!reader.open()) {
        return;
    }

    std::unique_ptr<MasterScore> score(compat::ScoreAccess::createMasterScoreWithBaseStyle(iocContext()));
    score->setFileInfoProvider(std::make_shared<LocalFileInfoProvider>(io::path_t("preview.mscx")));
    SettingsCompat audioSettings;
    const Ret ret = MscLoader().loadMscz(score.get(), reader, audioSettings, false);
    if (!ret) {
        LOGE() << "failed to load the music of the preview: " << ret.toString();
        return;
    }
    m_score = std::move(score);
}

void SymbolPreviewScore::applyStyle(const MStyle& style)
{
    MStyle own = m_score->style();
    for (Sid id : { Sid::musicalSymbolFont, Sid::musicalTextFont, Sid::staffTextFontFace }) {
        own.set(id, style.value(id));
    }
    for (Sid id : { Sid::pageWidth, Sid::pageHeight, Sid::pagePrintableWidth }) {
        own.set(id, PAGE_SIZE_INCH);
    }
    own.set(Sid::showHeader, false);
    own.set(Sid::showFooter, false);
    own.set(Sid::showMeasureNumber, false);
    own.set(Sid::enableIndentationOnFirstSystem, false);
    own.set(Sid::firstSystemInstNameVisibility, static_cast<int>(InstrumentLabelVisibility::HIDE));
    own.set(Sid::lastSystemFillLimit, 1.0);

    m_score->setEngravingFont(m_score->engravingFonts()->fontByName(own.styleSt(Sid::musicalSymbolFont).toStdString()));
    m_score->setStyle(own);
    m_score->styleChanged();
    m_score->createPaddingTable();
}

std::vector<Note*> SymbolPreviewScore::notes() const
{
    std::vector<Note*> notes;
    for (Segment* segment = m_score->firstSegment(SegmentType::ChordRest); segment; segment = segment->next1(SegmentType::ChordRest)) {
        if (EngravingItem* item = segment->element(0); item && item->isChord()) {
            notes.push_back(toChord(item)->upNote());
        }
    }
    return notes;
}

void SymbolPreviewScore::setDefinition(const SymbolDefinition& definition, const MStyle& style)
{
    if (!m_score) {
        load();
        if (!m_score) {
            return;
        }
        applyStyle(style);
    }
    m_definition = definition;

    for (Symbol* symbol : m_symbols) {
        symbol->parentItem()->remove(symbol);
        delete symbol;
    }
    m_symbols.clear();

    if (definition.kind == SymbolKind::Symbol && !definition.layers.empty()) {
        SymbolDefinition shown = definition;
        shown.id = u"preview";
        m_score->symbolLibrary()->setDefinition(std::make_shared<const SymbolDefinition>(shown));
        // At a note in the staff and at a high one, which it has to keep clear of
        const std::vector<Note*> notes = this->notes();
        for (size_t i : { size_t(0), size_t(4) }) {
            Note* note = notes.at(i);
            EngravingItem* parent = definition.anchor == SymbolDefinition::Anchor::Note
                                    ? static_cast<EngravingItem*>(note) : note->chord()->segment();
            Symbol* symbol = Factory::createSymbol(parent);
            symbol->setParent(parent);
            symbol->setTrack(0);
            symbol->setDefinitionId(shown.id);
            parent->add(symbol);
            m_symbols.push_back(symbol);
        }
    }

    m_score->setLayoutAll();
    m_score->doLayout();
}

//---------------------------------------------------------
//   What the score does not draw
//---------------------------------------------------------

RectF SymbolPreviewScore::overlayBox() const
{
    const double spatium = m_score->style().spatium();
    const std::vector<Note*> notes = this->notes();
    const PointF first = notes.front()->pagePos();
    const PointF last = notes.back()->pagePos();
    const double staffTop = notes.front()->chord()->measure()->system()->staffYpage(0);

    if (m_definition.kind == SymbolKind::Line) {
        const double y = staffTop - (std::max(m_definition.distance, 0.5) + 1.5) * spatium;
        return RectF(first.x(), y - spatium, last.x() - first.x(), 2.0 * spatium);
    }
    if (m_definition.kind != SymbolKind::Shape) {
        return RectF();
    }
    if (m_definition.shape.type == SymbolShapeStyle::Type::Contour) {
        const PainterPath path = SymbolPainter::contourPath(m_definition.shape, last.x() - first.x(), spatium);
        return path.boundingRect().translated(PointF(first.x(), staffTop));
    }

    RectF box;
    for (size_t i = 0; i < 3; ++i) {
        const Chord* chord = notes.at(i)->chord();
        box.unite(chord->ldata()->bbox().translated(chord->pagePos()));
    }
    const double padding = m_definition.shape.padding * spatium;
    return box.adjusted(-padding, -padding, padding, padding);
}

void SymbolPreviewScore::paintOverlay(Painter* painter) const
{
    if (m_definition.kind != SymbolKind::Line && m_definition.kind != SymbolKind::Shape) {
        return;
    }
    const SymbolDrawing::Params params = SymbolDrawing::params(m_score->style(), m_score->style().spatium());
    const RectF box = overlayBox();

    if (m_definition.kind == SymbolKind::Line) {
        const double y = box.center().y();
        SymbolPainter::drawLine(m_definition, PointF(box.left(), y), PointF(box.right(), y), params, painter, Color::BLACK);
    } else if (m_definition.shape.type == SymbolShapeStyle::Type::Contour) {
        const Note* first = notes().front();
        const PointF origin(first->pagePos().x(), first->chord()->measure()->system()->staffYpage(0));
        SymbolPainter::drawContour(m_definition.shape, origin, notes().back()->pagePos().x() - origin.x(), params, painter, Color::BLACK);
    } else {
        SymbolPainter::drawBox(m_definition.shape, box, params, painter, Color::BLACK);
        if (!m_definition.shape.continuationLine.empty()) {
            SymbolDefinition arrow;
            arrow.kind = SymbolKind::Line;
            arrow.body.dash = m_definition.shape.dash;
            arrow.endCap.type = SymbolLineCap::Type::Arrow;
            const double y = box.center().y();
            SymbolPainter::drawLine(arrow, PointF(box.right(), y), PointF(notes().back()->pagePos().x(), y), params, painter, Color::BLACK);
        }
    }
}

void SymbolPreviewScore::paintHeads(QPainter* painter, const QRectF& rect, double maxPixelsPerSpatium) const
{
    static constexpr double WIDTH = 17.0;
    static constexpr double HEIGHT = 9.0;
    static constexpr double STEM = 3.5;

    struct Place {
        NoteHeadType type;
        double x;
        double y; // from the middle line
        double stem;
    };
    static const std::vector<Place> PLACES {
        { NoteHeadType::HEAD_BREVIS, 1.0, 0.0, 0.0 }, { NoteHeadType::HEAD_WHOLE, 4.5, 0.5, 0.0 },
        { NoteHeadType::HEAD_HALF, 8.0, 1.0, STEM }, { NoteHeadType::HEAD_HALF, 10.5, -1.0, -STEM },
        { NoteHeadType::HEAD_QUARTER, 13.0, 1.5, STEM }, { NoteHeadType::HEAD_QUARTER, 15.0, -0.5, -STEM },
    };

    const double pixels = std::min({ maxPixelsPerSpatium, rect.width() / WIDTH, rect.height() / HEIGHT });
    const SymbolPainter::DeviceScope scope(painter);
    painter->save();
    painter->translate(rect.center());
    painter->scale(pixels / SPATIUM20, pixels / SPATIUM20);
    {
        Painter p(painter, "symbolpreview");
        const SymbolDrawing::Params params = SymbolDrawing::params(m_score->style(), SPATIUM20);
        p.translate(PointF(-WIDTH * 0.5, 0.0) * SPATIUM20);
        p.setPen(Pen(Color::BLACK, 0.11 * SPATIUM20));
        for (int line = -2; line <= 2; ++line) {
            p.drawLine(LineF(0.0, line * SPATIUM20, WIDTH * SPATIUM20, line * SPATIUM20));
        }

        for (const Place& place : PLACES) {
            const SymbolHead& head = m_definition.head(place.type);
            const PointF pos = PointF(place.x, place.y) * SPATIUM20;
            if (head.layers.empty()) {
                continue;
            }
            static constexpr double CLUSTER = 2.0; // from the highest to the lowest note, in spatium
            const double height = m_definition.isCluster ? CLUSTER : 0.0;
            const PointF highest = pos - PointF(0.0, height * 0.5 * SPATIUM20);
            SymbolPainter::drawHead(SymbolPainter::stretched(head, height), highest, place.stem, params, &p, Color::BLACK);
        }
    }
    painter->restore();
}

//---------------------------------------------------------
//   Painting
//---------------------------------------------------------

void SymbolPreviewScore::paint(QPainter* painter, const QRectF& rect, double maxPixelsPerSpatium) const
{
    if (!m_score || m_score->pages().empty() || rect.isEmpty()) {
        return;
    }
    painter->setRenderHint(QPainter::Antialiasing);
    if (m_definition.kind == SymbolKind::Notehead) {
        paintHeads(painter, rect, maxPixelsPerSpatium);
        return;
    }

    const double spatium = m_score->style().spatium();
    const Page* page = m_score->pages().front();
    const System* system = m_score->firstMeasure()->system();
    const Measure* last = m_score->lastMeasure();
    const double left = m_score->firstMeasure()->pagePos().x();
    RectF music(left, system->staffYpage(0), last->pagePos().x() + last->ldata()->bbox().width() - left, 4.0 * spatium);
    for (const Note* note : notes()) {
        const Chord* chord = note->chord();
        music.unite(chord->ldata()->bbox().translated(chord->pagePos()));
    }
    for (const Symbol* symbol : m_symbols) {
        music.unite(symbol->ldata()->bbox().translated(symbol->pagePos()));
    }
    const RectF overlay = overlayBox();
    if (!overlay.isEmpty()) {
        music.unite(overlay);
    }
    const double margin = MARGIN * spatium;
    music.adjust(-margin, -margin, margin, margin);

    const double scale = std::min({ maxPixelsPerSpatium / spatium, rect.width() / music.width(), rect.height() / music.height() });
    const SymbolPainter::DeviceScope scope(painter);
    painter->save();
    painter->translate(rect.center());
    painter->scale(scale, scale);
    painter->translate(-music.center().toQPointF());
    {
        Painter p(painter, "symbolpreview");
        for (const EngravingItem* item : const_cast<Page*>(page)->elements()) {
            if (!item->isPage()) {
                scoreRenderer()->paintItem(p, item);
            }
        }
        paintOverlay(&p);
    }
    painter->restore();
}
