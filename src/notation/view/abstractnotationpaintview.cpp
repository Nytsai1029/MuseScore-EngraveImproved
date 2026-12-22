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
#include <QQuickWindow>

#include "abstractnotationpaintview.h"

#include <algorithm>
#include <cmath>

#include <QCoreApplication>
#include <QLinearGradient>
#include <QPainter>
#include <QMimeData>

#include "actions/actiontypes.h"
#include "engraving/dom/score.h"
#include "engraving/dom/shadownote.h"
#include "engraving/dom/spanner.h"
#include "log.h"

using namespace mu;
using namespace mu::notation;
using namespace muse;
using namespace muse::ui;
using namespace muse::draw;
using namespace muse::actions;

static constexpr qreal SCROLL_LIMIT_OFF_OVERSCROLL_FACTOR = 0.75;
static constexpr qreal MAX_CONTEXT_MENU_PRESS_DRIFT_PX = 12.0;

static constexpr double ZOOM_GLIDE_RESPONSE = 0.28;
//! NOTE Of the logarithm of the scaling: less than a pixel over the width of a screen
static constexpr double ZOOM_GLIDE_EPSILON = 0.0003;

static bool isContextMenuTriggerPress(const QMouseEvent* event)
{
    if (!event) {
        return false;
    }

    if (event->button() == Qt::RightButton) {
        return true;
    }

#ifdef Q_OS_MACOS
    const Qt::KeyboardModifier macCtrlModifier
        = QCoreApplication::testAttribute(Qt::AA_MacDontSwapCtrlAndMeta)
          ? Qt::ControlModifier
          : Qt::MetaModifier;
    if (event->button() == Qt::LeftButton && (event->modifiers() & macCtrlModifier)) {
        return true;
    }
#endif

    return false;
}

static void compensateFloatPart(RectF& rect)
{
    rect.adjust(-1, -1, 1, 1);
}

AbstractNotationPaintView::AbstractNotationPaintView(QQuickItem* parent)
    : muse::uicomponents::QuickPaintedView(parent), muse::Injectable(muse::iocCtxForQmlObject(this)),
    m_zoomGlideTicker([this](double sec) { advanceZoomGlide(sec); })
{
    setFlag(ItemHasContents, true);
    setFlag(ItemAcceptsDrops, true);
    setAcceptedMouseButtons(Qt::AllButtons);

    connect(this, &QQuickPaintedItem::widthChanged, this, &AbstractNotationPaintView::onViewSizeChanged);
    connect(this, &QQuickPaintedItem::heightChanged, this, &AbstractNotationPaintView::onViewSizeChanged);

    connect(this, &AbstractNotationPaintView::horizontalScrollChanged, [this]() {
        m_previousHorizontalScrollPosition = startHorizontalScrollPosition();
    });

    connect(this, &AbstractNotationPaintView::verticalScrollChanged, [this]() {
        m_previousVerticalScrollPosition = startVerticalScrollPosition();
    });

    m_enableAutoScrollTimer.setSingleShot(true);
    connect(&m_enableAutoScrollTimer, &QTimer::timeout, this, [this]() {
        m_autoScrollEnabled = true;
    });

    m_zoomSettleTimer.setSingleShot(true);
    m_zoomSettleTimer.setInterval(90);
    connect(&m_zoomSettleTimer, &QTimer::timeout, this, [this]() {
        m_isInteractiveZoom = false;
        if (m_tileCacheEnabled) {
            QQuickItem::update();
        }
    });
}

AbstractNotationPaintView::~AbstractNotationPaintView()
{
    if (m_notation && isMainView()) {
        m_notation->accessibility()->setMapToScreenFunc(nullptr);
        m_notation->interaction()->setGetViewRectFunc(nullptr);
    }

    clear();
}

void AbstractNotationPaintView::load()
{
    TRACEFUNC;

    m_loadCalled = true;
    m_inputController = std::make_unique<NotationViewInputController>(this, iocContext());
    m_playbackCursor = std::make_unique<PlaybackCursor>(iocContext());
    m_playbackCursor->setVisible(false);
    m_noteInputCursor = std::make_unique<NoteInputCursor>(configuration()->thinNoteInputCursor());
    m_ruler = std::make_unique<NotationRuler>(iocContext());

    m_loopInMarker = std::make_unique<LoopMarker>(LoopBoundaryType::LoopIn, iocContext());
    m_loopOutMarker = std::make_unique<LoopMarker>(LoopBoundaryType::LoopOut, iocContext());

    m_continuousPanel = std::make_unique<ContinuousPanel>(iocContext());

    //! NOTE For diagnostic tools
    if (!dispatcher()->isReg(this)) {
        dispatcher()->reg(this, "diagnostic-notationview-redraw", [this]() {
            invalidateScoreCache();
            scheduleRedraw();
        });
    }

    m_inputController->setReadonly(m_readonly);
    m_inputController->init();

    onNotationSetup();

    initBackground();
    initNavigatorOrientation();

    configuration()->isLimitCanvasScrollAreaChanged().onNotify(this, [this]() {
        ensureViewportInsideScrollableArea();

        emit horizontalScrollChanged();
        emit verticalScrollChanged();
        emit viewportChanged();
    });

    scheduleRedraw();
}

void AbstractNotationPaintView::initBackground()
{
    emit backgroundColorChanged(configuration()->backgroundColor());

    configuration()->backgroundChanged().onNotify(this, [this]() {
        emit backgroundColorChanged(configuration()->backgroundColor());
        scheduleRedraw();
    });
}

void AbstractNotationPaintView::initNavigatorOrientation()
{
    configuration()->canvasOrientation().ch.onReceive(this, [this](muse::Orientation) {
        invalidateScoreCache();
        moveCanvasToPosition(PointF(0, 0));
    });
}

void AbstractNotationPaintView::moveCanvasToCenter()
{
    TRACEFUNC;

    if (!isInited()) {
        return;
    }

    PointF canvasCenter = this->canvasCenter();
    Transform oldMatrix = m_matrix;

    if (doMoveCanvas(canvasCenter.x(), canvasCenter.y())) {
        onMatrixChanged(oldMatrix, m_matrix, false);
    }
}

void AbstractNotationPaintView::scrollHorizontal(qreal position)
{
    TRACEFUNC;

    qreal scrollStep = position - m_previousHorizontalScrollPosition;
    if (qFuzzyIsNull(scrollStep)) {
        return;
    }

    qreal dx = horizontalScrollableSize() * scrollStep;
    moveCanvasHorizontal(-dx);
}

void AbstractNotationPaintView::scrollVertical(qreal position)
{
    TRACEFUNC;

    qreal scrollStep = position - m_previousVerticalScrollPosition;
    if (qFuzzyIsNull(scrollStep)) {
        return;
    }

    qreal dy = verticalScrollableSize() * scrollStep;
    moveCanvasVertical(-dy);
}

void AbstractNotationPaintView::zoomIn()
{
    m_inputController->zoomIn();
}

void AbstractNotationPaintView::zoomOut()
{
    m_inputController->zoomOut();
}

void AbstractNotationPaintView::selectOnNavigationActive()
{
    TRACEFUNC;

    if (!notation()) {
        return;
    }

    auto interaction = notation()->interaction();
    if (!interaction->selection()->isNone()) {
        return;
    }

    interaction->selectFirstElement(false);
}

bool AbstractNotationPaintView::canReceiveAction(const ActionCode& actionCode) const
{
    if (actionCode == "diagnostic-notationview-redraw") {
        return true;
    }

    return hasFocus();
}

void AbstractNotationPaintView::applyNotation(INotationPtr newNotation)
{
    if (m_notation == newNotation) {
        return;
    }

    if (m_notation) {
        onUnloadNotation(m_notation);
    }

    setNotation(newNotation);

    if (!m_notation) {
        return;
    }

    onLoadNotation(m_notation);
    if (m_inputController) {
        m_inputController->onNotationChanged();
    }
}

void AbstractNotationPaintView::onCurrentNotationChanged()
{
    TRACEFUNC;

    if (m_hasPinnedNotation) {
        return;
    }

    applyNotation(globalContext()->currentNotation());
}

QVariant AbstractNotationPaintView::pinnedNotation() const
{
    return m_hasPinnedNotation ? QVariant::fromValue(m_pinnedNotation) : QVariant();
}

void AbstractNotationPaintView::setPinnedNotation(const QVariant& value)
{
    INotationWeakPtr weakPtr = value.value<INotationWeakPtr>();
    const bool hasPinned = !weakPtr.expired();

    m_pinnedNotation = weakPtr;
    m_hasPinnedNotation = hasPinned;
    emit pinnedNotationChanged();

    if (!m_loadCalled) {
        return;
    }

    watchPinnedNotationLifetime();
    applyNotation(hasPinned ? weakPtr.lock() : globalContext()->currentNotation());
}

void AbstractNotationPaintView::watchPinnedNotationLifetime()
{
    m_pinnedMasterReceiver.disconnectAll();

    if (!m_hasPinnedNotation) {
        return;
    }

    IMasterNotationPtr masterNotation = globalContext()->currentMasterNotation();
    if (!masterNotation) {
        return;
    }

    masterNotation->excerptsChanged().onNotify(&m_pinnedMasterReceiver, [this]() {
        if (m_hasPinnedNotation && !isPinnedNotationStillValid()) {
            applyNotation(nullptr);
            emit pinnedNotationInvalidated();
        }
    });
}

bool AbstractNotationPaintView::isPinnedNotationStillValid() const
{
    INotationPtr pinned = m_pinnedNotation.lock();
    IMasterNotationPtr masterNotation = globalContext()->currentMasterNotation();
    if (!pinned || !masterNotation) {
        return false;
    }

    if (masterNotation->notation() == pinned) {
        return true;
    }

    for (const IExcerptNotationPtr& excerpt : masterNotation->excerpts()) {
        if (excerpt && excerpt->notation() == pinned) {
            return true;
        }
    }

    return false;
}

