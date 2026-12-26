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
#include "engraving/dom/masterscore.h"
#include "engraving/dom/measure.h"
#include "engraving/dom/mscore.h"
#include "engraving/dom/musicshape.h"
#include "engraving/dom/note.h"
#include "engraving/dom/page.h"
#include "engraving/dom/segment.h"
#include "engraving/dom/spanner.h"
#include "engraving/dom/system.h"
#include "engraving/dom/undo.h"
#include "engraving/iengravingfontsprovider.h"
#include "engraving/infrastructure/localfileinfoprovider.h"
#include "engraving/infrastructure/mscreader.h"
#include "engraving/rw/mscloader.h"
#include "engraving/symbols/symbolinsertion.h"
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

static constexpr double PAGE_SIZE_INCH = 80.0; // room enough that nothing is broken into lines
static constexpr double MARGIN = 0.75; // spatium

SymbolPreviewScore::SymbolPreviewScore(const modularity::ContextPtr& iocCtx)
    : Injectable(iocCtx)
{
}

SymbolPreviewScore::~SymbolPreviewScore() = default;

//---------------------------------------------------------
//   The music
//---------------------------------------------------------

std::unique_ptr<MasterScore> SymbolPreviewScore::load(const String& name) const
{
    ByteArray music;
    if (!io::File::readFile(io::path_t(u":/symbols/" + name + u".mscx"), music)) {
        LOGE() << "the music of the preview is missing: " << name;
        return nullptr;
    }
    ByteArray container = ByteArray::fromQByteArray("<files><file name=\"score.mscx\"><![CDATA[" + music.toQByteArray() + "]]></file></files>");
    io::Buffer buffer(&container);
    buffer.open(io::IODevice::ReadOnly);

    MscReader::Params params;
    params.device = &buffer;
    params.mode = MscIoMode::XmlFile;
    MscReader reader(params);
    if (!reader.open()) {
        return nullptr;
    }

    std::unique_ptr<MasterScore> score(compat::ScoreAccess::createMasterScoreWithBaseStyle(iocContext()));
    score->setFileInfoProvider(std::make_shared<LocalFileInfoProvider>(io::path_t("preview.mscx")));
    SettingsCompat audioSettings;
    const Ret ret = MscLoader().loadMscz(score.get(), reader, audioSettings, false);
    if (!ret) {
        LOGE() << "failed to load the music of the preview: " << ret.toString();
        return nullptr;
    }
    return score;
}

void SymbolPreviewScore::applyStyle(MasterScore* score, const MStyle& style) const
{
    MStyle own = score->style();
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

    score->setEngravingFont(score->engravingFonts()->fontByName(own.styleSt(Sid::musicalSymbolFont).toStdString()));
    score->setStyle(own);
    score->styleChanged();
    score->createPaddingTable();
}

MasterScore* SymbolPreviewScore::scoreFor(const SymbolDefinition& definition, const MStyle& style)
{
    const String name = definition.kind != SymbolKind::Notehead ? u"preview"
                        : definition.isCluster ? u"preview-clusters" : u"preview-heads";
    std::unique_ptr<MasterScore>& score = m_scores[name];
    if (!score) {
        score = load(name);
        if (score) {
            applyStyle(score.get(), style);
            score->setLayoutAll();
            score->doLayout();
        }
    }
    return score.get();
}

static std::vector<Note*> notesOf(const Score* score)
{
    std::vector<Note*> notes;
    for (Segment* segment = score->firstSegment(SegmentType::ChordRest); segment; segment = segment->next1(SegmentType::ChordRest)) {
        if (EngravingItem* item = segment->element(0); item && item->isChord()) {
            notes.insert(notes.end(), toChord(item)->notes().begin(), toChord(item)->notes().end());
        }
    }
    return notes;
}

//---------------------------------------------------------
//   The definition in it
//---------------------------------------------------------

void SymbolPreviewScore::setDefinition(const SymbolDefinition& definition, const MStyle& style, const SymbolDefinitions& lines)
{
    m_items.clear();
    if (m_score && m_score->undoStack()->canUndo()) {
        m_score->undoRedo(true, nullptr); // the last one
    }
    m_score = scoreFor(definition, style);
    if (!m_score) {
        return;
    }

    SymbolDefinition shown = definition;
    shown.id = u"preview";
    for (const SymbolDefinitionPtr& line : lines) {
        m_score->symbolLibrary()->setDefinition(line);
    }
    m_score->symbolLibrary()->setDefinition(std::make_shared<const SymbolDefinition>(shown));

    m_score->startCmd(TranslatableString::untranslatable("Preview"));
    insert(m_score->symbolLibrary()->definition(shown.id), lines);
    m_score->endCmd();
}

