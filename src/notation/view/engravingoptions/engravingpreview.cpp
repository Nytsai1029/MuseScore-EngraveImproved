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
#include "engravingpreview.h"

#include <algorithm>
#include <cmath>

#include <QHoverEvent>
#include <QKeyEvent>
#include <QList>
#include <QMouseEvent>
#include <QPainter>
#include <QPointer>
#include <QQuickWindow>
#include <QTimer>

#include "draw/painter.h"
#include "engraving/dom/score.h"
#include "engraving/style/style.h"

#include "notation/inotation.h"
#include "notation/inotationelements.h"
#include "notation/inotationstyle.h"

#include "../styledialog/styleuivalue.h"
#include "previewoverlay.h"

#include "log.h"

using namespace mu::notation;
using namespace mu::engraving;

//! NOTE The staff space of a picture at the zoom 1.0, in pixels: a staff is as tall as two lines of text
static constexpr double BASE_STAFF_SPACE = 7.0;

//! NOTE The room a picture leaves for a dimension and its text, in staff spaces: above and below for one which measures
//! sideways, left and right for one which measures up and down
static constexpr double DIMENSION_ROOM_ABOVE = 1.75;
static constexpr double DIMENSION_ROOM_BESIDE = 2.5;

//! NOTE How many values a demonstration passes through
static constexpr int DEMO_STEPS = 14;

//! NOTE The hairline around each page of a picture of the pages
static const QColor PAGE_EDGE_COLOR(0, 0, 0, 56);

//! NOTE Warm coral tint for pixels removed or masked out by a probed option
static const QColor REMOVED_GHOST_COLOR(0xD9, 0x53, 0x4F);

namespace mu::notation {
//! NOTE A dialog page has many pictures, and a change of the style makes all of them out of date at once.
//! They are made again one by one, each in a turn of the event loop of its own, so that the interface
//! stays alive while they are
class EngravingPreviewQueue : public QObject
{
public:
    static EngravingPreviewQueue* instance()
    {
        //! NOTE A child of the application: its timer is gone when the application is, not after it
        static EngravingPreviewQueue* queue = new EngravingPreviewQueue(qApp);
        return queue;
    }

    void add(EngravingPreview* preview)
    {
        if (!m_previews.contains(preview)) {
            m_previews.append(preview);
        }

        if (!m_timer.isActive()) {
            m_timer.start();
        }
    }

private:
    explicit EngravingPreviewQueue(QObject* parent)
        : QObject(parent)
    {
        m_timer.setInterval(0);
        m_timer.setSingleShot(true);

        connect(&m_timer, &QTimer::timeout, this, [this]() {
            while (!m_previews.isEmpty()) {
                const QPointer<EngravingPreview> preview = m_previews.takeFirst();
                if (preview) {
                    preview->render();
                    break;
                }
            }

            if (!m_previews.isEmpty()) {
                m_timer.start();
            }
        });
    }

    QList<QPointer<EngravingPreview> > m_previews;
    QTimer m_timer;
};
}

EngravingPreview::EngravingPreview(QQuickItem* parent)
    : QQuickPaintedItem(parent), muse::Injectable(muse::iocCtxForQmlObject(this))
{
    setAcceptHoverEvents(true);
    setAcceptedMouseButtons(Qt::LeftButton);

    connect(this, &EngravingPreview::effectChanged, this, &EngravingPreview::changeBoxChanged);
}

EngravingPreview::~EngravingPreview() = default;

QString EngravingPreview::music() const
{
    return m_music;
}

void EngravingPreview::setMusic(const QString& music)
{
    if (m_music == music) {
        return;
    }

    cancelDrag();
    m_music = music;
    m_isMusicLoaded = false;
    emit musicChanged();

    invalidateLayout();
}

QVariantMap EngravingPreview::overrides() const
{
    return m_overrides;
}

void EngravingPreview::setOverrides(const QVariantMap& overrides)
{
    if (m_overrides == overrides) {
        return;
    }

    m_overrides = overrides;
    emit overridesChanged();

    invalidateLayout();
}

QVariantMap EngravingPreview::sessionOverrides() const
{
    return m_sessionOverrides;
}

void EngravingPreview::setSessionOverrides(const QVariantMap& overrides)
{
    if (m_sessionOverrides == overrides) {
        return;
    }

    m_sessionOverrides = overrides;
    emit sessionOverridesChanged();

    invalidateLayout();
}

double EngravingPreview::systemWidth() const
{
    return m_systemWidth;
}

void EngravingPreview::setSystemWidth(double widthSp)
{
    if (qFuzzyCompare(m_systemWidth, widthSp)) {
        return;
    }

    m_systemWidth = widthSp;
    emit systemWidthChanged();

    invalidateLayout();
}

bool EngravingPreview::showsPage() const
{
    return m_showsPage;
}

void EngravingPreview::setShowsPage(bool showsPage)
{
    if (m_showsPage == showsPage) {
        return;
    }

    m_showsPage = showsPage;
    emit showsPageChanged();

    invalidateLayout();
}

double EngravingPreview::zoom() const
{
    return m_zoom;
}

void EngravingPreview::setZoom(double zoom)
{
    if (zoom <= 0.0 || qFuzzyCompare(m_zoom, zoom)) {
        return;
    }

    m_zoom = zoom;
    emit zoomChanged();

    invalidatePaint();
}

QSizeF EngravingPreview::naturalSize() const
{
    return m_naturalSize;
}

QSizeF EngravingPreview::naturalPageSize() const
{
    return m_naturalPageSize;
}

QSizeF EngravingPreview::contentSize() const
{
    return m_contentSize;
}

bool EngravingPreview::isValid() const
{
    return !m_image.isNull();
}

QString EngravingPreview::error() const
{
    return m_error;
}

QString EngravingPreview::activeSid() const
{
    return m_activeSid;
}

void EngravingPreview::setActiveSid(const QString& sid)
{
    if (m_activeSid == sid) {
        return;
    }

    cancelDrag();
    m_activeSid = sid;
    m_activeStyleId = MStyle::styleIdx(String::fromQString(sid));
    invalidateActiveEffect();
    emit activeSidChanged();
    emit effectChanged();
}

QString EngravingPreview::activeAxis() const
{
    return m_activeAxis;
}

void EngravingPreview::setActiveAxis(const QString& axis)
{
    if (m_activeAxis == axis) {
        return;
    }

    cancelDrag();
    m_activeAxis = axis;
    invalidateActiveEffect();
    emit activeAxisChanged();
    emit effectChanged();
}

