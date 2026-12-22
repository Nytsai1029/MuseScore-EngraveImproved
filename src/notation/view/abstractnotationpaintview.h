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
#ifndef MU_NOTATION_ABSTRACTNOTATIONPAINTVIEW_H
#define MU_NOTATION_ABSTRACTNOTATIONPAINTVIEW_H

#include <QTimer>

#include "modularity/ioc.h"

#include "notation/inotationconfiguration.h"

#include "actions/iactionsdispatcher.h"
#include "global/iinteractive.h"
#include "ui/iuiconfiguration.h"
#include "actions/actionable.h"
#include "context/iglobalcontext.h"
#include "async/asyncable.h"
#include "playback/iplaybackcontroller.h"
#include "ui/iuicontextresolver.h"
#include "ui/imainwindow.h"
#include "ui/iuiactionsregister.h"
#include "uicomponents/view/abstractmenumodel.h"
#include "uicomponents/view/frameticker.h"
#include "uicomponents/view/quickpaintedview.h"
#include "uicomponents/view/springmotion.h"

#include "notationviewinputcontroller.h"
#include "noteinputcursor.h"
#include "notationruler.h"
#include "playbackcursor.h"
#include "loopmarker.h"
#include "continuouspanel.h"
#include "scoretilecache.h"
#include "abstractelementpopupmodel.h"

