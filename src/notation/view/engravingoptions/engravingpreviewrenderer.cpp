/*
 * SPDX-License-Identifier: GPL-3.0-only
 * MuseScore-CLA-applies
 *
 * MuseScore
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
#include "engravingpreviewrenderer.h"

#include <algorithm>
#include <cmath>
#include <map>
#include <optional>
#include <QImage>
#include <tuple>
#include <unordered_map>

#include "io/buffer.h"

#include "engraving/compat/scoreaccess.h"
#include "engraving/dom/chord.h"
#include "engraving/dom/chordlist.h"
#include "engraving/dom/masterscore.h"
#include "engraving/dom/mscore.h"
#include "engraving/dom/note.h"
#include "engraving/dom/page.h"
#include "engraving/dom/slurtie.h"
#include "engraving/dom/staff.h"
#include "engraving/dom/stafftype.h"
#include "engraving/dom/system.h"
#include "engraving/dom/tie.h"
#include "engraving/dom/timesig.h"
#include "engraving/iengravingfontsprovider.h"
#include "engraving/infrastructure/localfileinfoprovider.h"
#include "engraving/infrastructure/mscreader.h"
#include "engraving/rw/mscloader.h"
#include "engraving/style/textstyle.h"
#include "engraving/types/types.h"

#include "linkedstylevalues.h"
#include "previewmusic.h"

#include "log.h"

using namespace mu::notation;
using namespace mu::engraving;
using namespace mu::engraving::rendering;

//! NOTE A page on which any snippet has room, so that no system or page break comes from the page.
//! A system fills the width only if a width is given
static constexpr double PAGE_SIZE_INCH = 80.0;

//! NOTE The distance between two systems of a picture of the music, in staff spaces
static constexpr double SYSTEM_DISTANCE = 5.0;

//! NOTE How far below the top of the page the first system of a picture of the music stands, in staff spaces: more
//! than anything above a staff reaches
static constexpr double FIRST_SYSTEM_TOP = 40.0;

//! NOTE The text over the arrow of an old bend is painted outside of its box, by up to this much, in staff spaces
static constexpr double BEND_TEXT_ROOM = 2.5;

//! NOTE Room around what is printed, in staff spaces: half of a line on the edge and the antialiasing of a
//! glyph would be cut otherwise
static constexpr double PICTURE_MARGIN = 0.5;

EngravingPreviewRenderer::EngravingPreviewRenderer(const muse::modularity::ContextPtr& iocCtx)
    : muse::Injectable(iocCtx)
{
}

//! NOTE Here, where the score is a complete type
EngravingPreviewRenderer::~EngravingPreviewRenderer() = default;

//! NOTE The reader of a score file wants a file (or a container of files): the one file in an XML container,
//! which a buffer holds
static muse::ByteArray inXmlContainer(const muse::ByteArray& mscx)
{
    QByteArray text = QByteArray::fromRawData(mscx.constChar(), static_cast<qsizetype>(mscx.size()));
    text.replace("]]>", "]]]]><![CDATA[>");

    return muse::ByteArray::fromQByteArray("<files><file name=\"score.mscx\"><![CDATA[" + text + "]]></file></files>");
}

namespace {
//! Whether the engine draws the item (TDraw): excludes time signatures carried only for across/above display,
//! hidden tablature fret numbers, and second chords/ties suppressed by cross-measure values
bool isDrawn(const EngravingItem* item)
{
    const EngravingItem* parent = item->parentItem();
    if (item->isChord() && toChord(item)->crossMeasure() == CrossMeasure::SECOND) {
        return false;
    }
    if (parent && parent->isChord() && toChord(parent)->crossMeasure() == CrossMeasure::SECOND) {
        return false;
    }
    if (item->isNote()) {
        const Note* note = toNote(item);
        if (note->chord() && note->chord()->crossMeasure() == CrossMeasure::SECOND) {
            return false;
        }
        if (note->shouldHideFret() || note->displayFret() == Note::DisplayFretOption::Hide) {
            return false;
        }
    }
    if (item->isTieSegment()) {
        const Tie* tie = toTieSegment(item)->tie();
        if (tie && tie->endNote() && tie->endNote()->chord()
            && tie->endNote()->chord()->crossMeasure() == CrossMeasure::SECOND) {
            return false;
        }
    }

    const EngravingItem* owner = item->isParenthesis() && parent && parent->isTimeSig() ? parent : item;
    if (!owner->isTimeSig()) {
        return true;
    }

    const TimeSig* timeSig = toTimeSig(owner);
    const Staff* staff = timeSig->staff();
    return timeSig->showOnThisStaff() && (!staff || staff->staffType(timeSig->tick())->genTimesig());
}

//! The box of what the page prints, as Page::tbbox has it, but of what is drawn only
muse::RectF drawnBoxOf(const Page* page)
{
    muse::RectF result;
    for (EngravingItem* item : page->elements()) {
        if (item != page && item->isPrintable() && isDrawn(item)) {
            const double above = item->isBend() ? BEND_TEXT_ROOM * item->spatium() : 0.0;
            result.unite(item->pageBoundingRect().adjusted(0.0, -above, 0.0, 0.0));
        }
    }

    return result.isEmpty() ? page->pageBoundingRect() : result;
}
}

muse::Ret EngravingPreviewRenderer::setMusic(const QString& notation)
{
    m_score.reset();
    m_error.clear();

    const muse::RetVal<muse::ByteArray> mscx = PreviewMusic::toMscx(notation);
    if (!mscx.ret) {
        m_error = QString::fromStdString(mscx.ret.text());
        return mscx.ret;
    }

    muse::ByteArray container = inXmlContainer(mscx.val);
    muse::io::Buffer buffer(&container);
    buffer.open(muse::io::IODevice::ReadOnly);

    MscReader::Params params;
    params.device = &buffer;
    params.mode = MscIoMode::XmlFile;

    MscReader reader(params);
    muse::Ret ret = reader.open();
    if (ret) {
        std::unique_ptr<MasterScore> score(compat::ScoreAccess::createMasterScoreWithBaseStyle(iocContext()));

        //! NOTE The loader asks the score for the name of its file
        score->setFileInfoProvider(std::make_shared<LocalFileInfoProvider>(muse::io::path_t("preview.mscx")));

        SettingsCompat audioSettings;
        ret = MscLoader().loadMscz(score.get(), reader, audioSettings, false);
        if (ret) {
            m_score = std::move(score);
            m_isLaidOut = false;
        }
    }

    if (!ret) {
        m_error = QString::fromStdString(ret.toString());
        LOGE() << "failed to load the music of a preview: " << ret.toString();
    }

    return ret;
}

QString EngravingPreviewRenderer::error() const
{
    return m_error;
}

bool EngravingPreviewRenderer::isLoaded() const
{
    return m_score != nullptr;
}

void EngravingPreviewRenderer::setShowsPage(bool showsPage)
{
    m_showsPage = showsPage;
}

bool EngravingPreviewRenderer::showsPage() const
{
    return m_showsPage;
}

const MasterScore* EngravingPreviewRenderer::score() const
{
    return m_score.get();
}

void EngravingPreviewRenderer::makePreviewStyle(MStyle& style, double systemWidthSp, StyleId keptId)
{
    const double systemWidthInch = systemWidthSp > 0.0 ? systemWidthSp * style.spatium() / DPI : PAGE_SIZE_INCH;

    style.set(Sid::pageWidth, systemWidthInch);
    style.set(Sid::pagePrintableWidth, systemWidthInch);
    style.set(Sid::pageHeight, PAGE_SIZE_INCH);
    style.set(Sid::pageTwosided, false);

    for (Sid margin : { Sid::pageEvenLeftMargin, Sid::pageOddLeftMargin, Sid::pageEvenTopMargin,
                        Sid::pageOddTopMargin, Sid::pageEvenBottomMargin, Sid::pageOddBottomMargin }) {
        style.set(margin, 0.0);
    }

    style.set(Sid::showHeader, false);
    style.set(Sid::showFooter, false);
    if (keptId != Sid::showMeasureNumber) {
        style.set(Sid::showMeasureNumber, false);
    }

    if (keptId != Sid::enableIndentationOnFirstSystem) {
        style.set(Sid::enableIndentationOnFirstSystem, false);
    }
    if (keptId != Sid::firstSystemInstNameVisibility) {
        style.set(Sid::firstSystemInstNameVisibility, static_cast<int>(InstrumentLabelVisibility::HIDE));
    }
    if (keptId != Sid::subsSystemInstNameVisibility) {
        style.set(Sid::subsSystemInstNameVisibility, static_cast<int>(InstrumentLabelVisibility::HIDE));
    }

    //! NOTE The systems are neither spread over the height of the page, nor is the last one made as wide as the page
    //! (unless the preview is showing `lastSystemFillLimit` itself on a system of a given width)
    style.set(Sid::enableVerticalSpread, false);
    if (keptId != Sid::lastSystemFillLimit || systemWidthSp <= 0.0) {
        style.set(Sid::lastSystemFillLimit, 1.0);
    }

    //! NOTE The system after a break stands close under the one before: how far apart the systems of a page are is
    //! no part of what a picture of the music shows (the vertical spacing is shown on pages), and so two systems
    //! have room in the pane. What is in between still keeps them apart
    style.set(Sid::minSystemDistance, Spatium(SYSTEM_DISTANCE));
    style.set(Sid::maxSystemDistance, Spatium(SYSTEM_DISTANCE));

    //! NOTE The first system stands as low on the page as this, and lower only when something reaches higher above it
    //! (PageLayout): so low that nothing does, the system stays where it is when an option moves a sign above it, and
    //! the sign is what moves in the picture — not the staff, away from it
    style.set(Sid::staffUpperBorder, Spatium(FIRST_SYSTEM_TOP));
}

void EngravingPreviewRenderer::layout(const MStyle& style, const std::vector<Override>& overrides,
                                      double systemWidthSp, StyleId keptId)
{
    IF_ASSERT_FAILED(isLoaded()) {
        return;
    }

    //! NOTE What the style makes of the music on a style change can depend on what a layout derives first: the
    //! texts of the play counts are made for the measures whose end barline a layout has made an end repeat
    //! (Measure::styleChanged). The music is laid out once as it is read, as a score which is opened is, so that
    //! every layout of the preview starts from there
    if (!m_isLaidOut) {
        m_score->setLayoutAll();
        m_score->doLayout();
        m_isLaidOut = true;
    }

    MStyle previewStyle = style;
    if (!m_showsPage) {
        makePreviewStyle(previewStyle, systemWidthSp, keptId);
    }

    //! NOTE A value is shown with what choosing it sets too (as a preset of the chord symbols, its file)
    for (const Override& override : overrides) {
        previewStyle.set(override.id, override.value);
        for (const auto& [linkedId, linkedValue] : linkedStyleValues(override.id, override.value)) {
            previewStyle.set(linkedId, linkedValue);
        }
    }

    //! NOTE What a change of the style takes with it, as when a style is applied to a score (see ChangeStyle)
    const MStyle& oldStyle = m_score->style();
    const double oldSpatium = oldStyle.spatium();
    const bool oldConcertPitch = oldStyle.styleB(Sid::concertPitch);
    const bool newConcertPitch = previewStyle.styleB(Sid::concertPitch);

    if (oldStyle.styleSt(Sid::musicalSymbolFont) != previewStyle.styleSt(Sid::musicalSymbolFont)) {
        const std::string fontName = previewStyle.styleSt(Sid::musicalSymbolFont).toStdString();
        m_score->setEngravingFont(m_score->engravingFonts()->fontByName(fontName));
    }

    if (oldConcertPitch != newConcertPitch) {
        m_score->cmdConcertPitchChanged(newConcertPitch);
    }

    m_score->setStyle(previewStyle);
    m_score->chordList()->unload();
    m_score->checkChordList();

    if (oldSpatium != previewStyle.spatium()) {
        m_score->spatiumChanged(oldSpatium, previewStyle.spatium());
    }

    m_score->styleChanged();
    m_score->createPaddingTable();

    m_score->setLayoutAll();
    m_score->doLayout();

    if (m_score->pages().empty()) {
        m_pictureRect = muse::RectF();
    } else if (m_showsPage) {
        m_pictureRect = muse::RectF();
        for (const Page* page : m_score->pages()) {
            m_pictureRect.unite(page->ldata()->bbox().translated(page->pos()));
        }
    } else {
        const double margin = PICTURE_MARGIN * previewStyle.spatium();
        m_pictureRect = drawnBoxOf(m_score->pages().front()).adjusted(-margin, -margin, margin, margin);
    }
}

muse::SizeF EngravingPreviewRenderer::sizeInStaffSpaces() const
{
    if (!isLoaded() || m_score->pages().empty()) {
        return muse::SizeF();
    }

    return pictureRect().size() / m_score->style().spatium();
}

muse::PointF EngravingPreviewRenderer::pictureOriginInStaffSpaces() const
{
    if (!isLoaded() || m_score->pages().empty()) {
        return muse::PointF();
    }

    return pictureRect().topLeft() / m_score->style().spatium();
}

std::vector<muse::RectF> EngravingPreviewRenderer::pagesInStaffSpaces() const
{
    std::vector<muse::RectF> result;
    if (!isLoaded() || !m_showsPage) {
        return result;
    }

    const double spatium = m_score->style().spatium();
    for (const Page* page : m_score->pages()) {
        const muse::RectF rect = page->ldata()->bbox().translated(page->pos() - pictureRect().topLeft());
        result.emplace_back(rect.x() / spatium, rect.y() / spatium, rect.width() / spatium, rect.height() / spatium);
    }

    return result;
}

void EngravingPreviewRenderer::paint(muse::draw::Painter& painter, double pixelsPerStaffSpace,
                                     int deviceLogicalDpi) const
{
    if (!isLoaded() || m_score->pages().empty()) {
        return;
    }

    IScoreRenderer::PaintOptions options;
    options.isSetViewport = false;
    options.isPrinting = true;
    options.printPageBackground = false;
    options.fromPage = 0;
    options.deviceDpi = deviceLogicalDpi;

    const double pixelsPerSpatium = pixelsPerStaffSpace / m_score->style().spatium();
    painter.save();
    painter.scale(pixelsPerSpatium, pixelsPerSpatium);
    if (m_showsPage) {
        //! NOTE Every page, whole, where the layout put it (beside the one before)
        options.toPage = -1;
        options.isMultiPage = true;
        painter.translate(-pictureRect().topLeft());
    } else {
        //! NOTE A trimmed paint clips to the box of all that the page has (Page::tbbox), which holds what hangs out of
        //! the page too, such as the brace of a grand staff, and puts that box in the corner. The picture's own box has
        //! only what is drawn (a layout break above the first system is not): the music is moved back to it
        const Page* page = m_score->pages().front();
        options.toPage = 0;
        options.trimMarginPixelSize
            = static_cast<int>(std::ceil((PICTURE_MARGIN + BEND_TEXT_ROOM) * m_score->style().spatium()));
        const double trim = options.trimMarginPixelSize;
        painter.translate(page->tbbox().adjusted(-trim, -trim, trim, trim).topLeft() - pictureRect().topLeft());
    }
    scoreRenderer()->paintScore(&painter, m_score.get(), options);
    painter.restore();
}

QImage EngravingPreviewRenderer::picture(double pixelsPerStaffSpace, double devicePixelRatio) const
{
    const muse::SizeF size = sizeInStaffSpaces() * pixelsPerStaffSpace * devicePixelRatio;
    if (size.width() <= 0.0 || size.height() <= 0.0) {
        return QImage();
    }

    QImage image(QSize(static_cast<int>(std::ceil(size.width())), static_cast<int>(std::ceil(size.height()))),
                 QImage::Format_ARGB32_Premultiplied);
    image.setDevicePixelRatio(devicePixelRatio);
    image.fill(Qt::transparent);

    {
        muse::draw::Painter painter(&image, "engravingpreviewrenderer");
        paint(painter, pixelsPerStaffSpace, image.logicalDpiX());
    }

    return image;
}

//---------------------------------------------------------
//   What the layout is made of
//---------------------------------------------------------

namespace {
struct ItemCollector {
    muse::PointF origin;
    const std::unordered_map<const System*, int>* systems = nullptr;
    std::vector<EngravingPreviewRenderer::Item>* items = nullptr;
};

//! NOTE Pixels of a staff space of the pictures which are compared
constexpr double COMPARED_PIXELS_PER_STAFF_SPACE = 8.0;

//! NOTE Differing pixels closer than this (in staff spaces) belong to the same wash: keeps the words of a header or
//! the dashes of a line in one wash, while leaving headers on different pages or opposite margins separate
constexpr double DIFFERING_CLUSTER_GAP_SP = 1.5;

//! The parts of two pictures, in staff spaces, in which they differ; empty if they are the same
std::vector<muse::RectF> differingParts(const QImage& a, const QImage& b)
{
    if (a.size() != b.size()) {
        return { muse::RectF(0.0, 0.0, a.width() / COMPARED_PIXELS_PER_STAFF_SPACE,
                             a.height() / COMPARED_PIXELS_PER_STAFF_SPACE) };
    }

    const int gap = static_cast<int>(std::ceil(DIFFERING_CLUSTER_GAP_SP * COMPARED_PIXELS_PER_STAFF_SPACE));
    std::vector<QRect> clusters;

    const auto mergeRun = [&clusters, gap](const QRect& run) {
        QRect merged = run;
        size_t write = 0;
        for (size_t read = 0; read < clusters.size(); ++read) {
            if (clusters[read].adjusted(-gap, -gap, gap, gap).intersects(merged)) {
                merged = merged.united(clusters[read]);
            } else {
                clusters[write++] = clusters[read];
            }
        }
        clusters.resize(write);
        clusters.push_back(merged);
    };

    for (int y = 0; y < a.height(); ++y) {
        const QRgb* rowA = reinterpret_cast<const QRgb*>(a.constScanLine(y));
        const QRgb* rowB = reinterpret_cast<const QRgb*>(b.constScanLine(y));
        int runStart = -1;
        int runEnd = -1;
        for (int x = 0; x < a.width(); ++x) {
            const QRgb p = rowA[x];
            const QRgb q = rowB[x];
            if (std::abs(qAlpha(p) - qAlpha(q)) <= 16 && std::abs(qRed(p) - qRed(q)) <= 16) {
                continue;
            }
            if (runStart < 0) {
                runStart = x;
                runEnd = x;
            } else if (x - runEnd <= gap) {
                runEnd = x;
            } else {
                mergeRun(QRect(runStart, y, runEnd - runStart + 1, 1));
                runStart = x;
                runEnd = x;
            }
        }
        if (runStart >= 0) {
            mergeRun(QRect(runStart, y, runEnd - runStart + 1, 1));
        }
    }

    std::vector<muse::RectF> result;
    result.reserve(clusters.size());
    for (const QRect& box : clusters) {
        result.emplace_back(box.x() / COMPARED_PIXELS_PER_STAFF_SPACE,
                            box.y() / COMPARED_PIXELS_PER_STAFF_SPACE,
                            box.width() / COMPARED_PIXELS_PER_STAFF_SPACE,
                            box.height() / COMPARED_PIXELS_PER_STAFF_SPACE);
    }

    return result;
}

muse::RectF inStaffSpaces(const muse::RectF& rect, const muse::PointF& origin, double spatium)
{
    return muse::RectF((rect.topLeft() - origin) / spatium, rect.size() / spatium);
}

int tickOf(const EngravingItem* item)
{
    const Fraction tick = item->tick();
    return tick.isValid() && !tick.negative() ? tick.ticks() : -1;
}

//! The four points of a slur or tie, in the same places as the box
std::vector<muse::PointF> curveOf(const EngravingItem* item, const muse::PointF& origin, double spatium)
{
    std::vector<muse::PointF> curve;
    if (!item->isSlurTieSegment()) {
        return curve;
    }

    const SlurTieSegment* segment = toSlurTieSegment(item);
    for (Grip grip : { Grip::START, Grip::BEZIER1, Grip::BEZIER2, Grip::END }) {
        curve.push_back((item->pagePos() + segment->ups(grip).pos() - origin) / spatium);
    }

    return curve;
}

void collectItem(void* data, EngravingItem* item)
{
    //! NOTE The page is not music, an item without a box (an empty key signature) has nothing to compare, and a
    //! mark which is not printed (a layout break, a spacer) or not drawn is not in the picture
    if (item->isPage() || item->ldata()->bbox().isEmpty() || item->isLayoutBreak() || item->isSpacer()
        || !isDrawn(item)) {
        return;
    }

    const ItemCollector* collector = static_cast<ItemCollector*>(data);
    const double spatium = item->spatium();
    const muse::PointF origin = collector->origin;

    EngravingPreviewRenderer::Item result;
    result.type = item->type();
    result.track = item->track() == muse::nidx ? -1 : static_cast<int>(item->track());
    result.tick = tickOf(item);
    if (collector->systems) {
        if (const EngravingItem* systemItem = item->findAncestor(ElementType::SYSTEM)) {
            const auto it = collector->systems->find(toSystem(systemItem));
            if (it != collector->systems->end()) {
                result.system = it->second;
            }
        }
    }
    result.box = inStaffSpaces(item->ldata()->bbox().translated(item->pagePos()), origin, spatium);
    result.origin = (item->pagePos() - origin) / spatium;
    result.curve = curveOf(item, origin, spatium);

    collector->items->push_back(std::move(result));
}

bool comesBefore(const EngravingPreviewRenderer::Item& a, const EngravingPreviewRenderer::Item& b)
{
    return std::make_tuple(a.type, a.track, a.tick, a.box.top(), a.box.left())
           < std::make_tuple(b.type, b.track, b.tick, b.box.top(), b.box.left());
}

//! Whether two items, which have the same type, track and tick, differ by more than a hair
constexpr double SAME_WITHIN = 0.005;

bool differ(double a, double b)
{
    return std::abs(a - b) > SAME_WITHIN;
}

bool differ(const EngravingPreviewRenderer::Item& a, const EngravingPreviewRenderer::Item& b)
{
    if (differ(a.box.left(), b.box.left()) || differ(a.box.right(), b.box.right())
        || differ(a.box.top(), b.box.top()) || differ(a.box.bottom(), b.box.bottom())) {
        return true;
    }

    if (a.curve.size() != b.curve.size()) {
        return true;
    }

    for (size_t i = 0; i < a.curve.size(); ++i) {
        if (differ(a.curve[i].x(), b.curve[i].x()) || differ(a.curve[i].y(), b.curve[i].y())) {
            return true;
        }
    }

    return false;
}

bool kindComesBefore(const EngravingPreviewRenderer::Item& a, const EngravingPreviewRenderer::Item& b)
{
    return std::tie(a.type, a.track, a.tick) < std::tie(b.type, b.track, b.tick);
}

//! One edge of a box, and how far it moved
struct EdgeShift {
    double shift = 0.0;
    muse::PointF anchor;        // the middle of the edge in the layout as it is
    muse::PointF axis;          // (1, 0) or (0, 1)
};

std::optional<EdgeShift> largestEdgeShift(const EngravingPreviewRenderer::Item& was,
                                          const EngravingPreviewRenderer::Item& is)
{
    const muse::RectF& a = was.box;
    const muse::RectF& b = is.box;

    const EdgeShift edges[] = {
        { b.left() - a.left(), { a.left(), a.center().y() }, { 1.0, 0.0 } },
        { b.right() - a.right(), { a.right(), a.center().y() }, { 1.0, 0.0 } },
        { b.top() - a.top(), { a.center().x(), a.top() }, { 0.0, 1.0 } },
        { b.bottom() - a.bottom(), { a.center().x(), a.bottom() }, { 0.0, 1.0 } },
    };

    const EdgeShift* largest = std::max_element(std::begin(edges), std::end(edges),
                                                [](const EdgeShift& x, const EdgeShift& y) {
        return std::abs(x.shift) < std::abs(y.shift);
    });

    if (differ(largest->shift, 0.0)) {
        return *largest;
    }

    //! NOTE A Bezier curve whose inner control points move horizontally keeps the same bounding box edges;
    //! anchor the drag handle on the control point which moved most along its dominant axis
    if (was.curve.size() == is.curve.size() && !was.curve.empty()) {
        std::optional<EdgeShift> bestCurve;
        for (size_t k = 0; k < was.curve.size(); ++k) {
            const double dx = is.curve[k].x() - was.curve[k].x();
            const double dy = is.curve[k].y() - was.curve[k].y();
            const bool horizontal = std::abs(dx) >= std::abs(dy);
            const double shift = horizontal ? dx : dy;
            if (differ(shift, 0.0) && (!bestCurve || std::abs(shift) > std::abs(bestCurve->shift))) {
                bestCurve = EdgeShift { shift, was.curve[k], horizontal ? muse::PointF(1.0, 0.0) : muse::PointF(0.0, 1.0) };
            }
        }
        return bestCurve;
    }

    return std::nullopt;
}

//! Records what is different between the two layouts of an item, and keeps the edge which moved most
void noteChange(const EngravingPreviewRenderer::Item& was, const EngravingPreviewRenderer::Item& is,
                EngravingPreviewRenderer::Effect& effect, std::optional<EdgeShift>& largest)
{
    if (!differ(was, is)) {
        return;
    }

    effect.changed.push_back(was.box);
    effect.afterChanged.push_back(is.box);

    const std::optional<EdgeShift> shift = largestEdgeShift(was, is);
    if (shift && (!largest || std::abs(shift->shift) > std::abs(largest->shift))) {
        largest = shift;
    }
}

//! NOTE How much the probe changes the value, in the units the value has; nothing when the change is not one a
//! handle can drag
std::optional<double> differenceOf(const PropertyValue& current, const PropertyValue& probe)
{
    const auto number = [](const PropertyValue& value) -> std::optional<double> {
        switch (value.type()) {
        case P_TYPE::SPATIUM: return value.value<Spatium>().val();
        case P_TYPE::REAL: return value.toReal();
        case P_TYPE::INT: return static_cast<double>(value.toInt());
        default: return std::nullopt;
        }
    };

    if (current.type() == P_TYPE::POINT && probe.type() == P_TYPE::POINT) {
        const muse::PointF a = current.value<muse::PointF>();
        const muse::PointF b = probe.value<muse::PointF>();
        const bool xDiffers = differ(a.x(), b.x());
        const bool yDiffers = differ(a.y(), b.y());
        if (xDiffers == yDiffers) {
            return std::nullopt;
        }

        return xDiffers ? b.x() - a.x() : b.y() - a.y();
    }

    const std::optional<double> a = number(current);
    const std::optional<double> b = number(probe);
    return a && b ? std::optional<double>(*b - *a) : std::nullopt;
}
}

std::vector<EngravingPreviewRenderer::Item> EngravingPreviewRenderer::items() const
{
    std::vector<Item> result;
    if (!isLoaded() || m_score->pages().empty()) {
        return result;
    }

    //! NOTE The items of every page shown, from the top left corner of the picture
    std::unordered_map<const System*, int> systemIndices;
    int nextSystem = 0;
    for (Page* page : m_score->pages()) {
        for (const System* system : page->systems()) {
            systemIndices[system] = nextSystem++;
        }
        ItemCollector collector { pictureRect().topLeft() - page->pos(), &systemIndices, &result };
        page->scanElements(&collector, collectItem, false);
        if (!m_showsPage) {
            break;
        }
    }

    std::stable_sort(result.begin(), result.end(), comesBefore);
    return result;
}

//! NOTE Whether an item is only carried along by the change: same size, moved horizontally only (the top and
//! the bottom did not move), and — for a curve — the same shape, so only moved by `dx`
static bool isCarriedAlong(const EngravingPreviewRenderer::Item& was, const EngravingPreviewRenderer::Item& is,
                           double dx)
{
    if (differ(was.box.width(), is.box.width()) || differ(was.box.height(), is.box.height())
        || differ(was.box.top(), is.box.top()) || differ(was.box.bottom(), is.box.bottom())) {
        return false;
    }

    if (was.curve.size() != is.curve.size()) {
        return false;
    }

    for (size_t i = 0; i < was.curve.size(); ++i) {
        if (differ(is.curve[i].x() - was.curve[i].x(), dx) || differ(is.curve[i].y(), was.curve[i].y())) {
            return false;
        }
    }

    return true;
}

//! NOTE The staff an item belongs to, from its track; items without a track form a group of their own
static int staffGroupOf(int track)
{
    return track < 0 ? -1 : track / static_cast<int>(VOICES);
}

//! NOTE Whether an item belongs to the notes of its beat: a clef, a signature or a barline stands before them
static bool isOfNotes(ElementType type)
{
    switch (type) {
    case ElementType::CLEF:
    case ElementType::KEYSIG:
    case ElementType::TIMESIG:
    case ElementType::BAR_LINE:
    case ElementType::AMBITUS:
        return false;
    default:
        return true;
    }
}

EngravingPreviewRenderer::MarkedChanges EngravingPreviewRenderer::markedChanges(const std::vector<Item>& before,
                                                                              const std::vector<Item>& after)
{
    MarkedChanges result;
    if (before.empty() && after.empty()) {
        return result;
    }

    //! NOTE Items are paired in order within those of the same type, track and tick. An item which has no
    //! partner exists in one layout only, and counts as changed
    std::vector<std::pair<Item, Item> > pairs;
    //! NOTE An item without a partner in the other layout
    constexpr size_t NO_PAIR = static_cast<size_t>(-1);

    std::vector<size_t> pairOf(before.size(), NO_PAIR);   // of a before item into `pairs`
    std::vector<std::pair<Item, bool> > unmatched;        // second: true if the item exists in `after` only

    size_t i = 0;
    size_t j = 0;
    while (i < before.size() || j < after.size()) {
        if (j >= after.size() || (i < before.size() && kindComesBefore(before[i], after[j]))) {
            unmatched.push_back({ before[i++], false });
        } else if (i >= before.size() || kindComesBefore(after[j], before[i])) {
            unmatched.push_back({ after[j++], true });
        } else {
            pairOf[i] = pairs.size();
            pairs.push_back({ before[i], after[j] });
            ++i;
            ++j;
        }
    }

    //! NOTE An item which differs but is only carried along — the change moved what is to its left on the same staff
    //! and system, in the layout as it is, and it followed by as much — is not marked. The first item of such a run
    //! stays marked, and so do the items of the same beat: a note is shown with its stem
    std::vector<bool> carried(pairs.size(), false);
    {
        std::map<std::pair<int, int>, std::vector<size_t> > groups;
        for (size_t b = 0; b < before.size(); ++b) {
            groups[{ before[b].system, staffGroupOf(before[b].track) }].push_back(b);
        }
        for (auto& [key, group] : groups) {
            UNUSED(key);
            std::stable_sort(group.begin(), group.end(), [&before](size_t a, size_t b) {
                return before[a].box.left() < before[b].box.left();
            });
            for (size_t k = 1; k < group.size(); ++k) {
                const size_t pairIndex = pairOf[group[k]];
                const size_t neighbourIndex = pairOf[group[k - 1]];
                if (pairIndex == NO_PAIR || neighbourIndex == NO_PAIR) {
                    continue;
                }

                const auto& [was, is] = pairs[pairIndex];
                const auto& [neighbourWas, neighbourIs] = pairs[neighbourIndex];
                const double dx = is.box.left() - was.box.left();
                if (!differ(was, is) || !isCarriedAlong(was, is, dx)
                    || differ(neighbourIs.box.left() - neighbourWas.box.left(), dx)) {
                    continue;
                }

                const bool isOfMarkedBeat = was.tick >= 0 && was.tick == neighbourWas.tick && !carried[neighbourIndex]
                                            && isOfNotes(was.type) && isOfNotes(neighbourWas.type);
                carried[pairIndex] = !isOfMarkedBeat;
            }
        }
    }

    for (size_t p = 0; p < pairs.size(); ++p) {
        if (differ(pairs[p].first, pairs[p].second) && !carried[p]) {
            result.pairs.push_back(pairs[p]);
        }
    }

    //! NOTE The staff lines span the whole system, so a change which touches the music marks them too.
    //! They count only when nothing else is marked (an option of the staff lines themselves)
    const bool onlyStaffLinesMarked = std::all_of(unmatched.begin(), unmatched.end(),
                                                  [](const std::pair<Item, bool>& entry) {
        return entry.first.type == engraving::ElementType::STAFF_LINES;
    }) && std::all_of(result.pairs.begin(), result.pairs.end(), [](const std::pair<Item, Item>& pair) {
        return pair.first.type == engraving::ElementType::STAFF_LINES;
    });
    if (!onlyStaffLinesMarked) {
        //! NOTE Lines which became thicker did change themselves
        result.pairs.erase(std::remove_if(result.pairs.begin(), result.pairs.end(),
                                          [](const std::pair<Item, Item>& pair) {
            return pair.first.type == engraving::ElementType::STAFF_LINES
                   && !differ(pair.first.box.height(), pair.second.box.height());
        }), result.pairs.end());
    }

    for (const auto& [item, isAfter] : unmatched) {
        if (onlyStaffLinesMarked || item.type != engraving::ElementType::STAFF_LINES) {
            result.boxes.push_back(item.box);
            if (isAfter) {
                result.afterBoxes.push_back(item.box);
            } else {
                result.removedBoxes.push_back(item.box);
            }
        }
    }

    return result;
}

//---------------------------------------------------------
//   What a distance measures
//---------------------------------------------------------

namespace {
//! NOTE How much a measured distance may differ from the value, in staff spaces
constexpr double MEASURED_WITHIN = 0.03;

//! NOTE A distance which is smaller cannot be drawn
constexpr double SMALLEST_DIMENSION = 0.04;

//! NOTE The least part of a value which counts, between two small items
constexpr double SMALLEST_SCALE = 0.55;

//! NOTE Two items further apart than this across the measured direction are not measured against each other
constexpr double FURTHEST_ACROSS = 3.0;

//! NOTE The number a distance has along one axis, if the value is a distance
std::optional<double> numberOf(const PropertyValue& value, bool isHorizontal)
{
    if (value.type() == P_TYPE::SPATIUM) {
        return value.value<Spatium>().val();
    }
    if (value.type() == P_TYPE::POINT) {
        const muse::PointF point = value.value<muse::PointF>();
        return isHorizontal ? point.x() : point.y();
    }

    return std::nullopt;
}

double startOf(const muse::RectF& box, bool isHorizontal)
{
    return isHorizontal ? box.left() : box.top();
}

double endOf(const muse::RectF& box, bool isHorizontal)
{
    return isHorizontal ? box.right() : box.bottom();
}

//! NOTE The places of an item which a distance can be measured from: its edges (of a staff, its outer lines), where it
//! stands, the ends of a curve
std::vector<double> placesOf(const EngravingPreviewRenderer::Item& item, bool isHorizontal)
{
    double inset = 0.0;
    if (item.type == ElementType::STAFF_LINES && !isHorizontal) {
        //! NOTE The lines are a whole or one and a half staff spaces apart: what is left is the thickness of a line
        inset = 0.5 * std::fmod(item.box.height(), 0.5);
    }

    std::vector<double> places { startOf(item.box, isHorizontal) + inset, endOf(item.box, isHorizontal) - inset };
    if (item.type != ElementType::STAFF_LINES && item.type != ElementType::PAGE) {
        places.push_back(isHorizontal ? item.origin.x() : item.origin.y());
    }
    if (!item.curve.empty()) {
        places.push_back(isHorizontal ? item.curve.front().x() : item.curve.front().y());
        places.push_back(isHorizontal ? item.curve.back().x() : item.curve.back().y());
    }

    return places;
}

struct MeasuredPlace {
    const EngravingPreviewRenderer::Item* item = nullptr;
    double at = 0.0;
    double part = 0.0;      // how far it moves to the right or down, as a part of how much the value grows
};

//! NOTE How far apart two items are across the measured direction; 0 if they are beside each other
double distanceAcross(const muse::RectF& a, const muse::RectF& b, bool isHorizontal)
{
    return std::max({ 0.0, startOf(b, !isHorizontal) - endOf(a, !isHorizontal),
                      startOf(a, !isHorizontal) - endOf(b, !isHorizontal) });
}
}

std::optional<EngravingPreviewRenderer::Dimension>
EngravingPreviewRenderer::dimensionOf(const std::vector<Item>& before, const std::vector<Item>& after,
                                      const PropertyValue& value, const PropertyValue& probe)
{
    //! NOTE Of an offset, how high something stands says more than how far it is shifted sideways
    for (bool isHorizontal : { false, true }) {
        const std::optional<double> number = numberOf(value, isHorizontal);
        const std::optional<double> probed = numberOf(probe, isHorizontal);
        if (!number || !probed || std::abs(*number) < SMALLEST_DIMENSION || !differ(*number, *probed)) {
            continue;
        }
        const double change = *probed - *number;

        std::vector<MeasuredPlace> places;
        std::optional<Dimension> best;
        double bestCost = 1.0;

        const auto take = [&](const MeasuredPlace& from, const MeasuredPlace& to, bool isCentred, double scale,
                              double cost) {
            if (cost < bestCost) {
                bestCost = cost;
                best = Dimension { isHorizontal, from.at, to.at, from.item->box, to.item->box, from.item->type,
                                   to.item->type, isCentred, scale };
            }
        };

        size_t j = 0;
        for (size_t i = 0; i < before.size(); ++i) {
            while (j < after.size() && kindComesBefore(after[j], before[i])) {
                ++j;
            }
            if (j >= after.size() || kindComesBefore(before[i], after[j])) {
                continue;
            }

            const Item& was = before[i];
            const Item& is = after[j++];
            const std::vector<double> placesWas = placesOf(was, isHorizontal);
            const std::vector<double> placesIs = placesOf(is, isHorizontal);
            if (placesWas.size() != placesIs.size()) {
                continue;
            }

            for (size_t p = 0; p < placesWas.size(); ++p) {
                places.push_back({ &was, placesWas[p], (placesIs[p] - placesWas[p]) / change });
            }

            //! NOTE The thickness of the lines of a staff is seen on its first line
            const double thickens = (was.box.top() - is.box.top()) / change;
            if (was.type == ElementType::STAFF_LINES && !isHorizontal && std::abs(thickens - 0.5) < 0.02) {
                take({ &was, was.box.top() }, { &was, was.box.top() + *number }, true, 1.0, 0.0);
            }
        }

        const auto standsBetween = [&](const Item& item, const MeasuredPlace& from, const MeasuredPlace& to) {
            const double low = std::min(from.at, to.at) + MEASURED_WITHIN;
            const double high = std::max(from.at, to.at) - MEASURED_WITHIN;
            return item.type != ElementType::STAFF_LINES && &item != from.item && &item != to.item
                   && startOf(item.box, isHorizontal) > low && endOf(item.box, isHorizontal) < high
                   && distanceAcross(item.box, to.item->box, isHorizontal) <= 0.0;
        };

        //! NOTE The distance from one place to the other is the value, and grows by as much as the value. The place
        //! which moves is the end of it; the one it is measured from stays, or is moved along
        for (const MeasuredPlace& to : places) {
            if (!differ(to.part, 0.0)) {
                continue;
            }
            for (const MeasuredPlace& from : places) {
                //! NOTE Between small notes or signs the value counts less: then the distance grows by less as well
                const double grows = to.part - from.part;
                const double scale = std::abs(grows);
                const double error = std::abs((to.at - from.at) - grows * *number);
                if (scale < SMALLEST_SCALE || scale > 1.02 || error > MEASURED_WITHIN
                    || std::abs(from.part) > std::abs(to.part) + 0.02) {
                    continue;
                }

                //! NOTE Two systems, or a system and its page, are measured by their staves
                const bool isStaff = from.item->type == ElementType::STAFF_LINES;
                const bool isBetweenStaves = isStaff && to.item->type == ElementType::STAFF_LINES;
                const bool isOfPage = from.item->type == ElementType::PAGE || to.item->type == ElementType::PAGE;
                const double across = distanceAcross(from.item->box, to.item->box, isHorizontal);
                if ((from.item->system != to.item->system && !isBetweenStaves && !isOfPage)
                    || (across > FURTHEST_ACROSS && !isStaff)) {
                    continue;
                }

                //! NOTE Of several distances which fit: one of a single item (a thickness, a length), then one from
                //! what does not move, between things which are alike and next to each other; the width of a measure is
                //! measured from barline to barline
                const bool isOwn = from.item == to.item;
                const bool isAlike = from.item->type == to.item->type;
                const bool isMeasure = isAlike && from.item->type == ElementType::BAR_LINE;
                const bool isObstructed = std::any_of(before.begin(), before.end(), [&](const Item& item) {
                    return standsBetween(item, from, to);
                });
                //! NOTE An offset counts from the staff
                const double staffCost = (value.type() == P_TYPE::POINT) == isStaff ? 0.0 : 0.15;
                const double cost = error * 5.0 + across * 0.2 + (isObstructed ? 0.5 : 0.0) + staffCost
                                    + (isOwn ? 0.0 : isAlike ? 0.04 : 0.05) + (differ(from.part, 0.0) ? 0.1 : 0.0)
                                    + (scale < 0.98 ? 0.3 : 0.0) - (isMeasure ? 0.2 : 0.0);
                take(from, to, isOwn && differ(from.part, 0.0), scale < 0.98 ? scale : 1.0, cost);
            }
        }

        if (best) {
            return best;
        }
    }

    return std::nullopt;
}

PropertyValue EngravingPreviewRenderer::valueOf(const MStyle& style, const std::vector<Override>& overrides,
                                                StyleId id)
{
    PropertyValue value = style.styleV(id);
    for (const Override& override : overrides) {
        if (override.id == id) {
            value = override.value;
        }
    }

    return value;
}

//! NOTE How many times larger than its first step a probe is made, one after the other, to have a change which is seen;
//! then to the other side, for a value of which more does nothing
static constexpr double PROBE_REACHES[] = { 1.0, 2.0, 4.0, 8.0, -1.0, -2.0, -4.0, -8.0 };

EngravingPreviewRenderer::Snapshot EngravingPreviewRenderer::snapshot() const
{
    std::vector<Item> pages;
    if (m_showsPage && isLoaded()) {
        const double spatium = m_score->style().spatium();
        for (const Page* page : m_score->pages()) {
            const muse::RectF area = page->ldata()->bbox().adjusted(page->lm(), page->tm(), -page->rm(), -page->bm());
            Item item;
            item.type = ElementType::PAGE;
            item.box = inStaffSpaces(area.translated(page->pos()), pictureRect().topLeft(), spatium);
            item.origin = item.box.topLeft();
            pages.push_back(std::move(item));
        }
    }

    return { items(), std::move(pages), pictureOriginInStaffSpaces(), sizeInStaffSpaces(),
             picture(COMPARED_PIXELS_PER_STAFF_SPACE) };
}

EngravingPreviewRenderer::Effect EngravingPreviewRenderer::effectOf(const MStyle& style,
                                                                    const std::vector<Override>& overrides, StyleId id,
                                                                    const PropertyValue& probe, double systemWidthSp)
{
    layout(style, overrides, systemWidthSp, id);
    const Snapshot before = snapshot();

    std::vector<Override> probed = overrides;
    probed.push_back({ id, probe });
    layout(style, probed, systemWidthSp, id);
    Snapshot after = snapshot();

    //! NOTE The picture is the one of the real values
    layout(style, overrides, systemWidthSp, id);

    return effectBetween(before, std::move(after), id, valueOf(style, overrides, id), probe);
}

EngravingPreviewRenderer::Effect EngravingPreviewRenderer::clearEffectOf(const MStyle& style,
                                                                         const std::vector<Override>& overrides,
                                                                         StyleId id, const ProbeRange& range,
                                                                         double systemWidthSp,
                                                                         std::optional<PropertyValue>& probe)
{
    probe.reset();

    layout(style, overrides, systemWidthSp, id);
    const Snapshot before = snapshot();
    const PropertyValue current = valueOf(style, overrides, id);

    Effect result;
    std::optional<Dimension> dimension;
    std::optional<PropertyValue> tried;
    const bool isDistance = current.type() == P_TYPE::SPATIUM || current.type() == P_TYPE::POINT;
    const double clearShift = m_showsPage ? CLEAR_SHIFT_ON_PAGE : CLEAR_SHIFT;
    for (double reach : PROBE_REACHES) {
        if (reach < 0.0 && !result.isEmpty()) {
            break;
        }

        const std::optional<PropertyValue> next
            = probeOf(style, overrides, id, range.maximum, range.minimum, range.step, range.axis,
                      isDistance ? reach * clearShift / CLEAR_SHIFT : reach);
        if (!next) {
            break;
        }
        if (next == tried || next == current) {
            continue;
        }
        //! NOTE What is seen already is not made more than three times as large: a thin line stays a line
        const std::optional<double> number = numberOf(current, false);
        const std::optional<double> nextNumber = numberOf(*next, false);
        if (!result.isEmpty() && number && nextNumber && differ(*number, 0.0)
            && std::abs(*nextNumber) > 3.0 * std::abs(*number)) {
            break;
        }
        tried = next;

        std::vector<Override> probed = overrides;
        probed.push_back({ id, *next });
        layout(style, probed, systemWidthSp, id);
        Effect effect = effectBetween(before, snapshot(), id, current, *next);

        //! NOTE The smallest step says best what the value measures: a larger one can meet another limit
        if (!dimension) {
            dimension = effect.dimension;
        }

        const bool isBetter = !probe || (result.isEmpty() && !effect.isEmpty())
                              || effect.shift > result.shift + SAME_WITHIN;
        if (isBetter) {
            result = std::move(effect);
            probe = next;
        }

        const bool isOnlyPainted = !result.isEmpty() && result.shift <= 0.0;
        if (isOnlyPainted || result.shift >= clearShift) {
            break;
        }
    }

    layout(style, overrides, systemWidthSp, id);

    result.dimension = dimension;
    if (dimension && result.hasHandle) {
        //! NOTE The handle is the end of the measured distance: it goes where the pointer goes
        const muse::PointF axis = dimension->isHorizontal ? muse::PointF(1.0, 0.0) : muse::PointF(0.0, 1.0);
        const muse::PointF centre = dimension->toBox.center();
        const double number = numberOf(current, dimension->isHorizontal).value_or(1.0);
        result.anchor = dimension->isHorizontal ? muse::PointF(dimension->to, centre.y())
                        : muse::PointF(centre.x(), dimension->to);
        result.direction = axis * ((dimension->to > dimension->from) == (number > 0.0) ? 1.0 : -1.0);
        result.staffSpacesPerUnit = dimension->isCentred ? 0.5 : dimension->scale;
    }

    return result;
}

EngravingPreviewRenderer::Effect EngravingPreviewRenderer::effectBetween(const Snapshot& snapshotBefore,
                                                                         Snapshot snapshotAfter, StyleId id,
                                                                         const PropertyValue& current,
                                                                         const PropertyValue& probe) const
{
    const std::vector<Item>& before = snapshotBefore.items;
    std::vector<Item>& after = snapshotAfter.items;

    //! NOTE The top or left edge of the picture may move with the probe: the origins of the two item
    //! lists differ then, and everything would seem to have moved. The items of the probed layout are
    //! brought into the frame of the layout as it is before they are compared
    const muse::PointF frameShift = snapshotAfter.originSp - snapshotBefore.originSp;
    for (Item& item : after) {
        item.box.translate(frameShift);
        item.origin += frameShift;
        for (muse::PointF& point : item.curve) {
            point += frameShift;
        }
    }

    Effect effect;
    effect.probeFrameShift = frameShift;
    effect.probedSize = snapshotAfter.size;
    if (snapshotBefore.pages.empty()) {
        effect.dimension = dimensionOf(before, after, current, probe);
    } else {
        std::vector<Item> beforeOnPage = before;
        std::vector<Item> afterOnPage = after;
        beforeOnPage.insert(beforeOnPage.end(), snapshotBefore.pages.begin(), snapshotBefore.pages.end());
        afterOnPage.insert(afterOnPage.end(), snapshotAfter.pages.begin(), snapshotAfter.pages.end());
        std::stable_sort(beforeOnPage.begin(), beforeOnPage.end(), comesBefore);
        std::stable_sort(afterOnPage.begin(), afterOnPage.end(), comesBefore);
        effect.dimension = dimensionOf(beforeOnPage, afterOnPage, current, probe);
    }
    std::optional<EdgeShift> largest;

    const MarkedChanges marked = markedChanges(before, after);
    for (const muse::RectF& box : marked.boxes) {
        effect.changed.push_back(box);
    }
    for (const muse::RectF& box : marked.afterBoxes) {
        effect.afterChanged.push_back(box);
    }
    for (const muse::RectF& box : marked.removedBoxes) {
        effect.removed.push_back(box);
    }
    for (const std::pair<Item, Item>& pair : marked.pairs) {
        noteChange(pair.first, pair.second, effect, largest);
    }

    //! NOTE A value which only the painting uses (a line of dashes, a thickness, a page header/footer) moves no box:
    //! it is the picture which differs. On whole-page previews, header/footer options also paint ephemeral texts
    //! outside Page::scanElements(), so check differing top/bottom margin pixels even when content shifted
    const bool isHeaderFooter = m_showsPage && (id == Sid::showHeader || id == Sid::headerFirstPage
                                                || id == Sid::headerOddEven || id == Sid::oddHeaderL
                                                || id == Sid::oddHeaderC || id == Sid::oddHeaderR
                                                || id == Sid::evenHeaderL || id == Sid::evenHeaderC
                                                || id == Sid::evenHeaderR || id == Sid::showFooter
                                                || id == Sid::footerFirstPage || id == Sid::footerOddEven
                                                || id == Sid::oddFooterL || id == Sid::oddFooterC
                                                || id == Sid::oddFooterR || id == Sid::evenFooterL
                                                || id == Sid::evenFooterC || id == Sid::evenFooterR);
    if (effect.changed.empty() || isHeaderFooter) {
        const std::vector<muse::RectF> diffBoxes = differingParts(snapshotBefore.picture, snapshotAfter.picture);
        if (effect.changed.empty()) {
            for (const muse::RectF& box : diffBoxes) {
                effect.changed.push_back(box);
                effect.afterChanged.push_back(box);
            }
        } else {
            //! NOTE Keep header/footer pixel clusters that do not overlap already-marked page items
            for (const muse::RectF& box : diffBoxes) {
                const bool overlapsExisting = std::any_of(effect.changed.begin(), effect.changed.end(),
                                                          [&box](const muse::RectF& existing) {
                    return existing.intersects(box);
                });
                if (!overlapsExisting) {
                    effect.changed.push_back(box);
                    effect.afterChanged.push_back(box);
                }
            }
        }
    }

    effect.shift = largest ? std::abs(largest->shift) : 0.0;

    const std::optional<double> valueChange = differenceOf(current, probe);
    if (largest && valueChange && differ(*valueChange, 0.0)) {
        effect.hasHandle = true;
        effect.anchor = largest->anchor;
        effect.staffSpacesPerUnit = std::abs(largest->shift / *valueChange);

        const double towards = (largest->shift > 0.0) == (*valueChange > 0.0) ? 1.0 : -1.0;
        effect.direction = largest->axis * towards;
    }

    return effect;
}

//! NOTE How much of a value is changed to see what it does, in the units of the value
static constexpr double PROBE_AMOUNT = 0.25;

//! NOTE A plain number (a ratio, a factor) is changed by this part of itself when that is more: a ratio of 30 which
//! changes by 0.25 changes nothing that can be seen
static constexpr double PROBE_PART_OF_A_NUMBER = 0.5;

std::optional<PropertyValue> EngravingPreviewRenderer::probeOf(const MStyle& style,
                                                               const std::vector<Override>& overrides,
                                                               StyleId id, double maximum, double minimum,
                                                               double step, const QString& axis, double reach)
{
    const PropertyValue current = valueOf(style, overrides, id);
    const double lo = std::min(minimum, maximum);
    const double hi = std::max(minimum, maximum);

    const auto stepBounded = [lo, hi, step](double value, double amount) {
        if (amount < 0.0) {
            return std::max(std::min(value, lo), value + amount);
        }

        const double upRoom = hi - value;
        const double downRoom = value - lo;
        if (amount <= upRoom + 1e-9) {
            return value + amount;
        }
        if (amount <= downRoom + 1e-9) {
            return value - amount;
        }
        if (upRoom >= downRoom && upRoom > 1e-6) {
            return value + std::min(upRoom, std::max(upRoom * 0.5, step > 0.0 ? step : 0.0));
        }
        if (downRoom > 1e-6) {
            return value - std::min(downRoom, std::max(downRoom * 0.5, step > 0.0 ? step : 0.0));
        }
        return value;
    };

    switch (MStyle::valueType(id)) {
    case P_TYPE::BOOL:
        return PropertyValue(!current.toBool());
    case P_TYPE::INT: {
        const double delta = (step >= 1.0 ? std::round(step) : 1.0) * reach;
        return PropertyValue(static_cast<int>(std::lround(stepBounded(current.toInt(), delta))));
    }
    case P_TYPE::REAL: {
        const double value = current.toReal();
        const double amount = std::max(PROBE_AMOUNT, std::abs(value) * PROBE_PART_OF_A_NUMBER) * reach;
        return PropertyValue(stepBounded(value, amount));
    }
    case P_TYPE::SPATIUM: {
        const double value = current.value<Spatium>().val();
        const double amount = (step >= 1.0 ? std::max(step, std::abs(value) * 0.25) : PROBE_AMOUNT) * reach;
        return PropertyValue(Spatium(stepBounded(value, amount)));
    }
    case P_TYPE::POINT: {
        const double amount = PROBE_AMOUNT * reach;
        const muse::PointF point = current.value<muse::PointF>();
        const auto stepY = [&stepBounded, lo, amount](double y) {
            if (y < 0.0 && y - amount >= lo - 1e-9) {
                return y - amount;
            }
            return stepBounded(y, amount);
        };
        if (axis == QLatin1String("x")) {
            return PropertyValue(muse::PointF(stepBounded(point.x(), amount), point.y()));
        }
        if (axis == QLatin1String("y")) {
            return PropertyValue(muse::PointF(point.x(), stepY(point.y())));
        }
        return PropertyValue(muse::PointF(stepBounded(point.x(), amount), stepY(point.y())));
    }
    case P_TYPE::SCALE: {
        const double amount = PROBE_AMOUNT * reach;
        const ScaleF scale = current.value<ScaleF>();
        return PropertyValue(ScaleF(stepBounded(scale.width(), amount),
                                    stepBounded(scale.height(), amount)));
    }
    case P_TYPE::TEXT_STYLE: {
        const std::vector<TextStyleType>& styles = allTextStyles();
        if (styles.size() < 2) {
            return std::nullopt;
        }
        const TextStyleType currentStyle = current.value<TextStyleType>();
        const auto it = std::find(styles.begin(), styles.end(), currentStyle);
        const size_t next = it == styles.end() ? 0 : (static_cast<size_t>(it - styles.begin()) + 1) % styles.size();
        return PropertyValue(styles[next]);
    }
    default:
        return std::nullopt;
    }
}

std::optional<PropertyValue> EngravingPreviewRenderer::valueBetween(const PropertyValue& from, const PropertyValue& to,
                                                                    double part)
{
    if (from.type() != to.type()) {
        return std::nullopt;
    }

    const auto between = [part](double a, double b) {
        return a + (b - a) * part;
    };

    switch (from.type()) {
    case P_TYPE::REAL:
        return PropertyValue(between(from.toReal(), to.toReal()));
    case P_TYPE::SPATIUM:
        return PropertyValue(Spatium(between(from.value<Spatium>().val(), to.value<Spatium>().val())));
    case P_TYPE::POINT: {
        const muse::PointF a = from.value<muse::PointF>();
        const muse::PointF b = to.value<muse::PointF>();
        return PropertyValue(muse::PointF(between(a.x(), b.x()), between(a.y(), b.y())));
    }
    case P_TYPE::SCALE: {
        const ScaleF a = from.value<ScaleF>();
        const ScaleF b = to.value<ScaleF>();
        return PropertyValue(ScaleF(between(a.width(), b.width()), between(a.height(), b.height())));
    }
    default:
        return std::nullopt;
    }
}