QVariant EngravingPreview::probeValue() const
{
    return m_probeValue;
}

void EngravingPreview::setProbeValue(const QVariant& value)
{
    if (m_probeValue == value) {
        return;
    }

    m_probeValue = value;
    emit probeValueChanged();

    invalidateLayout();
}

bool EngravingPreview::isDraggable() const
{
    return m_isDraggable;
}

void EngravingPreview::setIsDraggable(bool draggable)
{
    if (m_isDraggable == draggable) {
        return;
    }

    const bool hadHandle = hasHandle();
    if (!draggable) {
        cancelDrag();
    }
    m_isDraggable = draggable;
    emit isDraggableChanged();
    if (hasHandle() != hadHandle) {
        emit effectChanged();
    }

    update();
}

bool EngravingPreview::showsHandles() const
{
    return m_showsHandles;
}

void EngravingPreview::setShowsHandles(bool shows)
{
    if (m_showsHandles == shows) {
        return;
    }

    if (!shows) {
        cancelDrag();
    }
    m_showsHandles = shows;
    emit showsHandlesChanged();

    if (m_showsHandles && m_probedGhost.isNull() && m_removedGhost.isNull() && hasEffect()) {
        invalidatePaint();
    } else {
        update();
    }
}

bool EngravingPreview::showsControlPoints() const
{
    return m_showsControlPoints;
}

void EngravingPreview::setShowsControlPoints(bool shows)
{
    if (m_showsControlPoints == shows) {
        return;
    }

    m_showsControlPoints = shows;
    emit showsControlPointsChanged();

    invalidatePaint();
}

double EngravingPreview::demo() const
{
    return m_demo;
}

void EngravingPreview::setDemo(double position)
{
    position = hasEffect() && !isDragging() ? std::clamp(position, 0.0, 1.0) : 0.0;
    if (qFuzzyIsNull(m_demo - position)) {
        return;
    }

    m_demo = position;
    if (qFuzzyIsNull(m_demo)) {
        endDemo();
    }

    emit demoChanged();
    emit shownValueChanged();
    update();
}

bool EngravingPreview::showsDimension() const
{
    return m_showsDimension;
}

void EngravingPreview::setShowsDimension(bool shows)
{
    if (m_showsDimension == shows) {
        return;
    }

    m_showsDimension = shows;
    emit showsDimensionChanged();

    invalidateLayout();
}

QString EngravingPreview::dimensionText() const
{
    return m_dimensionText;
}

void EngravingPreview::setDimensionText(const QString& text)
{
    if (m_dimensionText == text) {
        return;
    }

    m_dimensionText = text;
    emit dimensionTextChanged();

    if (!shownValue().isValid()) {
        replaceDimension();
    }

    update();
}

QFont EngravingPreview::dimensionFont() const
{
    return m_dimensionFont;
}

void EngravingPreview::setDimensionFont(const QFont& font)
{
    if (m_dimensionFont == font) {
        return;
    }

    m_dimensionFont = font;
    m_placedDimension.reset();
    emit dimensionFontChanged();

    update();
}

bool EngravingPreview::hasDimension() const
{
    return m_showsDimension && m_effect.dimension.has_value();
}

bool EngravingPreview::isDimensionHorizontal() const
{
    return hasDimension() && m_effect.dimension->isHorizontal;
}

QVariant EngravingPreview::shownValue() const
{
    if (isDragging()) {
        return m_dragValue;
    }

    if (qFuzzyIsNull(m_demo) || !demoPassesThroughValues()) {
        return QVariant();
    }

    const std::optional<PropertyValue> value = demoValueAt(m_demo);
    return value ? styleValueToUi(m_activeStyleId, *value) : QVariant();
}

bool EngravingPreview::showingDefault() const
{
    return m_showingDefault;
}

void EngravingPreview::setShowingDefault(bool showing)
{
    if (m_showingDefault == showing) {
        return;
    }

    m_showingDefault = showing;
    emit showingDefaultChanged();

    if (m_showingDefault && m_defaultImage.isNull() && m_activeStyleId != StyleId::NOSTYLE) {
        invalidatePaint();
    } else {
        update();
    }
}

QColor EngravingPreview::accentColor() const
{
    return m_accentColor;
}

void EngravingPreview::setAccentColor(const QColor& color)
{
    if (m_accentColor == color) {
        return;
    }

    m_accentColor = color;
    emit accentColorChanged();

    if (m_showsHandles && hasEffect()) {
        invalidatePaint();
    } else {
        update();
    }
}

bool EngravingPreview::hasEffect() const
{
    return !m_effect.isEmpty();
}

bool EngravingPreview::hasHandle() const
{
    return m_isDraggable && !m_activeSid.isEmpty() && m_effect.hasHandle;
}

QVariant EngravingPreview::activeProbeValue() const
{
    if (!m_activeProbe.has_value() || m_activeStyleId == StyleId::NOSTYLE) {
        return QVariant();
    }

    return styleValueToUi(m_activeStyleId, *m_activeProbe);
}

QRectF EngravingPreview::changeBox() const
{
    //! NOTE The measured distance and its text say more than all which the change carries along
    if (m_placedDimension && !isDragging()) {
        const PreviewOverlay::Dimension& dimension = *m_placedDimension;
        const QPointF from = dimension.isHorizontal ? QPointF(dimension.from, dimension.across)
                             : QPointF(dimension.across, dimension.from);
        const QPointF to = dimension.isHorizontal ? QPointF(dimension.to, dimension.across)
                           : QPointF(dimension.across, dimension.to);
        const QSizeF textSize = PreviewOverlay::dimensionTextSize(m_dimensionText, m_dimensionFont);
        const QRectF text(dimension.textCentre - QPointF(textSize.width(), textSize.height()) / 2.0, textSize);
        return QRectF(from, to).normalized().united(text).translated(pictureRect().topLeft());
    }

    const double pixels = pixelsPerStaffSpace();
    return QRectF(toItem(m_changeBox.topLeft()), QSizeF(m_changeBox.width() * pixels, m_changeBox.height() * pixels));
}

double EngravingPreview::changeDetail() const
{
    if (m_effect.shift > 0.0) {
        return m_effect.shift;
    }

    double detail = 0.0;
    for (const muse::RectF& box : m_effect.changed) {
        const double size = std::min(box.width(), box.height());
        detail = detail > 0.0 ? std::min(detail, size) : size;
    }

    return detail;
}