void AbstractNotationPaintView::onLoadNotation(INotationPtr)
{
    m_hasScoreVisualRevision = false;
    m_lastScoreVisualRevision = 0;
    invalidateScoreCache();
    m_prevSelectionRects.clear();
    m_prevSelectionWasFull = false;
    m_isInteractiveZoom = false;
    m_zoomSettleTimer.stop();

    //! NOTE The layout of the view first: the zoom and the place are found on it
    if (publishMode()) {
        m_notation->painting()->setViewMode(ViewMode::PAGE);
    } else {
        m_notation->painting()->setViewMode(m_notation->viewState()->viewMode());
    }

    if (viewport().isValid() && !isMatrixInited()) {
        initZoomAndPosition();
    }

    m_notation->notationChanged().onNotify(this, [this]() {
        invalidateScoreCache();
        updateShadowNoteVisibility();
        scheduleRedraw();
    });

    onNoteInputStateChanged();
    if (isNoteEnterMode()) {
        emit activeFocusRequested();
    }

    INotationInteractionPtr interaction = notationInteraction();

    interaction->noteInput()->stateChanged().onNotify(this, [this]() {
        onNoteInputStateChanged();
    });

    interaction->noteInput()->noteInputStarted().onReceive(this, [this](bool focusNotation) {
        if (focusNotation) {
            emit activeFocusRequested();
        }
    });

    interaction->selectionChanged().onNotify(this, [this]() {
        invalidateSelectionTiles();
        scheduleRedraw();
    });

    interaction->showItemRequested().onReceive(this, [this](const INotationInteraction::ShowItemRequest& request) {
        onShowItemRequested(request);
    });

    interaction->textEditingStarted().onNotify(this, [this]() {
        setFlag(ItemAcceptsInputMethod, true);
        setFocus(false); // Remove focus once so that the IME reloads the state
        forceFocusIn();
        scheduleRedraw();
    });

    interaction->textEditingEnded().onReceive(this, [this](const engraving::TextBase*) {
        setFlag(ItemAcceptsInputMethod, false);
        setFocus(false); // Remove focus once so that the IME reloads the state
        forceFocusIn();
        invalidateScoreCache();
        scheduleRedraw();
    });

    interaction->dropChanged().onNotify(this, [this]() {
        if (!hasActiveFocus()) {
            forceFocusIn(); // grab keyboard focus after element added from palette
        }
        scheduleRedraw();
    });

    updateLoopMarkers();
    notationPlayback()->loopBoundariesChanged().onNotify(this, [this]() {
        updateLoopMarkers();
    });

    m_notation->viewModeChanged().onNotify(this, [this]() {
        invalidateScoreCache();
        updateLoopMarkers();
        ensureViewportInsideScrollableArea();
    });

    if (isMainView()) {
        connect(this, &QQuickPaintedItem::focusChanged, this, [this](bool focused) {
            if (notation()) {
                notation()->accessibility()->setEnabled(focused);
            }
        });

        notation()->accessibility()->setMapToScreenFunc([this](const RectF& elementRect) {
            if (elementRect.isEmpty()) {
                return RectF(PointF::fromQPointF(mapToGlobal({ 0, 0 })), SizeF(width(), height()));
            }

            auto res = fromLogical(elementRect);
            res = RectF(PointF::fromQPointF(mapToGlobal(res.topLeft().toQPointF())), SizeF(res.width(), res.height()));

            return res;
        });

        notation()->interaction()->setGetViewRectFunc([this]() {
            return viewport();
        });
    }

    forceFocusIn();
    scheduleRedraw();

    emit horizontalScrollChanged();
    emit verticalScrollChanged();
    emit viewportChanged();
}

void AbstractNotationPaintView::onUnloadNotation(INotationPtr)
{
    m_hasScoreVisualRevision = false;
    m_lastScoreVisualRevision = 0;
    invalidateScoreCache();
    m_prevSelectionRects.clear();
    m_prevSelectionWasFull = false;
    m_isInteractiveZoom = false;
    m_zoomSettleTimer.stop();

    m_notation->notationChanged().resetOnNotify(this);
    INotationInteractionPtr interaction = m_notation->interaction();
    interaction->noteInput()->stateChanged().resetOnNotify(this);
    interaction->selectionChanged().resetOnNotify(this);

    if (isMainView()) {
        m_notation->accessibility()->setMapToScreenFunc(nullptr);
        m_notation->interaction()->setGetViewRectFunc(nullptr);
    }
}

void AbstractNotationPaintView::initZoomAndPosition()
{
}

void AbstractNotationPaintView::paintOverScore(muse::draw::Painter*)
{
}

void AbstractNotationPaintView::setMatrix(const Transform& matrix)
{
    if (m_matrix == matrix) {
        return;
    }

    Transform oldMatrix = m_matrix;
    m_matrix = matrix;

    const bool scaleChanged = !muse::RealIsEqual(oldMatrix.m11(), m_matrix.m11())
                              || !muse::RealIsEqual(oldMatrix.m22(), m_matrix.m22());
    if (scaleChanged && m_tileCacheEnabled && oldMatrix.m11() > 0.0 && m_matrix.m11() > 0.0) {
        m_isInteractiveZoom = true;
        m_zoomSettleTimer.start();
    }

    // If `ensureViewportInsideScrollableArea` returns true, it has already
    // notified about matrix changed, so no need to do it again.
    if (ensureViewportInsideScrollableArea()) {
        return;
    }

    onMatrixChanged(oldMatrix, m_matrix, false);
}

void AbstractNotationPaintView::onMatrixChanged(const Transform& oldMatrix, const Transform& newMatrix, bool overrideZoomType)
{
    UNUSED(overrideZoomType);

    if (m_shadowNoteRect.isValid()) {
        Transform oldMatrixInverted = oldMatrix.inverted();
        RectF logicRect = oldMatrixInverted.map(m_shadowNoteRect);
        m_shadowNoteRect = newMatrix.map(logicRect);
    }

    const bool scaleChanged = !muse::RealIsEqual(oldMatrix.m11(), newMatrix.m11())
                              || !muse::RealIsEqual(oldMatrix.m22(), newMatrix.m22());
    if (scaleChanged && m_tileCacheEnabled && oldMatrix.m11() > 0.0 && newMatrix.m11() > 0.0) {
        m_isInteractiveZoom = true;
        m_zoomSettleTimer.start();
    }

    scheduleRedraw();

    const bool hChanged = scaleChanged || !muse::RealIsEqual(oldMatrix.dx(), newMatrix.dx());
    const bool vChanged = scaleChanged || !muse::RealIsEqual(oldMatrix.dy(), newMatrix.dy());

    if (hChanged) {
        emit horizontalScrollChanged();
    }
    if (vChanged) {
        emit verticalScrollChanged();
    }
    emit matrixChanged();
    emit viewportChanged();

    if (m_playbackCursor && m_playbackCursor->visible()) {
        onPlaybackCursorRectChanged();
    }
}

bool AbstractNotationPaintView::shouldUpdateZoomAfterSizeChange() const
{
    return true;
}

void AbstractNotationPaintView::onViewSizeChanged()
{
    TRACEFUNC;

    if (!notation()) {
        return;
    }

    if (m_deferInsetZoomUpdate) {
        m_deferredSafeRect = safeViewRect();
    }

    if (viewport().isValid()) {
        if (!isMatrixInited()) {
            initZoomAndPosition();
        } else if (shouldUpdateZoomAfterSizeChange()) {
            m_inputController->updateZoomAfterSizeChange();
        }
    }

    ensureViewportInsideScrollableArea();

    scheduleRedraw();

    emit horizontalScrollChanged();
    emit verticalScrollChanged();
    emit viewportChanged();

    onPlaybackCursorRectChanged();
}

void AbstractNotationPaintView::onViewportInsetsChanged(const RectF& previousInsetsSafeRect)
{
    TRACEFUNC;

    if (!notation() || !m_inputController) {
        return;
    }

    RectF previousSafeRect = previousInsetsSafeRect;

    const bool isGliding = m_insetGlide.isActive && isMatrixInited() && !m_deferInsetZoomUpdate;
    if (isGliding) {
        if (m_matrix == m_insetGlide.shownMatrix) {
            m_matrix = m_insetGlide.startMatrix;
            previousSafeRect = m_insetGlide.startSafeRect;
        } else {
            //! NOTE The canvas has been scrolled or zoomed on the way: go on from there
            m_insetGlide.startMatrix = m_matrix;
            m_insetGlide.startSafeRect = previousInsetsSafeRect;
        }
    }

    const RectF currentSafeRect = safeViewRect();

    if (viewport().isValid()) {
        if (!isMatrixInited()) {
            initZoomAndPosition();
        } else if (m_deferInsetZoomUpdate) {
            m_pendingInsetZoomUpdate = true;
        } else {
            const double curScaling = currentScaling();
            if (previousSafeRect.isValid() && currentSafeRect.isValid() && !muse::RealIsNull(curScaling)) {
                const PointF deltaCenter = (currentSafeRect.center() - previousSafeRect.center()) / curScaling;
                if (!muse::RealIsNull(deltaCenter.x()) || !muse::RealIsNull(deltaCenter.y())) {
                    Transform oldMatrix = m_matrix;
                    if (doMoveCanvas(deltaCenter.x(), deltaCenter.y())) {
                        onMatrixChanged(oldMatrix, m_matrix, false);
                    }
                }
            }

            if (shouldUpdateZoomAfterSizeChange() && zoomType() != ZoomType::Percentage) {
                m_inputController->updateZoomAfterSizeChange();
            }
        }
    }

    ensureViewportInsideScrollableArea();

    if (isGliding) {
        m_insetGlide.shownMatrix = m_matrix;
    }

    scheduleRedraw();

    emit horizontalScrollChanged();
    emit verticalScrollChanged();
    emit viewportChanged();

    onPlaybackCursorRectChanged();
}

bool AbstractNotationPaintView::insetsGliding() const
{
    return m_insetGlide.isActive;
}