void SymbolPreviewScore::insert(const SymbolDefinitionPtr& definition, const SymbolDefinitions& lines)
{
    // | . . _ | . . _ |: the first note lies in the staff, the fifth one is high
    const std::vector<Note*> notes = notesOf(m_score);
    auto place = [&](size_t first, size_t last) {
        SymbolInsertion::Place result;
        for (size_t i = first; i <= last && i < notes.size(); ++i) {
            result.beats.push_back(notes[i]->tick());
            result.notes.push_back(notes[i]);
        }
        result.end = notes.at(last)->chord()->endTick();
        return result;
    };

    switch (definition->kind) {
    case SymbolKind::Symbol: {
        const bool isTechnique = !definition->durationLine.empty() || !definition->transitionLine.empty();
        if (isTechnique && definition->anchor == SymbolDefinition::Anchor::Beat) {
            // How it turns into another one, and how it lasts
            m_items = SymbolInsertion::addSymbols(m_score, place(0, 5), { definition, definition }, true, lines);
            break;
        }
        for (const size_t i : { size_t(0), size_t(4) }) {
            const std::vector<EngravingItem*> added = SymbolInsertion::addSymbols(m_score, place(i, i), { definition });
            m_items.insert(m_items.end(), added.begin(), added.end());
        }
    } break;
    case SymbolKind::Line:
        m_items = { SymbolInsertion::addLine(m_score, place(0, 5), definition) };
        break;
    case SymbolKind::Notehead: {
        const SymbolInsertion::Place all = place(0, notes.size() - 1);
        SymbolInsertion::setNoteheads(m_score, all, definition);
        m_items.assign(all.notes.begin(), all.notes.end());
    } break;
    case SymbolKind::Shape: {
        if (definition->shape.type == SymbolShapeStyle::Type::Contour) {
            m_items = { SymbolInsertion::addShape(m_score, place(0, 5), definition) };
            break;
        }
        // An empty measure behind it, for its line
        const SymbolInsertion::Place inBox = place(0, 2);
        m_score->select(m_score->firstMeasure()->nextMeasure(), SelectType::RANGE, 0);
        m_score->cmdDeleteSelection();
        m_items = { SymbolInsertion::addShape(m_score, inBox, definition, 1) };
        m_score->deselectAll();
    } break;
    }
}

//---------------------------------------------------------
//   Painting
//---------------------------------------------------------

static RectF boundsOf(const EngravingItem* item)
{
    return item->ldata()->bbox().translated(item->pagePos());
}

void SymbolPreviewScore::paint(QPainter* painter, const QRectF& rect, double maxPixelsPerSpatium) const
{
    if (!m_score || m_score->pages().empty() || rect.isEmpty()) {
        return;
    }

    const double spatium = m_score->style().spatium();
    const Page* page = m_score->pages().front();
    const System* system = m_score->firstMeasure()->system();
    const Measure* last = m_score->lastMeasure();
    const double left = m_score->firstMeasure()->pagePos().x();
    RectF music(left, system->staffYpage(0), last->pagePos().x() + last->ldata()->bbox().width() - left, 4.0 * spatium);
    for (const Note* note : notesOf(m_score)) {
        music.unite(boundsOf(note->chord()));
    }
    for (const EngravingItem* item : m_items) {
        if (item->isSpanner()) {
            for (const SpannerSegment* segment : toSpanner(item)->spannerSegments()) {
                music.unite(boundsOf(segment));
            }
        } else {
            music.unite(boundsOf(item));
        }
    }
    const double margin = MARGIN * spatium;
    music.adjust(-margin, -margin, margin, margin);

    const double scale = std::min({ maxPixelsPerSpatium / spatium, rect.width() / music.width(), rect.height() / music.height() });
    const SymbolPainter::DeviceScope scope(painter);
    painter->save();
    painter->setRenderHint(QPainter::Antialiasing);
    painter->translate(rect.center());
    painter->scale(scale, scale);
    painter->translate(-music.center().toQPointF());
    {
        Painter p(painter, "symbolpreview");
        const bool wasPrinting = m_score->printing();
        m_score->setPrinting(true); // nothing that is hidden
        for (const EngravingItem* item : const_cast<Page*>(page)->elements()) {
            if (!item->isPage() && (item->visible() || item->isSpannerSegment())) {
                scoreRenderer()->paintItem(p, item);
            }
        }
        m_score->setPrinting(wasPrinting);
    }
    painter->restore();
}