bool EngravingPreview::isDragging() const
{
    return m_handle.isDragging();
}

QVariant EngravingPreview::dragValue() const
{
    return m_dragValue;
}

double EngravingPreview::dragMinimum() const
{
    return m_dragMinimum;
}

void EngravingPreview::setDragMinimum(double minimum)
{
    if (qFuzzyCompare(m_dragMinimum, minimum)) {
        return;
    }

    m_dragMinimum = minimum;
    emit dragRangeChanged();

    invalidateLayout();
}

double EngravingPreview::dragMaximum() const
{
    return m_dragMaximum;
}

void EngravingPreview::setDragMaximum(double maximum)
{
    if (qFuzzyCompare(m_dragMaximum, maximum)) {
        return;
    }

    m_dragMaximum = maximum;
    emit dragRangeChanged();

    invalidateLayout();
}

double EngravingPreview::dragStep() const
{
    return m_dragStep;
}

void EngravingPreview::setDragStep(double step)
{
    if (qFuzzyCompare(m_dragStep, step)) {
        return;
    }

    const bool affectsProbe = (m_dragStep >= 1.0) != (step >= 1.0) || step >= 1.0;
    m_dragStep = step;
    emit dragRangeChanged();

    if (affectsProbe) {
        invalidateLayout();
    }
}

double EngravingPreview::clampPixelsPerUnit(double naturalPixelsPerUnit, double pixelsPerStaffSpace, double step)
{
    const double safeStep = step > 0.0 ? step : 0.01;
    const double safePixels = pixelsPerStaffSpace > 0.0 ? pixelsPerStaffSpace : BASE_STAFF_SPACE;

    //! NOTE Keep physical 1:1 tracking for ordinary distances, while preventing tiny effects (ratios, thin lines)
    //! from jumping wildly and quantized layout jumps from feeling sluggish
    const double minPixelsPerUnit = safeStep >= 0.25 ? (6.0 / safeStep) : std::max(8.0, 0.4 / safeStep);
    const double maxPixelsPerUnit = safeStep >= 0.25
                                    ? (28.0 / safeStep)
                                    : std::max(minPixelsPerUnit,
                                               std::min(28.0 / safeStep, std::max(80.0, 4.0 * safePixels)));

    return std::clamp(naturalPixelsPerUnit, minPixelsPerUnit, maxPixelsPerUnit);
}

void EngravingPreview::componentComplete()
{
    QQuickPaintedItem::componentComplete();

    globalContext()->currentNotationChanged().onNotify(this, [this]() {
        listenStyle();
        invalidateLayout();
    });

    listenStyle();
    invalidateLayout();
}

void EngravingPreview::listenStyle()
{
    const INotationPtr notation = globalContext()->currentNotation();
    const INotationStylePtr style = notation ? notation->style() : nullptr;
    if (style == m_style) {
        return;
    }

    //! NOTE The style of a score which is no longer the current one is not followed any more
    if (m_style) {
        m_style->styleChanged().resetOnNotify(this);
    }

    m_style = style;

    if (m_style) {
        m_style->styleChanged().onNotify(this, [this]() {
            invalidateLayout();
        });
    }
}

void EngravingPreview::itemChange(ItemChange change, const ItemChangeData& value)
{
    QQuickPaintedItem::itemChange(change, value);

    //! NOTE On another screen the pixels may be twice as many: a new picture of the same layout
    if (change == ItemDevicePixelRatioHasChanged || (change == ItemSceneChange && value.window)) {
        invalidatePaint();
    }

    //! NOTE A picture which is not shown is not made; it is made when it is shown, if it is out of date
    const bool isShown = (change == ItemVisibleHasChanged && value.boolValue)
                         || (change == ItemSceneChange && value.window);
    if (isShown && (m_needsLayout || m_needsPaint)) {
        enqueue();
    }
}

void EngravingPreview::geometryChange(const QRectF& newGeometry, const QRectF& oldGeometry)
{
    QQuickPaintedItem::geometryChange(newGeometry, oldGeometry);

    if (newGeometry.size() != oldGeometry.size()) {
        replaceDimension();
    }
}

void EngravingPreview::invalidateLayout()
{
    m_needsLayout = true;
    m_needsPaint = true;

    enqueue();
}

void EngravingPreview::invalidateActiveEffect()
{
    // QML can read the previous layout's result before the next queued render.
    clearEffect();
    clearComparisonPictures();

    if (m_isHandleHovered) {
        m_isHandleHovered = false;
        unsetCursor();
    }

    invalidateLayout();
    update();
}

void EngravingPreview::invalidatePaint()
{
    m_needsPaint = true;

    enqueue();
}

void EngravingPreview::enqueue()
{
    if (isComponentComplete() && isVisible() && window()) {
        EngravingPreviewQueue::instance()->add(this);
    }
}

//---------------------------------------------------------
//   Making the picture
//---------------------------------------------------------

//! NOTE The values the picture sets: buffered session edits, then those of the page, and the one which is dragged
std::vector<EngravingPreviewRenderer::Override> EngravingPreview::currentOverrides() const
{
    QVariantMap values = m_sessionOverrides;
    for (auto it = m_overrides.constBegin(); it != m_overrides.constEnd(); ++it) {
        values.insert(it.key(), it.value());
    }
    if (isDragging() && !m_dragActiveSid.isEmpty()) {
        values.insert(m_dragActiveSid, m_dragValue);
    }

    std::vector<EngravingPreviewRenderer::Override> overrides;
    for (auto it = values.constBegin(); it != values.constEnd(); ++it) {
        const StyleId id = MStyle::styleIdx(String::fromQString(it.key()));
        if (id == StyleId::NOSTYLE) {
            LOGE() << "no style value with the name: " << it.key() << ", music: " << m_music;
            continue;
        }

        overrides.push_back({ id, styleValueFromUi(id, it.value()) });
    }

    return overrides;
}

void EngravingPreview::layoutMusic(const MStyle& style)
{
    const StyleId keptId = isDragging() ? m_dragStyleId : m_activeStyleId;
    m_renderer->layout(style, currentOverrides(), m_systemWidth, keptId);
}

void EngravingPreview::clearEffect()
{
    m_effect = {};
    m_activeProbe.reset();
    m_changeBox = muse::RectF();
    m_placedDimension.reset();
}