void AbstractNotationPaintView::setInsetsGliding(bool gliding)
{
    if (m_insetGlide.isActive == gliding) {
        return;
    }

    m_insetGlide.isActive = gliding;
    m_insetGlide.startMatrix = m_matrix;
    m_insetGlide.shownMatrix = m_matrix;
    m_insetGlide.startSafeRect = safeViewRect();

    if (!gliding && !m_zoomGlide.isActive) {
        settleZoom();
    }

    emit insetsGlidingChanged();
}

//! NOTE Nothing more will come, so the sharp tiles do not have to wait
void AbstractNotationPaintView::settleZoom()
{
    if (!m_isInteractiveZoom) {
        return;
    }

    m_zoomSettleTimer.stop();
    m_isInteractiveZoom = false;
    scheduleRedraw();
}

void AbstractNotationPaintView::updateLoopMarkers()
{
    TRACEFUNC;

    const LoopBoundaries& loop = notationPlayback()->loopBoundaries();

    m_loopInMarker->move(loop.loopInTick);
    m_loopOutMarker->move(loop.loopOutTick);

    m_loopInMarker->setVisible(loop.enabled);
    m_loopOutMarker->setVisible(loop.enabled);

    scheduleRedraw();
}

void AbstractNotationPaintView::updateShadowNoteVisibility()
{
    INotationInteractionPtr interaction = notationInteraction();
    const engraving::ShadowNote* shadowNote = interaction ? interaction->shadowNote() : nullptr;
    if (!shadowNote || !shadowNote->visible()) {
        m_shadowNoteRect = RectF();
        return;
    }

    if (isNoteEnterMode()) {
        //! NOTE: The following may actually hide the shadow note
        //! if cursorPos is no longer valid...
        const QPointF cursorPos = mapFromGlobal(QCursor::pos());
        showShadowNote(toLogical(cursorPos));
    } else {
        interaction->hideShadowNote();
        m_shadowNoteRect = RectF();
        return;
    }
}

NotationViewInputController* AbstractNotationPaintView::inputController() const
{
    return m_inputController.get();
}

INotationPtr AbstractNotationPaintView::notation() const
{
    return m_notation;
}

INotationInteractionPtr AbstractNotationPaintView::notationInteraction() const
{
    return notation() ? notation()->interaction() : nullptr;
}

INotationPlaybackPtr AbstractNotationPaintView::notationPlayback() const
{
    return globalContext()->currentMasterNotation() ? globalContext()->currentMasterNotation()->playback() : nullptr;
}

QQuickItem* AbstractNotationPaintView::asItem()
{
    return this;
}

INotationNoteInputPtr AbstractNotationPaintView::notationNoteInput() const
{
    return notationInteraction() ? notationInteraction()->noteInput() : nullptr;
}

INotationElementsPtr AbstractNotationPaintView::notationElements() const
{
    return notation() ? notation()->elements() : nullptr;
}

INotationStylePtr AbstractNotationPaintView::notationStyle() const
{
    return notation() ? notation()->style() : nullptr;
}

INotationSelectionPtr AbstractNotationPaintView::notationSelection() const
{
    return notationInteraction() ? notationInteraction()->selection() : nullptr;
}

void AbstractNotationPaintView::onNoteInputStateChanged()
{
    TRACEFUNC;

    setAcceptHoverEvents(isNoteEnterMode());
    updateShadowNoteVisibility();
    scheduleRedraw();
}

void AbstractNotationPaintView::onShowItemRequested(const INotationInteraction::ShowItemRequest& request)
{
    IF_ASSERT_FAILED(request.item) {
        return;
    }

    RectF viewRect = viewport();

    RectF showRect = request.showRect;
    RectF itemBoundingRect = request.item->canvasBoundingRect();

    if (viewRect.width() < showRect.width()) {
        showRect.setLeft(itemBoundingRect.x());
        showRect.setWidth(itemBoundingRect.width());
    }

    if (viewRect.height() < showRect.height()) {
        showRect.setTop(itemBoundingRect.y());
        showRect.setHeight(itemBoundingRect.height());
    }

    adjustCanvasPosition(showRect);
}

bool AbstractNotationPaintView::isNoteEnterMode() const
{
    return notationNoteInput() ? notationNoteInput()->isNoteInputMode() : false;
}

void AbstractNotationPaintView::showShadowNote(const PointF& pos)
{
    TRACEFUNC;

    INotationInteractionPtr interaction = notationInteraction();
    if (!interaction) {
        return;
    }

    const bool visible = interaction->showShadowNote(pos);

    if (m_shadowNoteRect.isValid()) {
        scheduleRedraw(m_shadowNoteRect);

        if (!visible) {
            m_shadowNoteRect = RectF();
            return;
        }
    }

    RectF shadowNoteRect = fromLogical(interaction->shadowNoteRect());

    if (shadowNoteRect.isValid()) {
        compensateFloatPart(shadowNoteRect);
        scheduleRedraw(shadowNoteRect);
    }

    m_shadowNoteRect = shadowNoteRect;
}

void AbstractNotationPaintView::showContextMenu(const ElementType& elementType, const QPointF& pos)
{
    TRACEFUNC;

    QPointF _pos = pos;
    if (_pos.isNull()) {
        const RectF safe = safeViewRect();
        _pos = safe.isValid() ? safe.center().toQPointF() : QPointF(width() / 2, height() / 2);
    }

    emit showContextMenuRequested(static_cast<int>(elementType), _pos);
}

void AbstractNotationPaintView::hideContextMenu()
{
    TRACEFUNC;

    if (m_isContextMenuOpen) {
        emit hideContextMenuRequested();
    }
}

void AbstractNotationPaintView::showElementPopup(const ElementType& elementType)
{
    TRACEFUNC;

    const PopupModelType modelType = AbstractElementPopupModel::modelTypeFromElement(elementType);
    if (m_currentElementPopupType == modelType) {
        // Don't do anything if a popup of this type is already open...
        return;
    }

    m_currentElementPopupType = modelType;
    emit showElementPopupRequested(modelType);
}

void AbstractNotationPaintView::hideElementPopup(const ElementType& elementType)
{
    TRACEFUNC;

    hideElementPopup(AbstractElementPopupModel::modelTypeFromElement(elementType));
}

void AbstractNotationPaintView::hideElementPopup(PopupModelType modelType)
{
    TRACEFUNC;

    if (m_currentElementPopupType == PopupModelType::TYPE_UNDEFINED) {
        // Popup is already hidden...
        return;
    }

    // Hide the popup if the model type matches the currently open model type, or if no element type was specified
    if (modelType == m_currentElementPopupType || modelType == PopupModelType::TYPE_UNDEFINED) {
        m_currentElementPopupType = PopupModelType::TYPE_UNDEFINED;
        emit hideElementPopupRequested();
    }
}

void AbstractNotationPaintView::toggleElementPopup(const ElementType& elementType)
{
    if (m_currentElementPopupType != PopupModelType::TYPE_UNDEFINED) {
        hideElementPopup(elementType);
        return;
    }

    showElementPopup(elementType);
}

bool AbstractNotationPaintView::elementPopupIsOpen(const ElementType& elementType) const
{
    const PopupModelType modelType = AbstractElementPopupModel::modelTypeFromElement(elementType);
    return m_currentElementPopupType == modelType;
}

void AbstractNotationPaintView::paint(QPainter* qp)
{
    TRACEFUNC;

    RectF rect = RectF::fromQRectF(qp->clipBoundingRect());
    rect = correctDrawRect(rect);

    muse::draw::Painter mup(qp, objectName().toStdString());
    muse::draw::Painter* painter = &mup;

    const Transform baseTransform = painter->worldTransform();

    paintBackground(rect, painter, qp);

    if (!isInited()) {
        return;
    }

    // Preserve the paint node's own DPR transform instead of replacing it with
    // mainWindow()->screen()->devicePixelRatio(), which can differ across screens or
    // offscreen QPA configs where QScreen DPR multiplies platform DPR and HighDPI scale.
    painter->setWorldTransform(m_matrix * baseTransform);

    bool isPrinting = publishMode() || m_inputController->readonly();
    notation()->painting()->paintView(painter, toLogical(rect), isPrinting);

    paintOverScore(painter);

    const ui::UiContext uiCtx = uiContextResolver()->currentUiContext();
    const bool isOnNotationPage = uiCtx == ui::UiCtxProjectOpened || uiCtx == ui::UiCtxProjectFocused;

    const INotationNoteInputPtr noteInput = notationNoteInput();
    if (noteInput->isNoteInputMode() && isOnNotationPage) {
        if (noteInput->usingNoteInputMethod(NoteInputMethod::BY_DURATION)
            && !configuration()->useNoteInputCursorInInputByDuration()) {
            m_ruler->paint(painter, noteInput->state());
        } else {
            m_noteInputCursor->paint(painter);
        }
    }

    m_loopInMarker->paint(painter);
    m_loopOutMarker->paint(painter);

    if (notation()->viewMode() == engraving::LayoutMode::LINE) {
        ContinuousPanel::NotationViewContext nvCtx;
        nvCtx.xOffset = m_matrix.dx();
        nvCtx.yOffset = m_matrix.dy();
        nvCtx.scaling = currentScaling();
        nvCtx.leftInset = safeViewRect().left();
        nvCtx.viewportLogicalRect = viewport();
        nvCtx.fromLogical = [this](const PointF& pos) -> PointF { return fromLogical(pos); };
        m_continuousPanel->paint(*painter, nvCtx);
    }
}

void AbstractNotationPaintView::setTileCacheEnabled(bool enabled)
{
    if (enabled && qEnvironmentVariableIntValue("MUSESCORE_DISABLE_TILE_CACHE") != 0) {
        enabled = false;
    }

    if (m_tileCacheEnabled == enabled) {
        return;
    }

    m_tileCacheEnabled = enabled;
    invalidateScoreCache();
    update();
}

void AbstractNotationPaintView::invalidateScoreCache()
{
    m_tileCache.bumpStyleEpoch();
    m_cachedContentRectValid = false;
    m_isInteractiveZoom = false;
    m_zoomSettleTimer.stop();
    if (const INotationElementsPtr elements = notationElements()) {
        if (const engraving::Score* score = elements->msScore()) {
            m_lastScoreVisualRevision = score->visualRevision();
            m_hasScoreVisualRevision = true;
        }
    }
    if (m_continuousPanel) {
        m_continuousPanel->invalidate();
    }
}