namespace mu::notation {
class AbstractNotationPaintView : public muse::uicomponents::QuickPaintedView, public IControlledView, public muse::Injectable,
    public muse::async::Asyncable, public muse::actions::Actionable
{
    Q_OBJECT

    Q_PROPERTY(qreal startHorizontalScrollPosition READ startHorizontalScrollPosition NOTIFY horizontalScrollChanged)
    Q_PROPERTY(qreal horizontalScrollbarSize READ horizontalScrollbarSize NOTIFY horizontalScrollChanged)
    Q_PROPERTY(qreal startVerticalScrollPosition READ startVerticalScrollPosition NOTIFY verticalScrollChanged)
    Q_PROPERTY(qreal verticalScrollbarSize READ verticalScrollbarSize NOTIFY verticalScrollChanged)

    Q_PROPERTY(QVariant matrix READ matrix NOTIFY matrixChanged)
    Q_PROPERTY(QRectF viewport READ viewport_property NOTIFY viewportChanged)

    Q_PROPERTY(bool publishMode READ publishMode WRITE setPublishMode NOTIFY publishModeChanged)
    Q_PROPERTY(QVariant pinnedNotation READ pinnedNotation WRITE setPinnedNotation NOTIFY pinnedNotationChanged)

    Q_PROPERTY(bool isMainView READ isMainView WRITE setIsMainView NOTIFY isMainViewChanged)

    Q_PROPERTY(qreal leftViewportInset READ leftViewportInset WRITE setLeftViewportInset NOTIFY viewportInsetsChanged)
    Q_PROPERTY(qreal rightViewportInset READ rightViewportInset WRITE setRightViewportInset NOTIFY viewportInsetsChanged)
    Q_PROPERTY(qreal topViewportInset READ topViewportInset WRITE setTopViewportInset NOTIFY viewportInsetsChanged)
    Q_PROPERTY(qreal bottomViewportInset READ bottomViewportInset WRITE setBottomViewportInset NOTIFY viewportInsetsChanged)
    Q_PROPERTY(bool deferInsetZoomUpdate READ deferInsetZoomUpdate WRITE setDeferInsetZoomUpdate NOTIFY deferInsetZoomUpdateChanged)
    Q_PROPERTY(bool insetsGliding READ insetsGliding WRITE setInsetsGliding NOTIFY insetsGlidingChanged)
    Q_PROPERTY(bool glideZoomSteps READ glideZoomSteps WRITE setGlideZoomSteps NOTIFY glideZoomStepsChanged)
    Q_PROPERTY(int contentRevision READ contentRevision NOTIFY contentRevisionChanged)

    muse::Inject<INotationConfiguration> configuration = { this };
    muse::Inject<engraving::IEngravingConfiguration> engravingConfiguration = { this };
    muse::Inject<muse::ui::IUiConfiguration> uiConfiguration = { this };
    muse::Inject<muse::actions::IActionsDispatcher> dispatcher = { this };
    muse::Inject<context::IGlobalContext> globalContext = { this };
    muse::Inject<playback::IPlaybackController> playbackController = { this };
    muse::Inject<muse::ui::IUiContextResolver> uiContextResolver = { this };
    muse::Inject<muse::ui::IMainWindow> mainWindow = { this };
    muse::Inject<muse::ui::IUiActionsRegister> actionsRegister = { this };
    muse::Inject<muse::IInteractive> interactive = { this };

public:
    explicit AbstractNotationPaintView(QQuickItem* parent = nullptr);
    ~AbstractNotationPaintView() override;

    Q_INVOKABLE void load();

    Q_INVOKABLE void scrollHorizontal(qreal position);
    Q_INVOKABLE void scrollVertical(qreal position);

    Q_INVOKABLE void zoomIn();
    Q_INVOKABLE void zoomOut();

    Q_INVOKABLE void selectOnNavigationActive();

    Q_INVOKABLE void forceFocusIn();

    Q_INVOKABLE void onContextMenuIsOpenChanged(bool open);
    Q_INVOKABLE void onElementPopupIsOpenChanged(const PopupModelType& popupType = PopupModelType::TYPE_UNDEFINED);

    Q_INVOKABLE void setPlaybackCursorItem(QQuickItem* cursor);

    qreal width() const override;
    qreal height() const override;
    muse::RectF safeViewRect() const override;

    muse::PointF toLogical(const muse::PointF& point) const override;
    muse::PointF toLogical(const QPointF& point) const override;
    muse::RectF toLogical(const muse::RectF& rect) const;

    muse::PointF fromLogical(const muse::PointF& point) const override;
    muse::RectF fromLogical(const muse::RectF& rect) const override;

    Q_INVOKABLE bool moveCanvas(qreal dx, qreal dy) override;
    void moveCanvasVertical(qreal dy) override;
    void moveCanvasHorizontal(qreal dx) override;

    qreal currentScaling() const override;
    void setScaling(qreal scaling, const muse::PointF& pos, bool overrideZoomType = true) override;
    void glideToScaling(qreal scaling, const muse::PointF& pos, bool overrideZoomType = true) override;
    qreal targetScaling() const override;
    void scale(qreal factor, const muse::PointF& pos, bool overrideZoomType = true);
    bool isMatrixInited() const override;
    void setMatrixInited(bool inited) override;
    ZoomType zoomType() const override;
    void setZoomType(ZoomType type) override;

    Q_INVOKABLE void pinchToZoom(qreal scaleFactor, const QPointF& pos);

    bool isNoteEnterMode() const override;
    void showShadowNote(const muse::PointF& pos) override;

    void showContextMenu(const ElementType& elementType, const QPointF& pos) override;
    void hideContextMenu() override;

    void showElementPopup(const ElementType& elementType) override;
    void hideElementPopup(const ElementType& elementType) override;
    void hideElementPopup(PopupModelType modelType = PopupModelType::TYPE_UNDEFINED) override;
    void toggleElementPopup(const ElementType& elementType) override;

    bool elementPopupIsOpen(const ElementType& elementType) const override;

    INotationInteractionPtr notationInteraction() const override;
    INotationPlaybackPtr notationPlayback() const override;
    INotationPtr currentNotation() const override { return notation(); }
    bool isPinnedNotation() const override { return m_hasPinnedNotation; }

    QQuickItem* asItem() override;

    qreal startHorizontalScrollPosition() const;
    qreal horizontalScrollbarSize() const;
    qreal startVerticalScrollPosition() const;
    qreal verticalScrollbarSize() const;

    QVariant matrix() const;

    muse::PointF viewportTopLeft() const override;
    muse::RectF viewport() const;
    QRectF viewport_property() const;

    bool publishMode() const;
    void setPublishMode(bool arg);

    QVariant pinnedNotation() const;
    void setPinnedNotation(const QVariant& notation);

    bool isMainView() const;
    void setIsMainView(bool isMainView);

    qreal leftViewportInset() const;
    void setLeftViewportInset(qreal inset);

    qreal rightViewportInset() const;
    void setRightViewportInset(qreal inset);

    qreal topViewportInset() const;
    void setTopViewportInset(qreal inset);

    qreal bottomViewportInset() const;
    void setBottomViewportInset(qreal inset);

    bool deferInsetZoomUpdate() const;
    void setDeferInsetZoomUpdate(bool defer);

    //! NOTE On while the insets go from one place to another in many small changes (a pane opens or closes)
    bool insetsGliding() const;
    void setInsetsGliding(bool gliding);

    bool glideZoomSteps() const;
    void setGlideZoomSteps(bool glide);

    int contentRevision() const;

signals:
    void showContextMenuRequested(int elementType, const QPointF& viewPos);
    void hideContextMenuRequested();

    void showElementPopupRequested(mu::notation::PopupModelType modelType);
    void hideElementPopupRequested();
    void isPopupOpenChanged(bool isPopupOpen);

    void horizontalScrollChanged();
    void verticalScrollChanged();

    void backgroundColorChanged(QColor color);
    void matrixChanged();
    void viewportChanged();
    void publishModeChanged();
    void pinnedNotationChanged();
    void pinnedNotationInvalidated();

    void activeFocusRequested();

    void isMainViewChanged(bool isMainView);
    void viewportInsetsChanged();
    void deferInsetZoomUpdateChanged();
    void insetsGlidingChanged();
    void glideZoomStepsChanged();
    void contentRevisionChanged();

protected:
    INotationPtr notation() const;
    void setNotation(INotationPtr notation);

    NotationViewInputController* inputController() const;

    void setReadonly(bool readonly);
    void setMatrix(const muse::draw::Transform& matrix);

    void moveCanvasToCenter();
    bool moveCanvasToPosition(const muse::PointF& logicPos);

    muse::RectF notationContentRect() const override;

    // Draw
    void paint(QPainter* painter) override;
    QSGNode* updatePaintNode(QSGNode* oldNode, UpdatePaintNodeData* data) override;

    //! NOTE Drawn over the score, under the cursors and the markers (in the units of the score)
    virtual void paintOverScore(muse::draw::Painter* painter);
    virtual bool hasPaintOverScore() const { return false; }

    void setTileCacheEnabled(bool enabled);
    bool isTileCacheEnabled() const { return m_tileCacheEnabled; }
    bool isInteractiveZoomActive() const { return m_isInteractiveZoom; }
    const ScoreTileCache& tileCache() const { return m_tileCache; }
    ScoreTileCache& tileCache() { return m_tileCache; }
    void invalidateScoreCache();
    void invalidateSelectionTiles();
    bool syncScoreVisualRevision();
    void scheduleRedraw(const muse::RectF& rect = muse::RectF());

    virtual void onNotationSetup();

    virtual void onLoadNotation(INotationPtr notation);
    virtual void onUnloadNotation(INotationPtr notation);

    virtual void initZoomAndPosition();

    virtual void onMatrixChanged(const muse::draw::Transform& oldMatrix, const muse::draw::Transform& newMatrix, bool overrideZoomType);
    virtual bool shouldUpdateZoomAfterSizeChange() const;

    virtual bool canGlideZoom() const;
    bool isZoomGliding() const { return m_zoomGlide.isActive; }
    const muse::draw::Transform& currentMatrix() const { return m_matrix; }
    void advanceZoomGlide(double sec);
    void stopZoomGlide();

protected slots:
    virtual void onViewSizeChanged();

private:
    INotationNoteInputPtr notationNoteInput() const;
    INotationElementsPtr notationElements() const;
    INotationStylePtr notationStyle() const;
    INotationSelectionPtr notationSelection() const;

    void clear();
    void initBackground();
    void initNavigatorOrientation();

    bool canReceiveAction(const muse::actions::ActionCode& actionCode) const override;
    void onCurrentNotationChanged();
    void applyNotation(INotationPtr newNotation);
    void watchPinnedNotationLifetime();
    bool isPinnedNotationStillValid() const;
    bool isInited() const;

    bool doMoveCanvas(qreal dx, qreal dy);

    void bumpContentRevision();
    muse::RectF correctDrawRect(const muse::RectF& rect) const;

    // Input
    void wheelEvent(QWheelEvent* event) override;
    void mousePressEvent(QMouseEvent* event) override;
    void mouseMoveEvent(QMouseEvent* event) override;
    void mouseDoubleClickEvent(QMouseEvent* event) override;
    void mouseReleaseEvent(QMouseEvent* event) override;
    void hoverMoveEvent(QHoverEvent* event) override;
    void focusOutEvent(QFocusEvent* event) override;
    bool event(QEvent* event) override;
    bool shortcutOverride(QKeyEvent* event);
    void keyPressEvent(QKeyEvent* event) override;
    void keyReleaseEvent(QKeyEvent* event) override;
    void dragEnterEvent(QDragEnterEvent* event) override;
    void dragLeaveEvent(QDragLeaveEvent* event) override;
    void dragMoveEvent(QDragMoveEvent* event) override;
    void dropEvent(QDropEvent* event) override;
    void inputMethodEvent(QInputMethodEvent* event) override;
    QVariant inputMethodQuery(Qt::InputMethodQuery query) const override;

    bool ensureViewportInsideScrollableArea();

    muse::RectF scrollableAreaRect() const;

    qreal horizontalScrollableSize() const;
    qreal verticalScrollableSize() const;

    bool adjustCanvasPosition(const muse::RectF& logicRect, bool adjustVertically = true);
    bool adjustCanvasPositionSmoothPan(const muse::RectF& cursorRect);

    void onNoteInputStateChanged();

    void onShowItemRequested(const INotationInteraction::ShowItemRequest& request);

    void onPlayingChanged();
    void movePlaybackCursor(muse::midi::tick_t tick);
    bool needAdjustCanvasVerticallyWhilePlayback(const muse::RectF& cursorRect);

    void onPlaybackCursorRectChanged();

    void updateLoopMarkers();
    void updateShadowNoteVisibility();

    const Page* pageByPoint(const muse::PointF& point) const;
    muse::PointF alignToCurrentPageBorder(const muse::RectF& showRect, const muse::PointF& pos) const;

    void paintBackground(const muse::RectF& rect, muse::draw::Painter* painter, QPainter* qp);

    muse::PointF canvasCenter() const;
    std::pair<qreal, qreal> constraintCanvas(qreal dx, qreal dy) const;
    void onViewportInsetsChanged(const muse::RectF& previousSafeRect);

    INotationPtr m_notation;
    bool m_hasPinnedNotation = false;
    INotationWeakPtr m_pinnedNotation;
    muse::async::Asyncable m_pinnedMasterReceiver;
    muse::draw::Transform m_matrix;

    bool m_loadCalled = false;
    std::unique_ptr<NotationViewInputController> m_inputController;
    std::unique_ptr<PlaybackCursor> m_playbackCursor;
    std::unique_ptr<NoteInputCursor> m_noteInputCursor;
    std::unique_ptr<NotationRuler> m_ruler;
    std::unique_ptr<LoopMarker> m_loopInMarker;
    std::unique_ptr<LoopMarker> m_loopOutMarker;
    std::unique_ptr<ContinuousPanel> m_continuousPanel;

    qreal m_previousVerticalScrollPosition = 0;
    qreal m_previousHorizontalScrollPosition = 0;

    bool m_readonly = false;
    bool m_publishMode = false;
    int m_lastAcceptedKey = -1;
    bool m_isMainView = false;

    bool m_autoScrollEnabled = true;
    QTimer m_enableAutoScrollTimer;

    PopupModelType m_currentElementPopupType = PopupModelType::TYPE_UNDEFINED;
    bool m_isContextMenuOpen = false;
    bool m_allowNextMouseContextMenu = false;
    QPointF m_lastContextMenuPressPos;

    muse::RectF m_shadowNoteRect;

    QQuickItem* m_playbackCursorItem = nullptr;

    qreal m_leftViewportInset = 0.0;
    qreal m_rightViewportInset = 0.0;
    qreal m_topViewportInset = 0.0;
    qreal m_bottomViewportInset = 0.0;
    bool m_deferInsetZoomUpdate = false;
    bool m_pendingInsetZoomUpdate = false;
    muse::RectF m_deferredSafeRect;
    int m_contentRevision = 0;

    bool m_tileCacheEnabled = false;
    ScoreTileCache m_tileCache;
    std::vector<muse::RectF> m_prevSelectionRects;
    bool m_prevSelectionWasFull = false;
    bool m_isInteractiveZoom = false;
    QTimer m_zoomSettleTimer;

    //! NOTE Each frame of the motion is made from the place where it has started, and not from the previous frame,
    //! so it ends exactly where the same step without a motion does
    struct ZoomGlide {
        bool isActive = false;
        muse::uicomponents::SpringMotion motion; // of the logarithm of the scaling
        qreal targetScaling = 1.0;
        muse::PointF pos;
        bool overrideZoomType = true;
        muse::draw::Transform startMatrix;
        muse::draw::Transform shownMatrix;
    };

    void settleZoom();

    //! NOTE Like the glide of the zoom: each frame is made from the start, so many small changes of the insets
    //! end at the same place as one change
    struct InsetGlide {
        bool isActive = false;
        muse::draw::Transform startMatrix;
        muse::draw::Transform shownMatrix;
        muse::RectF startSafeRect;
    };

    InsetGlide m_insetGlide;

    bool m_glideZoomSteps = false;
    ZoomGlide m_zoomGlide;
    muse::uicomponents::FrameTicker m_zoomGlideTicker;
    bool m_hasScoreVisualRevision = false;
    uint64_t m_lastScoreVisualRevision = 0;
    mutable bool m_cachedContentRectValid = false;
    mutable muse::RectF m_cachedContentRect;
};
}

#endif // MU_NOTATION_ABSTRACTNOTATIONPAINTVIEW_H