void EngravingPreview::clearComparisonPictures()
{
    m_demoFrames.clear();
    m_placedDimension.reset();
    m_defaultImage = QImage();
    m_defaultFrameShift = muse::PointF();
    m_probedGhost = {};
    m_removedGhost = {};
}

//! NOTE Lays the music out, and finds what `activeSid` does to it. The layout is left as the real values have it
void EngravingPreview::updateEffect(const MStyle& style)
{
    const StyleId id = m_activeStyleId;
    if (id == StyleId::NOSTYLE) {
        LOGE() << "no style value with the name: " << m_activeSid;
    }

    //! NOTE While the handle is dragged the picture is laid out once, with the value under the pointer; the
    //! effect found when it was pressed stands (the handle is drawn where the value takes it). The full
    //! effect is found again when the drag ends
    if (isDragging()) {
        layoutMusic(style);
        return;
    }

    std::optional<PropertyValue> probe;
    if (id != StyleId::NOSTYLE && m_probeValue.isValid()) {
        //! NOTE The option is a choice: what it is shown with is the next choice, not an automatic step
        probe = styleValueFromUi(id, m_probeValue);
    }

    if (probe && probe->type() != MStyle::valueType(id)) {
        LOGE() << "Unexpected preview probe type for " << m_activeSid << ": " << static_cast<int>(probe->type())
               << ", expected " << static_cast<int>(MStyle::valueType(id));
        probe.reset();
    }

    if (probe) {
        m_effect = m_renderer->effectOf(style, currentOverrides(), id, *probe, m_systemWidth);
    } else if (id != StyleId::NOSTYLE) {
        const EngravingPreviewRenderer::ProbeRange range { m_dragMaximum, m_dragMinimum, m_dragStep, m_activeAxis };
        m_effect = m_renderer->clearEffectOf(style, currentOverrides(), id, range, m_systemWidth, probe);
    }

    if (!probe) {
        layoutMusic(style);
        return;
    }

    m_activeProbe = m_effect.isEmpty() ? std::nullopt : probe;

    m_changeBox = muse::RectF();
    for (const muse::RectF& box : m_effect.changed) {
        m_changeBox.unite(box);
    }
}

void EngravingPreview::render()
{
    if (!m_needsLayout && !m_needsPaint) {
        return;
    }

    if (!qFuzzyIsNull(m_demo)) {
        m_demo = 0.0;
        endDemo();
        emit demoChanged();
        emit shownValueChanged();
        emit demoInterrupted();
    }

    const bool dragging = isDragging();
    const bool wasValid = isValid();
    const bool hadEffect = hasEffect();
    const bool hadHandle = hasHandle();
    const QVariant oldProbeValue = activeProbeValue();
    const muse::RectF oldChangeBox = m_changeBox;
    const QSizeF oldContentSize = m_contentSize;
    const QSizeF oldNaturalSize = m_naturalSize;
    const QSizeF oldNaturalPageSize = m_naturalPageSize;
    const QString oldError = m_error;

    if (m_needsLayout) {
        m_needsLayout = false;

        m_image = QImage();
        if (!dragging) {
            m_extraBounds = QMarginsF();
            m_contentSize = QSizeF();
            m_naturalSize = QSizeF();
            m_naturalPageSize = QSizeF();
            m_pages.clear();
            clearEffect();
            m_curves.clear();
        }
        m_error.clear();

        const INotationPtr notation = globalContext()->currentNotation();
        if (notation && !m_music.isEmpty()) {
            if (!m_renderer) {
                m_renderer = std::make_unique<EngravingPreviewRenderer>(iocContext());
            }

            if (!m_isMusicLoaded) {
                m_isMusicLoaded = bool(m_renderer->setMusic(m_music));
            }

            if (!m_isMusicLoaded) {
                m_error = m_renderer->error();
            } else {
                m_renderer->setShowsPage(m_showsPage);
                const MStyle& style = notation->elements()->msScore()->style();
                if (m_activeSid.isEmpty()) {
                    layoutMusic(style);
                } else {
                    updateEffect(style);
                }

                //! NOTE Keep natural/page sizes frozen during a drag so the pane does not re-zoom or jump
                if (!dragging) {
                    m_frame = muse::RectF(muse::PointF(), m_renderer->sizeInStaffSpaces());
                    if (hasEffect() && !m_showsPage) {
                        m_frame.unite(muse::RectF(m_effect.probeFrameShift, m_effect.probedSize));
                    }
                    if (hasDimension() && !m_showsPage) {
                        const double x = isDimensionHorizontal() ? 0.0 : DIMENSION_ROOM_BESIDE;
                        const double y = isDimensionHorizontal() ? DIMENSION_ROOM_ABOVE : 0.0;
                        m_frame.adjust(-x, -y, x, y);
                    }
                    m_naturalSize = QSizeF(m_frame.width() * BASE_STAFF_SPACE, m_frame.height() * BASE_STAFF_SPACE);

                    m_pages = m_renderer->pagesInStaffSpaces();
                    if (!m_pages.empty()) {
                        m_naturalPageSize = QSizeF(m_pages.front().width() * BASE_STAFF_SPACE,
                                                   m_pages.front().height() * BASE_STAFF_SPACE);
                    }
                }
            }
        }
    }

    if (m_needsPaint) {
        m_needsPaint = false;
        paintPicture();
    }

    if (dragging) {
        update();
        return;
    }

    setImplicitSize(m_contentSize.width(), m_contentSize.height());

    if (m_contentSize != oldContentSize) {
        emit contentSizeChanged();
    }

    if (m_naturalSize != oldNaturalSize || m_naturalPageSize != oldNaturalPageSize) {
        emit naturalSizeChanged();
    }

    if (isValid() != wasValid) {
        emit isValidChanged();
    }

    if (m_error != oldError) {
        emit errorChanged();
    }

    if (hasEffect() != hadEffect || hasHandle() != hadHandle || m_changeBox != oldChangeBox
        || activeProbeValue() != oldProbeValue) {
        emit effectChanged();
    }

    update();
}