bool AbstractNotationPaintView::syncScoreVisualRevision()
{
    const INotationElementsPtr elements = notationElements();
    const engraving::Score* score = elements ? elements->msScore() : nullptr;
    if (!score) {
        return false;
    }

    const uint64_t rev = score->visualRevision();
    if (!m_hasScoreVisualRevision) {
        m_lastScoreVisualRevision = rev;
        m_hasScoreVisualRevision = true;
        return false;
    }

    if (rev == m_lastScoreVisualRevision) {
        return false;
    }

    invalidateScoreCache();
    return true;
}

void AbstractNotationPaintView::invalidateSelectionTiles()
{
    if (!m_tileCacheEnabled) {
        return;
    }

    if (m_prevSelectionWasFull) {
        m_tileCache.invalidateAll();
        m_prevSelectionWasFull = false;
        m_prevSelectionRects.clear();
    } else {
        for (const RectF& prevRect : m_prevSelectionRects) {
            m_tileCache.invalidateRect(prevRect);
        }
        m_prevSelectionRects.clear();
    }

    const INotationSelectionPtr sel = notationSelection();
    if (!sel || sel->isNone()) {
        return;
    }

    // Range selections (including Cmd+A Select All) highlight full measures/systems as well as
    // attached stems, slurs, text, titles, and frames that can extend far outside staff strips.
    // Always use full cache invalidation and remember to clear all tiles upon deselection.
    if (sel->isRange()) {
        m_prevSelectionWasFull = true;
        m_tileCache.invalidateAll();
        return;
    }

    const std::vector<EngravingItem*>& elements = sel->elements();
    if (elements.size() > 16) {
        m_prevSelectionWasFull = true;
        m_tileCache.invalidateAll();
        return;
    }

    const double spatium = (notationElements() && notationElements()->msScore())
                           ? notationElements()->msScore()->style().spatium() : 20.0;
    const double pad = spatium * 4.0;

    auto fallbackToFullInvalidation = [this]() {
        m_prevSelectionRects.clear();
        m_prevSelectionWasFull = true;
        m_tileCache.invalidateAll();
    };

    auto invalidateElementRect = [&](const RectF& rect) -> bool {
        if (!rect.isValid() || rect.isEmpty()) {
            fallbackToFullInvalidation();
            return false;
        }
        const RectF padded = rect.adjusted(-pad, -pad, pad, pad);
        m_prevSelectionRects.push_back(padded);
        m_tileCache.invalidateRect(padded);
        return true;
    };

    for (const EngravingItem* el : elements) {
        if (!el) {
            continue;
        }

        // Selecting a single SpannerSegment cascades selection to all sibling segments
        // across systems/pages via Spanner::setSelected().
        if (el->isSpannerSegment() || el->isSpanner()) {
            const engraving::Spanner* spanner = el->isSpannerSegment()
                                                ? engraving::toSpannerSegment(el)->spanner()
                                                : engraving::toSpanner(el);
            if (!spanner || spanner->spannerSegments().empty() || spanner->spannerSegments().size() > 16) {
                fallbackToFullInvalidation();
                return;
            }
            for (const engraving::SpannerSegment* seg : spanner->spannerSegments()) {
                if (!seg || !invalidateElementRect(seg->canvasBoundingRect())) {
                    return;
                }
            }
            continue;
        }

        RectF r = el->canvasBoundingRect();
        if (el->isNote() || el->isSoundFlag()) {
            if (const EngravingItem* parent = el->parentItem()) {
                const RectF pr = parent->canvasBoundingRect();
                if (pr.isValid() && !pr.isEmpty()) {
                    r = (r.isValid() && !r.isEmpty()) ? r.united(pr) : pr;
                }
            }
        }
        if (!invalidateElementRect(r)) {
            return;
        }
    }
}

QSGNode* AbstractNotationPaintView::updatePaintNode(QSGNode* oldNode, UpdatePaintNodeData* data)
{
    if (!m_tileCacheEnabled) {
        return QuickPaintedView::updatePaintNode(oldNode, data);
    }

    QQuickWindow* win = window();
    if (!win) {
        return oldNode;
    }

    syncScoreVisualRevision();

    ScoreTileCache::SyncParams params;
    params.isInited = isInited();
    params.viewWidth = width();
    params.viewHeight = height();
    params.dpr = win->effectiveDevicePixelRatio();
    params.scaling = currentScaling();
    params.tx = m_matrix.dx();
    params.ty = m_matrix.dy();
    params.mipmapEnabled = mipmap();
    params.interactiveZoom = m_isInteractiveZoom;

    // Background mode & colors (exact parity with paintBackground)
    const QPixmap& wallpaper = configuration()->backgroundWallpaper();
    if (configuration()->backgroundUseColor() || wallpaper.isNull()) {
        const QColor color = configuration()->backgroundColor();
        const QMap<ThemeStyleKey, QVariant>& themeValues = uiConfiguration()->currentTheme().values;
        const QColor themeColor(themeValues.value(CANVAS_BACKGROUND_COLOR).toString());
        const QColor themeGradientColor(themeValues.value(CANVAS_BACKGROUND_GRADIENT_COLOR).toString());

        if (themeGradientColor.isValid() && color == themeColor) {
            params.bgMode = ScoreTileCache::BackgroundMode::Gradient;
            params.bgColorTop = color;
            params.bgColorBottom = themeGradientColor;
        } else {
            params.bgMode = ScoreTileCache::BackgroundMode::Solid;
            params.bgColorTop = color;
        }
    } else {
        params.bgMode = ScoreTileCache::BackgroundMode::Wallpaper;
        params.bgWallpaper = wallpaper;
    }

    if (params.isInited) {
        if (const INotationElementsPtr elements = notationElements()) {
            const auto& pages = elements->pages();
            params.pageRects.reserve(pages.size());
            for (const Page* page : pages) {
                if (page) {
                    params.pageRects.push_back(page->ldata()->bbox().translated(page->pos()));
                }
            }
        }

        const bool isPrinting = publishMode() || m_inputController->readonly();
        params.paintScoreTile = [this, isPrinting](muse::draw::Painter* painter, const RectF& tileLogicalRect) {
            notation()->painting()->paintScoreOnly(painter, tileLogicalRect, isPrinting);
        };

        const ui::UiContext uiCtx = uiContextResolver()->currentUiContext();
        const bool isOnNotationPage = uiCtx == ui::UiCtxProjectOpened || uiCtx == ui::UiCtxProjectFocused;
        const INotationNoteInputPtr noteInput = notationNoteInput();
        const bool hasNoteInputOverlay = noteInput && noteInput->isNoteInputMode() && isOnNotationPage;
        const bool hasLoopOverlay = (m_loopInMarker && m_loopInMarker->visible())
                                    || (m_loopOutMarker && m_loopOutMarker->visible());
        const bool hasOverScore = hasPaintOverScore();
        const INotationInteractionPtr interaction = notationInteraction();
        const bool hasInteractionOverlay = !isPrinting && interaction && interaction->hasActiveVisualOverlay();

        const bool usesRuler = hasNoteInputOverlay && noteInput->usingNoteInputMethod(NoteInputMethod::BY_DURATION)
                               && !configuration()->useNoteInputCursorInInputByDuration();

        params.hasActiveOverlay = hasInteractionOverlay || hasOverScore || hasNoteInputOverlay || hasLoopOverlay;
        params.isTextEditing = !isPrinting && interaction && interaction->isTextEditingStarted();

        if (params.hasActiveOverlay) {
            // Only the part of the view where something is drawn; an empty rect stands for the whole view
            RectF overlayRect;
            bool isRectKnown = !hasOverScore && !usesRuler;
            auto unitePart = [&overlayRect, &isRectKnown](const RectF& part) {
                if (!part.isValid() || part.isEmpty()) {
                    isRectKnown = false;
                    return;
                }
                overlayRect = overlayRect.isValid() ? overlayRect.united(part) : part;
            };

            if (hasInteractionOverlay) {
                unitePart(interaction->activeOverlayLogicalRect());
            }

            if (hasNoteInputOverlay) {
                // The marks of the strings of a tablature go beyond the cursor
                const RectF cursor = noteInput->cursorRect();
                const double pad = std::max(cursor.width(), cursor.height());
                unitePart(cursor.isValid() ? cursor.adjusted(-pad, -pad, pad, pad) : RectF());
            }

            for (const LoopMarker* marker : { m_loopInMarker.get(), m_loopOutMarker.get() }) {
                if (marker && marker->visible()) {
                    unitePart(marker->paintedRect());
                }
            }

            if (isRectKnown) {
                params.overlayLogicalRect = overlayRect;
            }

            params.paintOverlay = [this, isPrinting, isOnNotationPage](muse::draw::Painter* painter, const RectF&) {
                if (!isPrinting) {
                    notation()->painting()->paintInteraction(painter);
                }

                paintOverScore(painter);

                const INotationNoteInputPtr ni = notationNoteInput();
                if (ni && ni->isNoteInputMode() && isOnNotationPage) {
                    if (ni->usingNoteInputMethod(NoteInputMethod::BY_DURATION)
                        && !configuration()->useNoteInputCursorInInputByDuration()) {
                        m_ruler->paint(painter, ni->state());
                    } else {
                        m_noteInputCursor->paint(painter);
                    }
                }

                m_loopInMarker->paint(painter);
                m_loopOutMarker->paint(painter);
            };
        }

        if (notation()->viewMode() == engraving::LayoutMode::LINE) {
            ContinuousPanel::NotationViewContext nvCtx;
            nvCtx.xOffset = m_matrix.dx();
            nvCtx.yOffset = m_matrix.dy();
            nvCtx.scaling = currentScaling();
            nvCtx.leftInset = safeViewRect().left();
            nvCtx.dpr = params.dpr;
            nvCtx.interactiveZoom = m_isInteractiveZoom;
            nvCtx.viewportLogicalRect = viewport();
            nvCtx.fromLogical = [this](const PointF& pos) -> PointF { return fromLogical(pos); };
            params.continuousPanel = m_continuousPanel->prepareSurface(nvCtx);
        }
    }

    QSGNode* result = m_tileCache.sync(oldNode, win, params);
    if (m_tileCache.hadVisualChange()) {
        notifyPaintRevision();
    }
    if (m_tileCache.needsMoreFrames()) {
        QMetaObject::invokeMethod(this, [this]() {
            if (m_tileCacheEnabled) {
                QQuickItem::update();
            }
        }, Qt::QueuedConnection);
    }
    return result;
}

void AbstractNotationPaintView::onNotationSetup()
{
    TRACEFUNC;
    if (m_hasPinnedNotation) {
        watchPinnedNotationLifetime();
        applyNotation(m_pinnedNotation.lock());
    } else {
        onCurrentNotationChanged();
    }
    onPlayingChanged();

    globalContext()->currentNotationChanged().onNotify(this, [this]() {
        onCurrentNotationChanged();
    });

    globalContext()->currentMasterNotationChanged().onNotify(this, [this]() {
        if (m_hasPinnedNotation && !isPinnedNotationStillValid()) {
            applyNotation(nullptr);
            emit pinnedNotationInvalidated();
        }
    });

    playbackController()->isPlayingChanged().onNotify(this, [this]() {
        onPlayingChanged();
    });

    playbackController()->currentPlaybackPositionChanged().onReceive(this, [this](audio::secs_t, midi::tick_t tick) {
        movePlaybackCursor(tick);
    });

    configuration()->foregroundChanged().onNotify(this, [this]() {
        invalidateScoreCache();
        scheduleRedraw();
    });

    configuration()->isLedgerGuidesVisibleChanged().onNotify(this, [this]() {
        invalidateScoreCache();
        scheduleRedraw();
    });

    configuration()->noteSpacingToolChanged().onNotify(this, [this]() {
        scheduleRedraw();
    });

    //! NOTE The ledger guides are shown in the Engrave mode only, which is another page with this same view
    interactive()->currentUri().ch.onReceive(this, [this](const muse::Uri&) {
        if (configuration()->isLedgerGuidesVisible()) {
            invalidateScoreCache();
        }
        if (configuration()->isLedgerGuidesVisible() || configuration()->isNoteSpacingToolSelected()) {
            scheduleRedraw();
        }
    });

    uiConfiguration()->currentThemeChanged().onNotify(this, [this]() {
        invalidateScoreCache();
        scheduleRedraw();
    });

    engravingConfiguration()->debuggingOptionsChanged().onNotify(this, [this]() {
        invalidateScoreCache();
        scheduleRedraw();
    });

    engravingConfiguration()->scoreInversionChanged().onNotify(this, [this]() {
        invalidateScoreCache();
        scheduleRedraw();
    });

    configuration()->colorNotesOutsideOfUsablePitchRangeChanged().onReceive(this, [this](bool) {
        invalidateScoreCache();
        scheduleRedraw();
    });

    configuration()->warnGuitarBendsChanged().onReceive(this, [this](bool) {
        invalidateScoreCache();
        scheduleRedraw();
    });

    configuration()->useNoteInputCursorInInputByDurationChanged().onNotify(this, [this]() {
        scheduleRedraw();
    });

    engravingConfiguration()->formattingColorChanged().onReceive(this, [this](const muse::draw::Color&) {
        invalidateScoreCache();
        scheduleRedraw();
    });

    engravingConfiguration()->invisibleColorChanged().onReceive(this, [this](const muse::draw::Color&) {
        invalidateScoreCache();
        scheduleRedraw();
    });

    engravingConfiguration()->unlinkedColorChanged().onReceive(this, [this](const muse::draw::Color&) {
        invalidateScoreCache();
        scheduleRedraw();
    });

    engravingConfiguration()->frameColorChanged().onReceive(this, [this](const muse::draw::Color&) {
        invalidateScoreCache();
        scheduleRedraw();
    });
}

void AbstractNotationPaintView::paintBackground(const RectF& rect, muse::draw::Painter* painter, QPainter* qp)
{
    TRACEFUNC;

    const QPixmap& wallpaper = configuration()->backgroundWallpaper();

    if (configuration()->backgroundUseColor() || wallpaper.isNull()) {
        const QColor color = configuration()->backgroundColor();

        //! NOTE The theme (skin) can ask for a gradient, it is used until the user chooses a color
        const QMap<ThemeStyleKey, QVariant>& themeValues = uiConfiguration()->currentTheme().values;
        const QColor themeColor(themeValues.value(CANVAS_BACKGROUND_COLOR).toString());
        const QColor themeGradientColor(themeValues.value(CANVAS_BACKGROUND_GRADIENT_COLOR).toString());

        if (themeGradientColor.isValid() && color == themeColor) {
            QLinearGradient gradient(0.0, 0.0, 0.0, height());
            gradient.setColorAt(0.0, color);
            gradient.setColorAt(1.0, themeGradientColor);
            qp->fillRect(rect.toQRectF(), gradient);
        } else {
            painter->fillRect(rect, color);
        }
    } else {
        painter->drawTiledPixmap(rect, wallpaper, rect.topLeft() - PointF(m_matrix.m31(), m_matrix.m32()));
    }
}

PointF AbstractNotationPaintView::canvasCenter() const
{
    TRACEFUNC;
    RectF canvasRect = m_matrix.map(notationContentRect());

    qreal canvasWidth = canvasRect.width();
    qreal canvasHeight = canvasRect.height();

    const RectF safe = safeViewRect();
    qreal x = safe.left() + (safe.width() - canvasWidth) / 2.0;
    qreal y = safe.top() + (safe.height() - canvasHeight) / 2.0;

    return toLogical(PointF(x, y));
}

std::pair<qreal, qreal> AbstractNotationPaintView::constraintCanvas(qreal dx, qreal dy) const
{
    TRACEFUNC;
    RectF scrollableArea = scrollableAreaRect();
    RectF viewport = this->viewport();

    // horizontal
    {
        qreal newLeft = viewport.left() - dx;
        if (viewport.width() > scrollableArea.width()) {
            newLeft = scrollableArea.center().x() - viewport.width() / 2;
        } else {
            newLeft = qBound(scrollableArea.left(), newLeft, scrollableArea.right() - viewport.width());
        }
        dx = viewport.left() - newLeft;
    }

    // vertical
    {
        qreal newTop = viewport.top() - dy;
        if (viewport.height() > scrollableArea.height()) {
            newTop = scrollableArea.center().y() - viewport.height() / 2;
        } else {
            newTop = qBound(scrollableArea.top(), newTop, scrollableArea.bottom() - viewport.height());
        }
        dy = viewport.top() - newTop;
    }

    return { dx, dy };
}

QVariant AbstractNotationPaintView::matrix() const
{
    return Transform::toQTransform(m_matrix);
}

PointF AbstractNotationPaintView::viewportTopLeft() const
{
    return toLogical(safeViewRect().topLeft());
}

RectF AbstractNotationPaintView::viewport() const
{
    return toLogical(safeViewRect());
}

QRectF AbstractNotationPaintView::viewport_property() const
{
    return viewport().toQRectF();
}

RectF AbstractNotationPaintView::notationContentRect() const
{
    TRACEFUNC;
    if (!notationElements()) {
        return RectF();
    }

    if (m_cachedContentRectValid) {
        return m_cachedContentRect;
    }

    RectF result;
    for (const Page* page: notationElements()->pages()) {
        result.unite(page->ldata()->bbox().translated(page->pos()));
    }

    if (!result.isEmpty()) {
        m_cachedContentRect = result;
        m_cachedContentRectValid = true;
    }

    return result;
}

RectF AbstractNotationPaintView::scrollableAreaRect() const
{
    TRACEFUNC;
    RectF viewport = this->viewport();
    qreal overscrollFactor = configuration()->isLimitCanvasScrollArea() ? 0.0 : SCROLL_LIMIT_OFF_OVERSCROLL_FACTOR;

    qreal overscrollX = viewport.width() * overscrollFactor;
    qreal overscrollY = viewport.height() * overscrollFactor;

    return notationContentRect().adjusted(-overscrollX, -overscrollY, overscrollX, overscrollY);
}

qreal AbstractNotationPaintView::horizontalScrollableSize() const
{
    TRACEFUNC;
    RectF viewport = this->viewport();
    RectF contentRect = notationContentRect();

    qreal left = std::min(contentRect.left(), viewport.left());
    qreal right = std::max(contentRect.right(), viewport.right());

    qreal size = 0;
    if ((left < 0) && (right > 0)) {
        size = std::abs(left) + right;
    } else {
        size = std::abs(right) - std::abs(left);
    }

    return size;
}

qreal AbstractNotationPaintView::verticalScrollableSize() const
{
    TRACEFUNC;
    RectF viewport = this->viewport();
    RectF contentRect = notationContentRect();

    qreal top = std::min(contentRect.top(), viewport.top());
    qreal bottom = std::max(contentRect.bottom(), viewport.bottom());

    qreal size = 0;
    if ((top < 0) && (bottom > 0)) {
        size = std::abs(top) + bottom;
    } else {
        size = std::abs(bottom) - std::abs(top);
    }

    return size;
}

qreal AbstractNotationPaintView::horizontalScrollbarSize() const
{
    TRACEFUNC;
    RectF viewport = this->viewport();
    RectF contentRect = notationContentRect();

    if (viewport.left() < contentRect.left()
        && viewport.right() > contentRect.right()) {
        return 0;
    }

    qreal scrollableWidth = horizontalScrollableSize();
    if (qFuzzyIsNull(scrollableWidth)) {
        return 0;
    }

    return viewport.width() / scrollableWidth;
}