void EngravingPreview::paintPicture()
{
    m_image = QImage();
    m_curves.clear();

    const bool dragging = isDragging();
    if (!dragging) {
        clearComparisonPictures();
        m_extraBounds = QMarginsF();
        m_contentSize = QSizeF();
    }

    if (!m_renderer || !m_renderer->isLoaded() || !m_error.isEmpty()) {
        return;
    }

    //! NOTE The picture is always made at the size it is shown, never scaled
    const double pixels = dragging ? m_dragPixelsPerSp : BASE_STAFF_SPACE * m_zoom;
    const qreal pixelRatio = window() ? window()->effectiveDevicePixelRatio() : 1.0;
    const muse::PointF originBefore = m_renderer->pictureOriginInStaffSpaces();
    m_image = m_renderer->picture(pixels, pixelRatio);
    const QSizeF imageSize = m_image.deviceIndependentSize();
    if (!dragging) {
        m_contentSize = imageSize;
    }

    if (m_showsControlPoints) {
        for (const EngravingPreviewRenderer::Item& item : m_renderer->items()) {
            if (!item.curve.empty()) {
                m_curves.push_back(item.curve);
            }
        }
    }

    if (!dragging && !m_activeSid.isEmpty() && m_activeStyleId != StyleId::NOSTYLE) {
        const INotationPtr notation = globalContext()->currentNotation();
        if (notation) {
            const MStyle& style = notation->elements()->msScore()->style();
            const std::vector<EngravingPreviewRenderer::Override> base = currentOverrides();
            QRectF combined(m_frame.left() * pixels, m_frame.top() * pixels,
                            m_frame.width() * pixels, m_frame.height() * pixels);
            combined = combined.united(QRectF(QPointF(0.0, 0.0), imageSize));
            bool relaidOut = false;

            if (hasEffect() && m_activeProbe.has_value() && m_showsHandles) {
                std::vector<EngravingPreviewRenderer::Override> probed = base;
                probed.push_back({ m_activeStyleId, *m_activeProbe });

                m_renderer->layout(style, probed, m_systemWidth, m_activeStyleId);
                const QImage probedImage = m_renderer->picture(pixels, pixelRatio);
                relaidOut = true;

                const QPointF shift(m_effect.probeFrameShift.x() * pixels, m_effect.probeFrameShift.y() * pixels);
                if (!m_effect.afterChanged.empty()) {
                    std::vector<QRectF> afterRegions;
                    afterRegions.reserve(m_effect.afterChanged.size());
                    for (const muse::RectF& box : m_effect.afterChanged) {
                        afterRegions.emplace_back(box.left() * pixels, box.top() * pixels,
                                                  box.width() * pixels, box.height() * pixels);
                    }
                    m_probedGhost = PreviewOverlay::probedGhost(m_image, probedImage, shift, afterRegions,
                                                                pixels, m_accentColor);
                }

                //! NOTE When ink is removed, hidden, or masked away (leaving no added ghost, or explicit
                //! disappearing items), tint the vanished pixels so toggling off and masking read clearly
                if (m_probedGhost.isNull() || !m_effect.removed.empty()) {
                    const std::vector<muse::RectF>& srcBoxes
                        = !m_effect.removed.empty() ? m_effect.removed : m_effect.changed;
                    std::vector<QRectF> beforeRegions;
                    beforeRegions.reserve(srcBoxes.size());
                    for (const muse::RectF& box : srcBoxes) {
                        beforeRegions.emplace_back(box.left() * pixels, box.top() * pixels,
                                                   box.width() * pixels, box.height() * pixels);
                    }
                    m_removedGhost = PreviewOverlay::removedGhost(m_image, probedImage, shift, beforeRegions,
                                                                  pixels, REMOVED_GHOST_COLOR);
                }

                if (!m_probedGhost.isNull()) {
                    combined = combined.united(QRectF(m_probedGhost.offset,
                                                      m_probedGhost.image.deviceIndependentSize()));
                }
            }

            if (m_showingDefault && m_style) {
                std::vector<EngravingPreviewRenderer::Override> withDefault = base;
                withDefault.push_back({ m_activeStyleId, m_style->defaultStyleValue(m_activeStyleId) });
                m_renderer->layout(style, withDefault, m_systemWidth, m_activeStyleId);
                m_defaultImage = m_renderer->picture(pixels, pixelRatio);
                const muse::PointF originDefault = m_renderer->pictureOriginInStaffSpaces();
                m_defaultFrameShift = muse::PointF(originDefault.x() - originBefore.x(),
                                                   originDefault.y() - originBefore.y());
                relaidOut = true;

                if (!m_defaultImage.isNull() && !m_showsPage) {
                    const QPointF defShift(m_defaultFrameShift.x() * pixels, m_defaultFrameShift.y() * pixels);
                    combined = combined.united(QRectF(defShift, m_defaultImage.deviceIndependentSize()));
                }
            }

            if (relaidOut) {
                m_renderer->layout(style, base, m_systemWidth, m_activeStyleId);
            }

            //! NOTE Keep enough room around the real picture so neither ghosts nor compared previews are clipped
            m_extraBounds = QMarginsF(std::max(0.0, -combined.left()),
                                      std::max(0.0, -combined.top()),
                                      std::max(0.0, combined.right() - imageSize.width()),
                                      std::max(0.0, combined.bottom() - imageSize.height()));
            m_contentSize = QSizeF(imageSize.width() + m_extraBounds.left() + m_extraBounds.right(),
                                   imageSize.height() + m_extraBounds.top() + m_extraBounds.bottom());
        }
    }
}

//---------------------------------------------------------
//   Showing what the option does
//---------------------------------------------------------

const MStyle* EngravingPreview::currentStyle() const
{
    const INotationPtr notation = globalContext()->currentNotation();
    return notation && notation->elements() && notation->elements()->msScore()
           ? &notation->elements()->msScore()->style() : nullptr;
}

//! NOTE Whole pages are too much to lay out for every value on the way
bool EngravingPreview::demoPassesThroughValues() const
{
    return !m_showsPage && demoValueAt(0.5).has_value();
}

std::optional<PropertyValue> EngravingPreview::demoValueAt(double position) const
{
    const MStyle* style = currentStyle();
    if (!style || !m_activeProbe || m_activeStyleId == StyleId::NOSTYLE) {
        return std::nullopt;
    }

    const PropertyValue current = EngravingPreviewRenderer::valueOf(*style, currentOverrides(), m_activeStyleId);
    return EngravingPreviewRenderer::valueBetween(current, *m_activeProbe, position);
}