qreal AbstractNotationPaintView::verticalScrollbarSize() const
{
    TRACEFUNC;
    RectF viewport = this->viewport();
    RectF contentRect = notationContentRect();

    if (viewport.top() < contentRect.top()
        && viewport.bottom() > contentRect.bottom()) {
        return 0;
    }

    qreal scrollableHeight = verticalScrollableSize();
    if (qFuzzyIsNull(scrollableHeight)) {
        return 0;
    }

    return viewport.height() / scrollableHeight;
}

qreal AbstractNotationPaintView::startHorizontalScrollPosition() const
{
    TRACEFUNC;
    RectF viewport = this->viewport();
    RectF contentRect = notationContentRect();

    if (!viewport.isValid() || !contentRect.isValid()) {
        return 0.0;
    }

    return (viewport.left() - contentRect.left()) / contentRect.width();
}

qreal AbstractNotationPaintView::startVerticalScrollPosition() const
{
    TRACEFUNC;
    RectF viewport = this->viewport();
    RectF contentRect = notationContentRect();

    if (!viewport.isValid() || !contentRect.isValid()) {
        return 0.0;
    }

    return (viewport.top() - contentRect.top()) / contentRect.height();
}

bool AbstractNotationPaintView::adjustCanvasPosition(const RectF& logicRect, bool adjustVertically)
{
    TRACEFUNC;

    RectF viewRect = viewport();

    double viewArea = viewRect.width() * viewRect.height();
    double logicRectArea = logicRect.width() * logicRect.height();

    if (viewArea < logicRectArea) {
        return false;
    }

    if (viewRect.contains(logicRect)) {
        return false;
    }

    constexpr int BORDER_SPACING_RATIO = 3;

    double _spatium = notationStyle()->styleValue(StyleId::spatium).toDouble();
    qreal border = _spatium * BORDER_SPACING_RATIO;

    PointF pos = viewRect.topLeft();
    PointF oldPos = pos;

    RectF showRect = logicRect;

    if (showRect.left() < viewRect.left()) {
        pos.setX(showRect.left() - border);
    } else if (showRect.left() > viewRect.right()) {
        pos.setX(showRect.right() - viewRect.width() + border);
    } else if (viewRect.width() >= showRect.width() && showRect.right() > viewRect.right()) {
        pos.setX(showRect.left() - border);
    }

    if (adjustVertically) {
        if (showRect.top() < viewRect.top() && showRect.bottom() < viewRect.bottom()) {
            pos.setY(showRect.top() - border);
        } else if (showRect.top() > viewRect.bottom()) {
            pos.setY(showRect.bottom() - viewRect.height() + border);
        } else if (viewRect.height() >= showRect.height() && showRect.bottom() > viewRect.bottom()) {
            pos.setY(showRect.top() - border);
        }
    }

    pos = alignToCurrentPageBorder(showRect, pos);

    if (pos == oldPos) {
        return false;
    }

    return moveCanvasToPosition(pos);
}

bool AbstractNotationPaintView::adjustCanvasPositionSmoothPan(const RectF& cursorRect)
{
    RectF viewRect = viewport();
    PointF pos(cursorRect.x() - (viewRect.width() / 2), viewRect.y());

    if (!viewport().intersects(cursorRect)) {
        pos.setY(cursorRect.y() - (viewRect.height() / 2));
    }

    return moveCanvasToPosition(pos);
}

bool AbstractNotationPaintView::ensureViewportInsideScrollableArea()
{
    TRACEFUNC;

    if (!m_notation) {
        return false;
    }

    auto [dx, dy] = constraintCanvas(0, 0);
    if (qFuzzyIsNull(dx) && qFuzzyIsNull(dy)) {
        return false;
    }

    Transform oldMatrix = m_matrix;
    m_matrix.translate(dx, dy);
    onMatrixChanged(oldMatrix, m_matrix, false);
    return true;
}

bool AbstractNotationPaintView::moveCanvasToPosition(const PointF& logicPos)
{
    TRACEFUNC;

    PointF viewTopLeft = viewportTopLeft();
    Transform oldMatrix = m_matrix;
    if (doMoveCanvas(viewTopLeft.x() - logicPos.x(), viewTopLeft.y() - logicPos.y())) {
        onMatrixChanged(oldMatrix, m_matrix, false);
        return true;
    }

    return false;
}

bool AbstractNotationPaintView::moveCanvas(qreal dx, qreal dy)
{
    TRACEFUNC;

    Transform oldMatrix = m_matrix;
    bool moved = doMoveCanvas(dx, dy);

    if (moved) {
        onMatrixChanged(oldMatrix, m_matrix, false);

        m_autoScrollEnabled = false;
        m_enableAutoScrollTimer.start(2000);

        hideElementPopup();
    }

    return moved;
}

bool AbstractNotationPaintView::doMoveCanvas(qreal dx, qreal dy)
{
    if (!m_notation) {
        return false;
    }

    if (qFuzzyIsNull(dx) && qFuzzyIsNull(dy)) {
        return false;
    }

    auto [correctedDX, correctedDY] = constraintCanvas(dx, dy);
    if (qFuzzyIsNull(correctedDX) && qFuzzyIsNull(correctedDY)) {
        return false;
    }

    m_matrix.translate(correctedDX, correctedDY);

    return true;
}

void AbstractNotationPaintView::scheduleRedraw(const muse::RectF& rect)
{
    if (m_tileCacheEnabled) {
        QQuickItem::update();
    } else {
        QRect qrect = correctDrawRect(rect).toQRect();
        update(qrect);
    }
    bumpContentRevision();
}

void AbstractNotationPaintView::bumpContentRevision()
{
    ++m_contentRevision;
    emit contentRevisionChanged();
}

int AbstractNotationPaintView::contentRevision() const
{
    return m_contentRevision;
}

RectF AbstractNotationPaintView::correctDrawRect(const RectF& rect) const
{
    if (!rect.isValid() || rect.isNull()) {
        return RectF(0, 0, width(), height());
    }

    return rect;
}

void AbstractNotationPaintView::moveCanvasVertical(qreal dy)
{
    moveCanvas(0, dy);
}

void AbstractNotationPaintView::moveCanvasHorizontal(qreal dx)
{
    moveCanvas(dx, 0);
}

qreal AbstractNotationPaintView::currentScaling() const
{
    return m_matrix.m11();
}

bool AbstractNotationPaintView::isMatrixInited() const
{
    return notation() && notation()->viewState()->isMatrixInited();
}

void AbstractNotationPaintView::setMatrixInited(bool inited)
{
    if (!notation()) {
        return;
    }

    notation()->viewState()->setMatrixInited(inited);
}

ZoomType AbstractNotationPaintView::zoomType() const
{
    return notation() ? notation()->viewState()->zoomType().val : ZoomType::Percentage;
}

void AbstractNotationPaintView::setZoomType(ZoomType type)
{
    if (!notation()) {
        return;
    }

    notation()->viewState()->setZoomType(type);
}

void AbstractNotationPaintView::setScaling(qreal scaling, const PointF& pos, bool overrideZoomType)
{
    TRACEFUNC;

    if (!m_notation) {
        return;
    }

    hideElementPopup();

    qreal currentScaling = this->currentScaling();

    IF_ASSERT_FAILED(!qFuzzyIsNull(scaling)) {
        return;
    }

    if (qFuzzyCompare(currentScaling, scaling)) {
        return;
    }

    if (qFuzzyIsNull(currentScaling)) {
        currentScaling = 1;
    }

    qreal deltaScaling = scaling / currentScaling;
    scale(deltaScaling, pos, overrideZoomType);
}

bool AbstractNotationPaintView::glideZoomSteps() const
{
    return m_glideZoomSteps;
}

void AbstractNotationPaintView::setGlideZoomSteps(bool glide)
{
    if (m_glideZoomSteps == glide) {
        return;
    }

    m_glideZoomSteps = glide;
    emit glideZoomStepsChanged();
}

bool AbstractNotationPaintView::canGlideZoom() const
{
    return m_glideZoomSteps && m_tileCacheEnabled && isVisible() && window() && window()->isExposed();
}

qreal AbstractNotationPaintView::targetScaling() const
{
    return m_zoomGlide.isActive ? m_zoomGlide.targetScaling : currentScaling();
}

void AbstractNotationPaintView::glideToScaling(qreal scaling, const PointF& pos, bool overrideZoomType)
{
    if (!m_notation || !canGlideZoom() || currentScaling() <= 0.0 || scaling <= 0.0) {
        stopZoomGlide();
        setScaling(scaling, pos, overrideZoomType);
        return;
    }

    if (qFuzzyCompare(targetScaling(), scaling)) {
        return;
    }

    hideElementPopup();

    const double velocity = m_zoomGlide.isActive ? m_zoomGlide.motion.velocity : 0.0;

    m_zoomGlide.isActive = true;
    m_zoomGlide.targetScaling = scaling;
    m_zoomGlide.pos = pos;
    m_zoomGlide.overrideZoomType = overrideZoomType;
    m_zoomGlide.startMatrix = m_matrix;
    m_zoomGlide.shownMatrix = m_matrix;

    m_zoomGlide.motion.response = ZOOM_GLIDE_RESPONSE;
    m_zoomGlide.motion.damping = 1.0;
    m_zoomGlide.motion.value = std::log(currentScaling());
    m_zoomGlide.motion.velocity = velocity;
    m_zoomGlide.motion.target = std::log(scaling);

    m_zoomGlideTicker.run();
}

void AbstractNotationPaintView::advanceZoomGlide(double sec)
{
    if (!m_zoomGlide.isActive) {
        return;
    }

    //! NOTE Something else has set the zoom (a pinch, a page which fits the view): it has the last word
    if (!m_notation || !muse::RealIsEqual(m_matrix.m11(), m_zoomGlide.shownMatrix.m11())) {
        stopZoomGlide();
        return;
    }

    //! NOTE The canvas has been scrolled on the way
    if (!(m_matrix == m_zoomGlide.shownMatrix)) {
        m_zoomGlide.startMatrix = m_matrix;
    }

    m_zoomGlide.motion.advance(std::min(sec, muse::uicomponents::SpringMotion::MAX_FRAME_SEC));

    const bool isLast = m_zoomGlide.motion.isSettled(ZOOM_GLIDE_EPSILON);
    const qreal scaling = isLast ? m_zoomGlide.targetScaling : std::exp(m_zoomGlide.motion.value);

    const Transform oldMatrix = m_matrix;
    m_matrix = m_zoomGlide.startMatrix;

    const PointF pointBeforeScaling = toLogical(m_zoomGlide.pos);
    const qreal factor = scaling / m_matrix.m11();
    m_matrix.scale(factor, factor);
    const PointF pointAfterScaling = toLogical(m_zoomGlide.pos);

    doMoveCanvas(pointAfterScaling.x() - pointBeforeScaling.x(), pointAfterScaling.y() - pointBeforeScaling.y());

    const bool overrideZoomType = m_zoomGlide.overrideZoomType;
    if (isLast) {
        stopZoomGlide();
    }

    onMatrixChanged(oldMatrix, m_matrix, overrideZoomType);
    m_zoomGlide.shownMatrix = m_matrix;

    if (isLast) {
        settleZoom();
    }
}

void AbstractNotationPaintView::stopZoomGlide()
{
    m_zoomGlide.isActive = false;
    m_zoomGlideTicker.stop();
}

void AbstractNotationPaintView::scale(qreal factor, const PointF& pos, bool overrideZoomType)
{
    TRACEFUNC;

    if (!m_notation) {
        return;
    }

    if (qFuzzyCompare(factor, 1.0)) {
        return;
    }

    PointF pointBeforeScaling = toLogical(pos);

    Transform oldMatrix = m_matrix;
    m_matrix.scale(factor, factor);

    PointF pointAfterScaling = toLogical(pos);

    qreal dx = pointAfterScaling.x() - pointBeforeScaling.x();
    qreal dy = pointAfterScaling.y() - pointBeforeScaling.y();

    doMoveCanvas(dx, dy);

    onMatrixChanged(oldMatrix, m_matrix, overrideZoomType);
}

void AbstractNotationPaintView::pinchToZoom(qreal scaleFactor, const QPointF& pos)
{
    if (isInited()) {
        m_inputController->pinchToZoom(scaleFactor, pos);
    }
}

void AbstractNotationPaintView::wheelEvent(QWheelEvent* event)
{
    TRACEFUNC;
    if (isInited()) {
        m_inputController->wheelEvent(event);
    }
}

void AbstractNotationPaintView::forceFocusIn()
{
    TRACEFUNC;
    setFocus(true);
    emit activeFocusRequested();
    forceActiveFocus();
}

void AbstractNotationPaintView::onContextMenuIsOpenChanged(bool open)
{
    m_isContextMenuOpen = open;
}

void AbstractNotationPaintView::onElementPopupIsOpenChanged(const PopupModelType& popupType)
{
    m_currentElementPopupType = popupType;
}

void AbstractNotationPaintView::mousePressEvent(QMouseEvent* event)
{
    TRACEFUNC;
    forceFocusIn();

    if (isInited() && isContextMenuTriggerPress(event)) {
        m_allowNextMouseContextMenu = true;
        m_lastContextMenuPressPos = event->position();
    } else {
        m_allowNextMouseContextMenu = false;
    }

    if (isInited()) {
        m_inputController->mousePressEvent(event);
    }
}

void AbstractNotationPaintView::mouseMoveEvent(QMouseEvent* event)
{
    TRACEFUNC;
    if (isInited()) {
        m_inputController->mouseMoveEvent(event);
    }
}

void AbstractNotationPaintView::mouseDoubleClickEvent(QMouseEvent* event)
{
    TRACEFUNC;
    forceFocusIn();

    if (isInited()) {
        m_inputController->mouseDoubleClickEvent(event);
    }
}

void AbstractNotationPaintView::mouseReleaseEvent(QMouseEvent* event)
{
    if (isInited()) {
        m_inputController->mouseReleaseEvent(event);
    }
}

void AbstractNotationPaintView::hoverMoveEvent(QHoverEvent* event)
{
    if (isInited()) {
        m_inputController->hoverMoveEvent(event);
    }
}

void AbstractNotationPaintView::focusOutEvent(QFocusEvent* event)
{
    m_allowNextMouseContextMenu = false;
    QQuickPaintedItem::focusOutEvent(event);
}

bool AbstractNotationPaintView::shortcutOverride(QKeyEvent* event)
{
    if (isInited()) {
        return m_inputController->shortcutOverrideEvent(event);
    }

    return false;
}

void AbstractNotationPaintView::keyPressEvent(QKeyEvent* event)
{
    if (isInited()) {
        m_inputController->keyPressEvent(event);
    }

    if (event->key() == m_lastAcceptedKey) {
        // required to prevent Qt-Quick from changing focus on tab
        m_lastAcceptedKey = -1;
    }

    return;
}

void AbstractNotationPaintView::keyReleaseEvent(QKeyEvent* event)
{
    if (isInited()) {
        m_inputController->keyReleaseEvent(event);
    }
}

bool AbstractNotationPaintView::event(QEvent* event)
{
    if (!isInited()) {
        return QQuickPaintedItem::event(event);
    }

    QEvent::Type eventType = event->type();
    auto keyEvent = dynamic_cast<QKeyEvent*>(event);

    bool isContextMenuEvent = ((eventType == QEvent::ShortcutOverride && keyEvent->key() == Qt::Key_Menu)
                               || eventType == QEvent::Type::ContextMenu) && hasFocus();

    if (isContextMenuEvent) {
        QContextMenuEvent* contextMenuEvent = dynamic_cast<QContextMenuEvent*>(event);
        if (contextMenuEvent && contextMenuEvent->reason() == QContextMenuEvent::Mouse) {
            const bool hadPress = m_allowNextMouseContextMenu;
            const QPointF pressPos = m_lastContextMenuPressPos;
            m_allowNextMouseContextMenu = false;

            const QPointF eventPos = (!contextMenuEvent->globalPos().isNull() || window() != nullptr)
                                     ? mapFromGlobal(contextMenuEvent->globalPos())
                                     : QPointF(contextMenuEvent->pos());

            // In Qt 6.9+, QContextMenuEvent bypasses QML MouseArea overlays above a full-bleed
            // view; ignore mouse context menu events unless this view received the triggering press.
            if (!hadPress || (eventPos - pressPos).manhattanLength() > MAX_CONTEXT_MENU_PRESS_DRIFT_PX) {
                contextMenuEvent->ignore();
                return false;
            }

            if (m_inputController->ignoreNextMouseContextMenuEvent()) {
                return true;
            }

            showContextMenu(m_inputController->selectionType(), eventPos);
            return true;
        }

        QPointF pos = contextMenuEvent && !contextMenuEvent->pos().isNull()
                      ? mapFromGlobal(contextMenuEvent->globalPos())
                      : fromLogical(m_inputController->selectionElementPos()).toQPointF();
        showContextMenu(m_inputController->selectionType(), pos);
        return true;
    }

    if (eventType == QEvent::Type::ShortcutOverride) {
        bool shouldOverrideShortcut = shortcutOverride(keyEvent);

        if (shouldOverrideShortcut) {
            m_lastAcceptedKey = keyEvent->key();
            keyEvent->accept();
            return true;
        }
    }

    return QQuickPaintedItem::event(event);
}

void AbstractNotationPaintView::inputMethodEvent(QInputMethodEvent* event)
{
    if (isInited()) {
        m_inputController->inputMethodEvent(event);
    }
}

QVariant AbstractNotationPaintView::inputMethodQuery(Qt::InputMethodQuery query) const
{
    if (isInited() && m_inputController->canHandleInputMethodQuery(query)) {
        return m_inputController->inputMethodQuery(query);
    }

    return QQuickPaintedItem::inputMethodQuery(query);
}

void AbstractNotationPaintView::dragEnterEvent(QDragEnterEvent* event)
{
    if (isInited()) {
        m_inputController->dragEnterEvent(event);
    }
}

void AbstractNotationPaintView::dragLeaveEvent(QDragLeaveEvent* event)
{
    if (isInited()) {
        m_inputController->dragLeaveEvent(event);
    }
}

void AbstractNotationPaintView::dragMoveEvent(QDragMoveEvent* event)
{
    if (isInited()) {
        m_inputController->dragMoveEvent(event);
    }
}

void AbstractNotationPaintView::dropEvent(QDropEvent* event)
{
    if (isInited()) {
        m_inputController->dropEvent(event);
    }
}

void AbstractNotationPaintView::setNotation(INotationPtr notation)
{
    m_notation = notation;

    if (m_loadCalled) {
        m_continuousPanel->setNotation(m_notation);
        m_playbackCursor->setNotation(m_notation);
        m_loopInMarker->setNotation(m_notation);
        m_loopOutMarker->setNotation(m_notation);
    }
}

void AbstractNotationPaintView::setReadonly(bool readonly)
{
    if (m_readonly == readonly) {
        return;
    }

    m_readonly = readonly;
    if (m_inputController) {
        m_inputController->setReadonly(m_readonly);
    }
    invalidateScoreCache();
}

void AbstractNotationPaintView::clear()
{
    Transform oldMatrix = m_matrix;
    m_matrix = Transform();
    m_previousHorizontalScrollPosition = 0;
    m_previousVerticalScrollPosition = 0;
    m_shadowNoteRect = RectF();
    m_allowNextMouseContextMenu = false;
    m_lastContextMenuPressPos = QPointF();
    m_pendingInsetZoomUpdate = false;
    m_deferredSafeRect = RectF();
    stopZoomGlide();
    m_isInteractiveZoom = false;
    m_zoomSettleTimer.stop();
    onMatrixChanged(oldMatrix, m_matrix, false);
}

qreal AbstractNotationPaintView::width() const
{
    return QQuickPaintedItem::width();
}

qreal AbstractNotationPaintView::height() const
{
    return QQuickPaintedItem::height();
}