const EngravingPreview::DemoFrame* EngravingPreview::demoFrameAt(double position)
{
    const MStyle* style = currentStyle();
    if (!style || !m_activeProbe || !m_renderer || m_needsLayout || m_needsPaint) {
        return nullptr;
    }

    const int step = demoPassesThroughValues() ? static_cast<int>(std::lround(position * DEMO_STEPS)) : DEMO_STEPS;
    if (step == 0) {
        return nullptr;
    }

    const auto found = m_demoFrames.find(step);
    if (found != m_demoFrames.end()) {
        return &found->second;
    }

    const PropertyValue value = step == DEMO_STEPS
                                ? *m_activeProbe : demoValueAt(static_cast<double>(step) / DEMO_STEPS).value();
    muse::PointF origin = m_renderer->pictureOriginInStaffSpaces();
    if (m_isLaidOutForDemo) {
        origin -= m_demoOriginShift;
    }

    std::vector<EngravingPreviewRenderer::Override> overrides = currentOverrides();
    overrides.push_back({ m_activeStyleId, value });
    m_renderer->layout(*style, overrides, m_systemWidth, m_activeStyleId);
    m_isLaidOutForDemo = true;

    const qreal pixelRatio = window() ? window()->effectiveDevicePixelRatio() : 1.0;
    m_demoOriginShift = m_renderer->pictureOriginInStaffSpaces() - origin;
    DemoFrame frame { m_renderer->picture(pixelsPerStaffSpace(), pixelRatio), m_demoOriginShift };
    return &m_demoFrames.emplace(step, std::move(frame)).first->second;
}

//! NOTE The layout is again the one of the picture. The frames are kept: they are shown again until something changes
void EngravingPreview::endDemo()
{
    if (!m_isLaidOutForDemo) {
        return;
    }

    m_isLaidOutForDemo = false;
    if (const MStyle* style = currentStyle(); style && m_renderer && m_renderer->isLoaded()) {
        layoutMusic(*style);
    }
}

double EngravingPreview::shownDifference() const
{
    if (isDragging()) {
        return m_draggedNumber - m_pressedNumber;
    }

    if (qFuzzyIsNull(m_demo) || !demoPassesThroughValues()) {
        return 0.0;
    }

    const auto numberOf = [this](const std::optional<PropertyValue>& value) {
        if (!value) {
            return 0.0;
        }
        if (value->type() == P_TYPE::POINT) {
            const muse::PointF point = value->value<muse::PointF>();
            return isDimensionHorizontal() ? point.x() : point.y();
        }
        return value->type() == P_TYPE::SPATIUM ? value->value<Spatium>().val() : value->toReal();
    };

    const double step = std::round(m_demo * DEMO_STEPS) / DEMO_STEPS;
    return numberOf(demoValueAt(step)) - numberOf(demoValueAt(0.0));
}

std::optional<PreviewOverlay::Dimension> EngravingPreview::placedDimension()
{
    if (!hasDimension() || m_showingDefault || m_dimensionText.isEmpty()) {
        return std::nullopt;
    }

    const double pixels = pixelsPerStaffSpace();
    const QPointF corner = isDragging() ? m_dragPictureTopLeft : pictureRect().topLeft();
    const EngravingPreviewRenderer::Dimension& measured = *m_effect.dimension;
    const QSizeF textSize = PreviewOverlay::dimensionTextSize(m_dimensionText, m_dimensionFont);

    if (!m_placedDimension) {
        const auto rectOf = [pixels](const muse::RectF& box) {
            return QRectF(box.left() * pixels, box.top() * pixels, box.width() * pixels, box.height() * pixels);
        };
        PreviewOverlay::Dimension dimension;
        dimension.isHorizontal = measured.isHorizontal;
        dimension.from = measured.from * pixels;
        dimension.to = measured.to * pixels;
        dimension.fromBox = rectOf(measured.fromBox);
        dimension.toBox = rectOf(measured.toBox);
        PreviewOverlay::placeDimension(dimension, m_image, QPointF(), textSize,
                                       QRectF(-corner, QSizeF(width(), height())));
        m_placedDimension = dimension;
    }

    PreviewOverlay::Dimension dimension = *m_placedDimension;
    dimension.text = m_dimensionText;

    //! NOTE While the value moves, the place it is measured to moves with it
    const double sign = (measured.to > measured.from) == (numberOfCurrentDimension() > 0.0) ? 1.0 : -1.0;
    const double moved = shownDifference() * measured.scale * sign * pixels;
    if (measured.isCentred) {
        dimension.from -= moved / 2.0;
        dimension.to += moved / 2.0;
    } else {
        dimension.to += moved;
        dimension.textCentre += (dimension.isHorizontal ? QPointF(moved, 0.0) : QPointF(0.0, moved)) / 2.0;
    }

    const double along = dimension.isHorizontal ? corner.x() : corner.y();
    dimension.from += along;
    dimension.to += along;
    dimension.across += dimension.isHorizontal ? corner.y() : corner.x();
    dimension.fromBox.translate(corner);
    dimension.toBox.translate(corner);
    dimension.textCentre += corner;

    return dimension;
}

//! NOTE Another text or another room can need another place, and that is what the pane has to show (see changeBox)
void EngravingPreview::replaceDimension()
{
    m_placedDimension.reset();
    if (!m_needsLayout && !m_needsPaint && !m_image.isNull() && placedDimension()) {
        emit changeBoxChanged();
    }
}

double EngravingPreview::numberOfCurrentDimension() const
{
    return currentNumberOf(m_activeStyleId, isDimensionHorizontal() ? QStringLiteral("x") : QStringLiteral("y"));
}

//---------------------------------------------------------
//   Painting
//---------------------------------------------------------

//! NOTE The picture, always made at the size it is shown, is in the middle of the item
double EngravingPreview::pixelsPerStaffSpace() const
{
    return isDragging() ? m_dragPixelsPerSp : BASE_STAFF_SPACE * m_zoom;
}

QRectF EngravingPreview::pictureRect() const
{
    const QSizeF imageSize = m_image.deviceIndependentSize();
    if (isDragging()) {
        if (!m_showsPage && m_renderer && m_renderer->isLoaded()) {
            const muse::PointF originNow = m_renderer->pictureOriginInStaffSpaces();
            const QPointF delta((originNow.x() - m_dragOriginSp.x()) * m_dragPixelsPerSp,
                                (originNow.y() - m_dragOriginSp.y()) * m_dragPixelsPerSp);
            return QRectF(m_dragPictureTopLeft + delta, imageSize);
        }
        return QRectF(m_dragPictureTopLeft, imageSize);
    }

    const QPointF combinedTopLeft((width() - m_contentSize.width()) / 2.0, (height() - m_contentSize.height()) / 2.0);
    return QRectF(combinedTopLeft + QPointF(m_extraBounds.left(), m_extraBounds.top()), imageSize);
}