RectF AbstractNotationPaintView::safeViewRect() const
{
    const qreal w = width();
    const qreal h = height();
    if (w <= 0.0 || h <= 0.0) {
        return RectF(0.0, 0.0, std::max<qreal>(0.0, w), std::max<qreal>(0.0, h));
    }

    const qreal l = std::clamp<qreal>(m_leftViewportInset, 0.0, w * 0.45);
    const qreal r = std::clamp<qreal>(m_rightViewportInset, 0.0, w * 0.45);
    const qreal t = std::clamp<qreal>(m_topViewportInset, 0.0, h * 0.45);
    const qreal b = std::clamp<qreal>(m_bottomViewportInset, 0.0, h * 0.45);
    return RectF(l, t, std::max<qreal>(1.0, w - l - r), std::max<qreal>(1.0, h - t - b));
}

PointF AbstractNotationPaintView::toLogical(const PointF& point) const
{
    return m_matrix.inverted().map(point);
}

PointF AbstractNotationPaintView::toLogical(const QPointF& point) const
{
    return toLogical(PointF::fromQPointF(point));
}

RectF AbstractNotationPaintView::toLogical(const RectF& rect) const
{
    return m_matrix.inverted().map(rect);
}

PointF AbstractNotationPaintView::fromLogical(const PointF& point) const
{
    return m_matrix.map(point);
}

RectF AbstractNotationPaintView::fromLogical(const RectF& rect) const
{
    return m_matrix.map(rect);
}

bool AbstractNotationPaintView::isInited() const
{
    if (qFuzzyIsNull(width()) || qFuzzyIsNull(height())) {
        return false;
    }

    return notation() != nullptr;
}

void AbstractNotationPaintView::onPlayingChanged()
{
    TRACEFUNC;

    if (!notationPlayback()) {
        return;
    }

    bool isPlaying = playbackController()->isPlaying();
    m_playbackCursor->setVisible(isPlaying);

    if (m_playbackCursorItem) {
        m_playbackCursorItem->setVisible(isPlaying);
    }

    m_autoScrollEnabled = true;
    m_enableAutoScrollTimer.stop();

    if (isPlaying) {
        audio::secs_t pos = globalContext()->playbackState()->playbackPosition();
        muse::midi::tick_t tick = notationPlayback()->secToTick(pos);
        movePlaybackCursor(tick);
        bumpContentRevision();
    } else {
        scheduleRedraw();
    }
}

void AbstractNotationPaintView::movePlaybackCursor(muse::midi::tick_t tick)
{
    TRACEFUNC;

    if (!notationPlayback()) {
        return;
    }

    RectF oldCursorRect = m_playbackCursor->rect();
    m_playbackCursor->move(tick);
    const RectF& newCursorRect = m_playbackCursor->rect();

    if (newCursorRect != oldCursorRect) {
        onPlaybackCursorRectChanged();
    }

    if (!m_playbackCursor->visible() || newCursorRect.isNull()) {
        return;
    }

    if (configuration()->isAutomaticallyPanEnabled()) {
        if ((notation()->viewMode() == engraving::LayoutMode::LINE) && configuration()->isSmoothPanning()
            && adjustCanvasPositionSmoothPan(newCursorRect)) {
            return;
        }

        if (m_autoScrollEnabled) {
            bool adjustVertically = needAdjustCanvasVerticallyWhilePlayback(newCursorRect);
            if (adjustCanvasPosition(newCursorRect, adjustVertically)) {
                return;
            }
        }
    }
}

bool AbstractNotationPaintView::needAdjustCanvasVerticallyWhilePlayback(const RectF& cursorRect)
{
    if (!viewport().intersects(cursorRect)) {
        return true;
    }

    const Page* page = pageByPoint(cursorRect.topRight());
    if (!page) {
        return false;
    }

    int nonEmptySystemCount = 0;

    for (const System* system : page->systems()) {
        if (!system->staves().empty()) {
            nonEmptySystemCount++;
        }
    }

    return nonEmptySystemCount > 1;
}

void AbstractNotationPaintView::onPlaybackCursorRectChanged()
{
    if (!m_playbackCursor || !m_playbackCursorItem) {
        return;
    }

    QRectF cursorRect = fromLogical(m_playbackCursor->rect()).toQRectF();
    cursorRect.setWidth(std::max(std::round(cursorRect.width()), 1.0)); // makes it move more smoothly

    QRectF viewRect(0.0, 0.0, width(), height());
    QRectF newRect = cursorRect.intersected(viewRect);

    m_playbackCursorItem->setX(newRect.x());
    m_playbackCursorItem->setY(newRect.y());
    m_playbackCursorItem->setSize(newRect.size());

    if (m_playbackCursor->visible()) {
        bumpContentRevision();
    }
}

const Page* AbstractNotationPaintView::pageByPoint(const PointF& point) const
{
    INotationElementsPtr elements = notationElements();
    return elements ? elements->pageByPoint(point) : nullptr;
}

PointF AbstractNotationPaintView::alignToCurrentPageBorder(const RectF& showRect, const PointF& pos) const
{
    TRACEFUNC;

    PointF result = pos;
    const Page* page = pageByPoint(showRect.topLeft());
    if (!page) {
        return result;
    }

    RectF viewRect = viewport();

    if (result.x() < page->x() || viewRect.width() >= page->width()) {
        result.setX(page->x());
    } else if (viewRect.width() < page->width() && viewRect.width() + pos.x() > page->width() + page->x()) {
        result.setX((page->width() + page->x()) - viewRect.width());
    }
    if (result.y() < page->y() || viewRect.height() >= page->height()) {
        result.setY(page->y());
    } else if (viewRect.height() < page->height() && viewRect.height() + pos.y() > page->height() + page->y()) {
        result.setY((page->height() + page->y()) - viewRect.height());
    }

    return result;
}

bool AbstractNotationPaintView::publishMode() const
{
    return m_publishMode;
}

void AbstractNotationPaintView::setPublishMode(bool arg)
{
    if (m_publishMode == arg) {
        return;
    }

    m_publishMode = arg;
    invalidateScoreCache();
    emit publishModeChanged();
}

bool AbstractNotationPaintView::isMainView() const
{
    return m_isMainView;
}

void AbstractNotationPaintView::setIsMainView(bool isMainView)
{
    if (m_isMainView == isMainView) {
        return;
    }

    m_isMainView = isMainView;
    emit isMainViewChanged(m_isMainView);
}

qreal AbstractNotationPaintView::leftViewportInset() const
{
    return m_leftViewportInset;
}

void AbstractNotationPaintView::setLeftViewportInset(qreal inset)
{
    const qreal sanitized = std::isfinite(inset) ? std::max<qreal>(0.0, inset) : 0.0;
    if (muse::RealIsNull(m_leftViewportInset - sanitized)) {
        return;
    }

    const RectF previousSafeRect = safeViewRect();
    m_leftViewportInset = sanitized;
    emit viewportInsetsChanged();
    onViewportInsetsChanged(previousSafeRect);
}

qreal AbstractNotationPaintView::rightViewportInset() const
{
    return m_rightViewportInset;
}

void AbstractNotationPaintView::setRightViewportInset(qreal inset)
{
    const qreal sanitized = std::isfinite(inset) ? std::max<qreal>(0.0, inset) : 0.0;
    if (muse::RealIsNull(m_rightViewportInset - sanitized)) {
        return;
    }

    const RectF previousSafeRect = safeViewRect();
    m_rightViewportInset = sanitized;
    emit viewportInsetsChanged();
    onViewportInsetsChanged(previousSafeRect);
}

qreal AbstractNotationPaintView::topViewportInset() const
{
    return m_topViewportInset;
}

void AbstractNotationPaintView::setTopViewportInset(qreal inset)
{
    const qreal sanitized = std::isfinite(inset) ? std::max<qreal>(0.0, inset) : 0.0;
    if (muse::RealIsNull(m_topViewportInset - sanitized)) {
        return;
    }

    const RectF previousSafeRect = safeViewRect();
    m_topViewportInset = sanitized;
    emit viewportInsetsChanged();
    onViewportInsetsChanged(previousSafeRect);
}

qreal AbstractNotationPaintView::bottomViewportInset() const
{
    return m_bottomViewportInset;
}

void AbstractNotationPaintView::setBottomViewportInset(qreal inset)
{
    const qreal sanitized = std::isfinite(inset) ? std::max<qreal>(0.0, inset) : 0.0;
    if (muse::RealIsNull(m_bottomViewportInset - sanitized)) {
        return;
    }

    const RectF previousSafeRect = safeViewRect();
    m_bottomViewportInset = sanitized;
    emit viewportInsetsChanged();
    onViewportInsetsChanged(previousSafeRect);
}

bool AbstractNotationPaintView::deferInsetZoomUpdate() const
{
    return m_deferInsetZoomUpdate;
}

void AbstractNotationPaintView::setDeferInsetZoomUpdate(bool defer)
{
    if (m_deferInsetZoomUpdate == defer) {
        return;
    }

    m_deferInsetZoomUpdate = defer;
    emit deferInsetZoomUpdateChanged();

    if (m_deferInsetZoomUpdate) {
        m_deferredSafeRect = safeViewRect();
        return;
    }

    if (m_pendingInsetZoomUpdate) {
        m_pendingInsetZoomUpdate = false;
        const RectF previousSafeRect = m_deferredSafeRect;
        m_deferredSafeRect = RectF();
        onViewportInsetsChanged(previousSafeRect);
        return;
    }

    m_deferredSafeRect = RectF();
}

void AbstractNotationPaintView::setPlaybackCursorItem(QQuickItem* cursor)
{
    if (m_playbackCursorItem == cursor) {
        return;
    }

    m_playbackCursorItem = cursor;

    if (m_playbackCursorItem) {
        m_playbackCursorItem->setVisible(playbackController()->isPlaying());
        m_playbackCursorItem->setEnabled(false); // ignore mouse & keyboard events
        m_playbackCursorItem->setProperty("color", configuration()->playbackCursorColor());

        connect(m_playbackCursorItem, &QObject::destroyed, this, [this]() {
            m_playbackCursorItem = nullptr;
        });
    }
}