QPointF EngravingPreview::toItem(const muse::PointF& inStaffSpaces) const
{
    return pictureRect().topLeft() + QPointF(inStaffSpaces.x(), inStaffSpaces.y()) * pixelsPerStaffSpace();
}

bool EngravingPreview::isHandleShown() const
{
    return m_showsHandles && m_isDraggable && !m_activeSid.isEmpty() && m_effect.hasHandle;
}

void EngravingPreview::placeHandle()
{
    if (!m_effect.hasHandle || isDragging()) {
        return;
    }

    const double pixels = pixelsPerStaffSpace();
    const double natural = m_effect.staffSpacesPerUnit * pixels;
    const double pixelsPerUnit = clampPixelsPerUnit(natural, pixels, m_dragStep);
    QPointF position = toItem(m_effect.anchor);
    if (const std::optional<PreviewOverlay::Dimension> dimension = placedDimension()) {
        //! NOTE The end of the measuring line is what is dragged
        position = dimension->isHorizontal ? QPointF(dimension->to, dimension->across)
                   : QPointF(dimension->across, dimension->to);
    }
    m_handle.place(position, QPointF(m_effect.direction.x(), m_effect.direction.y()), pixelsPerUnit);
}

void EngravingPreview::updateHoverState(const QPointF& pos)
{
    const bool over = isHandleShown() && m_handle.isOver(pos);
    if (over) {
        setCursor(std::abs(m_handle.direction().x()) > 0.5 ? Qt::SizeHorCursor : Qt::SizeVerCursor);
    } else {
        unsetCursor();
    }

    if (m_isHandleHovered != over) {
        m_isHandleHovered = over;
        update();
    }
}

PreviewOverlay EngravingPreview::overlay()
{
    PreviewOverlay result;
    result.accent = m_accentColor;

    const double pixels = pixelsPerStaffSpace();

    //! NOTE A change which is seen by itself needs no wash
    const double clearShift = m_showsPage ? EngravingPreviewRenderer::CLEAR_SHIFT_ON_PAGE
                              : EngravingPreviewRenderer::CLEAR_SHIFT;
    const bool isClear = m_effect.shift >= clearShift && !m_probedGhost.isNull();
    if (m_showsHandles && !isDragging() && !m_activeSid.isEmpty() && !isClear) {
        for (const muse::RectF& box : m_effect.changed) {
            const QRectF rect(toItem(box.topLeft()), QSizeF(box.width() * pixels, box.height() * pixels));
            result.washes.push_back(PreviewOverlay::washRectFor(rect, pixels));
        }
    }

    if (isHandleShown()) {
        if (!isDragging()) {
            placeHandle();
        }

        QPointF at = m_handle.position();
        if (isDragging()) {
            //! NOTE Keep the handle tracking the pointer 1:1 along the drag axis using the locked sensitivity
            at += m_handle.direction() * (m_draggedNumber - m_pressedNumber) * m_handle.pixelsPerUnit();
        }
        result.handle = PreviewOverlay::Handle { at, m_handle.direction(), m_isHandleHovered, isDragging() };
    }

    result.dimension = placedDimension();
    result.font = m_dimensionFont;

    for (const std::vector<muse::PointF>& curve : m_curves) {
        QPolygonF polygon;
        for (const muse::PointF& point : curve) {
            polygon << toItem(point);
        }

        result.controlPolygons.push_back(polygon);
    }

    return result;
}

void EngravingPreview::paint(QPainter* painter)
{
    if (m_image.isNull() || width() <= 0.0 || height() <= 0.0) {
        return;
    }

    const QRectF target = pictureRect();
    const double pixels = pixelsPerStaffSpace();

    if (m_showingDefault && !m_defaultImage.isNull() && !isDragging()) {
        const QPointF defaultOrigin = target.topLeft()
                                      + QPointF(m_defaultFrameShift.x(), m_defaultFrameShift.y()) * pixels;
        painter->drawImage(QRectF(defaultOrigin, m_defaultImage.deviceIndependentSize()), m_defaultImage);
    } else if (!qFuzzyIsNull(m_demo) && !isDragging()) {
        const DemoFrame* frame = demoFrameAt(m_demo);
        const double fade = demoPassesThroughValues() ? 1.0 : m_demo;
        if (!frame || fade < 1.0) {
            painter->setOpacity(frame ? 1.0 - fade : 1.0);
            painter->drawImage(target, m_image);
        }
        if (frame) {
            painter->setOpacity(fade);
            painter->drawImage(QRectF(target.topLeft() + QPointF(frame->shift.x(), frame->shift.y()) * pixels,
                                      frame->image.deviceIndependentSize()), frame->image);
        }
        painter->setOpacity(1.0);

        PreviewOverlay marks;
        marks.accent = m_accentColor;
        marks.font = m_dimensionFont;
        if (demoPassesThroughValues()) {
            marks.dimension = placedDimension();
        }
        marks.paintAbove(painter);
    } else {
        //! NOTE The washes mark what the option changes: behind the music, so that it is not smeared
        const PreviewOverlay marks = overlay();
        marks.paintBelow(painter);
        if (m_showsHandles && !isDragging() && !m_probedGhost.isNull()) {
            painter->drawImage(QRectF(target.topLeft() + m_probedGhost.offset,
                                      m_probedGhost.image.deviceIndependentSize()),
                               m_probedGhost.image);
        }
        painter->drawImage(target, m_image);
        if (m_showsHandles && !isDragging() && !m_removedGhost.isNull()) {
            painter->drawImage(QRectF(target.topLeft() + m_removedGhost.offset,
                                      m_removedGhost.image.deviceIndependentSize()),
                               m_removedGhost.image);
        }
        marks.paintAbove(painter);
    }

    //! NOTE The edges of the pages, which are as white as the paper around them
    if (!m_pages.empty()) {
        painter->save();
        painter->setPen(QPen(PAGE_EDGE_COLOR, 1.0));
        painter->setBrush(Qt::NoBrush);
        for (const muse::RectF& page : m_pages) {
            const QRectF rect(toItem(page.topLeft()), QSizeF(page.width(), page.height()) * pixels);
            painter->drawRect(rect.adjusted(-0.5, -0.5, 0.5, 0.5));
        }
        painter->restore();
    }
}

//---------------------------------------------------------
//   Dragging the handle
//---------------------------------------------------------

QPointF EngravingPreview::currentPointOf(StyleId id) const
{
    const INotationPtr notation = globalContext()->currentNotation();
    if (!notation || !notation->elements() || !notation->elements()->msScore()) {
        return QPointF();
    }

    PropertyValue value = notation->elements()->msScore()->style().styleV(id);
    for (const EngravingPreviewRenderer::Override& override : currentOverrides()) {
        if (override.id == id) {
            value = override.value;
        }
    }

    if (value.type() == P_TYPE::POINT) {
        const muse::PointF pt = value.value<muse::PointF>();
        return QPointF(pt.x(), pt.y());
    }
    return QPointF();
}

double EngravingPreview::currentNumberOf(StyleId id, const QString& axis) const
{
    const INotationPtr notation = globalContext()->currentNotation();
    if (!notation || !notation->elements() || !notation->elements()->msScore()) {
        return 0.0;
    }

    PropertyValue value = notation->elements()->msScore()->style().styleV(id);
    for (const EngravingPreviewRenderer::Override& override : currentOverrides()) {
        if (override.id == id) {
            value = override.value;
        }
    }

    if (value.type() == P_TYPE::POINT) {
        const muse::PointF pt = value.value<muse::PointF>();
        return axis == QLatin1String("x") ? pt.x() : pt.y();
    }

    return value.type() == P_TYPE::SPATIUM ? value.value<Spatium>().val() : value.toReal();
}

QVariant EngravingPreview::valueOf(StyleId id, double number, const QString& axis) const
{
    if (MStyle::valueType(id) == P_TYPE::POINT && !axis.isEmpty()) {
        const QPointF pt = currentPointOf(id);
        return axis == QLatin1String("x") ? QVariant(QPointF(number, pt.y())) : QVariant(QPointF(pt.x(), number));
    }

    return MStyle::valueType(id) == P_TYPE::INT ? QVariant(static_cast<int>(std::lround(number))) : QVariant(number);
}

void EngravingPreview::setDragValue(const QVariant& value)
{
    if (m_dragValue == value) {
        return;
    }

    m_dragValue = value;
    emit dragValueChanged();

    invalidateLayout();
}

void EngravingPreview::cancelDrag()
{
    if (!isDragging()) {
        return;
    }

    m_handle.cancel();
    finishDrag();
}

void EngravingPreview::finishDrag()
{
    setKeepMouseGrab(false);
    m_dragActiveSid.clear();
    m_dragActiveAxis.clear();
    m_dragStyleId = StyleId::NOSTYLE;
    m_dragValue = QVariant();
    m_isHandleHovered = false;
    unsetCursor();

    emit isDraggingChanged();
    emit dragValueChanged();

    invalidateLayout();
}

void EngravingPreview::hoverMoveEvent(QHoverEvent* event)
{
    if (isDragging()) {
        return;
    }

    placeHandle();
    updateHoverState(event->position());
}

void EngravingPreview::hoverLeaveEvent(QHoverEvent*)
{
    if (isDragging()) {
        return;
    }

    unsetCursor();
    if (m_isHandleHovered) {
        m_isHandleHovered = false;
        update();
    }
}

void EngravingPreview::mousePressEvent(QMouseEvent* event)
{
    const StyleId id = m_activeStyleId;
    if (!isHandleShown() || id == StyleId::NOSTYLE) {
        event->ignore();
        return;
    }

    if (!qFuzzyIsNull(m_demo)) {
        setDemo(0.0);
        emit demoInterrupted();
    }

    placeHandle();
    m_handle.setRange(m_dragMinimum, m_dragMaximum, m_dragStep);

    //! NOTE Snapshot the pre-drag picture geometry BEFORE m_handle.press() turns isDragging() on
    const QPointF preDragTopLeft = pictureRect().topLeft();
    const muse::PointF preDragOriginSp = m_renderer ? m_renderer->pictureOriginInStaffSpaces() : muse::PointF();
    const double preDragPixelsPerSp = BASE_STAFF_SPACE * m_zoom;
    const double current = currentNumberOf(id, m_activeAxis);
    if (!m_handle.press(event->position(), current)) {
        event->ignore();
        return;
    }

    //! NOTE Lock the drag frame and keep the mouse grab so an enclosing Flickable cannot steal the drag
    setKeepMouseGrab(true);
    m_dragPictureTopLeft = preDragTopLeft;
    m_dragOriginSp = preDragOriginSp;
    m_dragPixelsPerSp = preDragPixelsPerSp;
    m_dragActiveSid = m_activeSid;
    m_dragActiveAxis = m_activeAxis;
    m_dragStyleId = id;
    m_isHandleHovered = true;

    forceActiveFocus();
    m_pressedNumber = current;
    m_draggedNumber = current;
    m_dragValue = valueOf(id, current, m_activeAxis);
    setCursor(std::abs(m_handle.direction().x()) > 0.5 ? Qt::SizeHorCursor : Qt::SizeVerCursor);

    emit isDraggingChanged();
    emit dragValueChanged();
    update();
}

void EngravingPreview::mouseMoveEvent(QMouseEvent* event)
{
    const std::optional<double> value = m_handle.move(event->position());
    if (value) {
        m_draggedNumber = *value;
        setDragValue(valueOf(m_dragStyleId, *value, m_dragActiveAxis));
    }
}

void EngravingPreview::mouseReleaseEvent(QMouseEvent* event)
{
    if (!isDragging()) {
        return;
    }

    const StyleId draggedStyleId = m_dragStyleId;
    const QString draggedAxis = m_dragActiveAxis;
    const double pressedNumber = m_pressedNumber;
    const std::optional<double> value = m_handle.release(event->position());
    const bool changed = value && std::abs(*value - pressedNumber) > 1e-9;
    const QVariant dropped = changed ? valueOf(draggedStyleId, *value, draggedAxis) : QVariant();

    finishDrag();
    updateHoverState(event->position());

    if (changed) {
        emit valueDropped(dropped);
    }
}

void EngravingPreview::mouseUngrabEvent()
{
    cancelDrag();
}

void EngravingPreview::keyPressEvent(QKeyEvent* event)
{
    if (event->key() == Qt::Key_Escape && isDragging()) {
        cancelDrag();
        return;
    }

    QQuickPaintedItem::keyPressEvent(event);
}
