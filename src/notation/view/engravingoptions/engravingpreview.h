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
#pragma once

#include <map>
#include <memory>
#include <optional>
#include <vector>

#include <QColor>
#include <QFont>
#include <QImage>
#include <QMarginsF>
#include <QQuickPaintedItem>
#include <QVariant>
#include <QVariantMap>

#include "async/asyncable.h"
#include "modularity/ioc.h"

#include "context/iglobalcontext.h"
#include "notation/inotationstyle.h"

#include "engravingpreviewrenderer.h"
#include "previewhandle.h"
#include "previewoverlay.h"

namespace mu::notation {
//! NOTE A picture of music (written as text, see PreviewMusic), laid out by the engraving engine with the style of
//! the current score. It follows the style: when an option of the Engraving Options dialog is changed, the picture
//! shows the result. With `overrides` the picture shows what given values of some options would do (the choices
//! of an option).
//! With `activeSid` the picture shows what that option changes: a wash behind the items it moves or reshapes and
//! a handle which is dragged to change the value
class EngravingPreview : public QQuickPaintedItem, public muse::Injectable, public muse::async::Asyncable
{
    Q_OBJECT

    Q_PROPERTY(QString music READ music WRITE setMusic NOTIFY musicChanged)

    //! NOTE Style values by their names, as the dialog has them, which the picture sets whatever the score has
    Q_PROPERTY(QVariantMap overrides READ overrides WRITE setOverrides NOTIFY overridesChanged)

    //! NOTE Buffered style edits from EngravingOptionsModel when liveScoreSync is paused;
    //! applied under `overrides` so page-specific musicStyle overrides still win
    Q_PROPERTY(QVariantMap sessionOverrides READ sessionOverrides WRITE setSessionOverrides NOTIFY sessionOverridesChanged)

    //! NOTE The width of the systems in staff spaces, for music which shows the end of a system.
    //! Not positive: each system is as wide as its music needs
    Q_PROPERTY(double systemWidth READ systemWidth WRITE setSystemWidth NOTIFY systemWidthChanged)
    //! NOTE Whether the picture is the pages of the music, whole and side by side, laid out as the style has the
    //! pages (size, margins, header and footer, vertical spacing): for the options of the page itself
    Q_PROPERTY(bool showsPage READ showsPage WRITE setShowsPage NOTIFY showsPageChanged)

    //! NOTE 1.0 is the staff space of BASE_STAFF_SPACE pixels
    Q_PROPERTY(double zoom READ zoom WRITE setZoom NOTIFY zoomChanged)

    //! NOTE The size of the picture at the zoom 1: staff spaces × BASE_STAFF_SPACE. Independent of the
    //! zoom, so that a fit can be computed before the picture is made
    Q_PROPERTY(QSizeF naturalSize READ naturalSize NOTIFY naturalSizeChanged)
    //! NOTE The size of the first page at the zoom 1, if the picture shows the pages (a pane fits one page);
    //! else empty
    Q_PROPERTY(QSizeF naturalPageSize READ naturalPageSize NOTIFY naturalSizeChanged)

    //! NOTE The size of the picture at this zoom. The picture is always made at the size it is shown
    Q_PROPERTY(QSizeF contentSize READ contentSize NOTIFY contentSizeChanged)

    Q_PROPERTY(bool isValid READ isValid NOTIFY isValidChanged)

    //! NOTE What is wrong with the music, if it is not valid: the page author must see it at once
    Q_PROPERTY(QString error READ error NOTIFY errorChanged)

    //! NOTE The name of the option which is being edited; empty: a plain picture
    Q_PROPERTY(QString activeSid READ activeSid WRITE setActiveSid NOTIFY activeSidChanged)

    //! NOTE For a single-axis control on a P_TYPE::POINT style value: "x" or "y"; empty otherwise
    Q_PROPERTY(QString activeAxis READ activeAxis WRITE setActiveAxis NOTIFY activeAxisChanged)

    //! NOTE The value the option is shown with, in the form the interface has it (of a choice: the next
    //! choice). Not valid: an automatic probe is used
    Q_PROPERTY(QVariant probeValue READ probeValue WRITE setProbeValue NOTIFY probeValueChanged)

    //! NOTE Whether the option may be changed by dragging its handle (only a number may; the washes of a
    //! choice are shown regardless)
    Q_PROPERTY(bool isDraggable READ isDraggable WRITE setIsDraggable NOTIFY isDraggableChanged)

    Q_PROPERTY(bool showsHandles READ showsHandles WRITE setShowsHandles NOTIFY showsHandlesChanged)
    Q_PROPERTY(bool showsControlPoints READ showsControlPoints WRITE setShowsControlPoints
               NOTIFY showsControlPointsChanged)

    //! NOTE How far the picture is on the way from the value the option has (0) to the one it is shown with (1). A
    //! number passes through the values in between, and the music is laid out with each of them; any other value
    //! changes at once, and its picture is faded in. Moving this shows what the option does
    Q_PROPERTY(double demo READ demo WRITE setDemo NOTIFY demoChanged)

    //! NOTE What a distance measures, drawn as in a technical drawing (see EngravingPreviewRenderer::Dimension). The
    //! text is the value as the pane writes it: of `shownValue`, the one the picture shows at this moment
    Q_PROPERTY(bool showsDimension READ showsDimension WRITE setShowsDimension NOTIFY showsDimensionChanged)
    Q_PROPERTY(QString dimensionText READ dimensionText WRITE setDimensionText NOTIFY dimensionTextChanged)
    Q_PROPERTY(QFont dimensionFont READ dimensionFont WRITE setDimensionFont NOTIFY dimensionFontChanged)
    Q_PROPERTY(bool isDimensionHorizontal READ isDimensionHorizontal NOTIFY effectChanged)
    Q_PROPERTY(bool hasDimension READ hasDimension NOTIFY effectChanged)
    //! NOTE Not valid if the picture shows the value the option has
    Q_PROPERTY(QVariant shownValue READ shownValue NOTIFY shownValueChanged)

    //! NOTE While true, shows the picture rendered with the active option reset to its default value
    Q_PROPERTY(bool showingDefault READ showingDefault WRITE setShowingDefault NOTIFY showingDefaultChanged)
    Q_PROPERTY(QColor accentColor READ accentColor WRITE setAccentColor NOTIFY accentColorChanged)

    //! NOTE Whether the music shows the option `activeSid`, whether there is a handle to change it with,
    //! and the probed target value in UI units
    Q_PROPERTY(bool hasEffect READ hasEffect NOTIFY effectChanged)
    Q_PROPERTY(bool hasHandle READ hasHandle NOTIFY effectChanged)
    Q_PROPERTY(QVariant activeProbeValue READ activeProbeValue NOTIFY effectChanged)

    //! NOTE Where the change is, in the item's pixels: the pane scrolls its picture there when it is wider
    //! than what is shown
    Q_PROPERTY(QRectF changeBox READ changeBox NOTIFY changeBoxChanged)
    //! NOTE The size of what has to be seen to understand the change, in staff spaces: how far something moves, or how
    //! small the part is which is painted in another way. A pane shows a small one larger
    Q_PROPERTY(double changeDetail READ changeDetail NOTIFY effectChanged)

    //! NOTE While the handle is dragged: the value under the pointer, as the interface has it. The picture is
    //! laid out with it at once, but the style is not written: that is for the one who takes `valueDropped`
    Q_PROPERTY(bool isDragging READ isDragging NOTIFY isDraggingChanged)
    Q_PROPERTY(QVariant dragValue READ dragValue NOTIFY dragValueChanged)
    Q_PROPERTY(double dragMinimum READ dragMinimum WRITE setDragMinimum NOTIFY dragRangeChanged)
    Q_PROPERTY(double dragMaximum READ dragMaximum WRITE setDragMaximum NOTIFY dragRangeChanged)
    Q_PROPERTY(double dragStep READ dragStep WRITE setDragStep NOTIFY dragRangeChanged)

    muse::Inject<context::IGlobalContext> globalContext = { this };

public:
    explicit EngravingPreview(QQuickItem* parent = nullptr);
    ~EngravingPreview() override;

    QString music() const;
    void setMusic(const QString& music);

    QVariantMap overrides() const;
    void setOverrides(const QVariantMap& overrides);

    QVariantMap sessionOverrides() const;
    void setSessionOverrides(const QVariantMap& overrides);

    double systemWidth() const;
    void setSystemWidth(double widthSp);

    bool showsPage() const;
    void setShowsPage(bool showsPage);

    double zoom() const;
    void setZoom(double zoom);

    QSizeF naturalSize() const;
    QSizeF naturalPageSize() const;
    QSizeF contentSize() const;
    bool isValid() const;
    QString error() const;

    QString activeSid() const;
    void setActiveSid(const QString& sid);

    QString activeAxis() const;
    void setActiveAxis(const QString& axis);

    QVariant probeValue() const;
    void setProbeValue(const QVariant& value);

    bool isDraggable() const;
    void setIsDraggable(bool draggable);

    bool showsHandles() const;
    void setShowsHandles(bool shows);

    bool showsControlPoints() const;
    void setShowsControlPoints(bool shows);

    double demo() const;
    void setDemo(double position);

    bool showsDimension() const;
    void setShowsDimension(bool shows);
    QString dimensionText() const;
    void setDimensionText(const QString& text);
    QFont dimensionFont() const;
    void setDimensionFont(const QFont& font);
    bool isDimensionHorizontal() const;
    bool hasDimension() const;
    QVariant shownValue() const;

    bool showingDefault() const;
    void setShowingDefault(bool showing);

    QColor accentColor() const;
    void setAccentColor(const QColor& color);

    bool hasEffect() const;
    bool hasHandle() const;
    QVariant activeProbeValue() const;
    QRectF changeBox() const;
    double changeDetail() const;

    bool isDragging() const;
    QVariant dragValue() const;

    double dragMinimum() const;
    void setDragMinimum(double minimum);
    double dragMaximum() const;
    void setDragMaximum(double maximum);
    double dragStep() const;
    void setDragStep(double step);

    //! NOTE Public for tests: clamps physical 1:1 drag sensitivity so tiny effects do not jump wildly
    //! and quantized layout jumps do not feel sluggish
    static double clampPixelsPerUnit(double naturalPixelsPerUnit, double pixelsPerStaffSpace, double step);

    void paint(QPainter* painter) override;

signals:
    void musicChanged();
    void overridesChanged();
    void sessionOverridesChanged();
    void systemWidthChanged();
    void showsPageChanged();
    void zoomChanged();
    void naturalSizeChanged();
    void contentSizeChanged();
    void isValidChanged();
    void errorChanged();
    void activeSidChanged();
    void activeAxisChanged();
    void probeValueChanged();
    void isDraggableChanged();
    void showsHandlesChanged();
    void showsControlPointsChanged();
    void demoChanged();
    //! NOTE Something else changed the picture while `demo` was not 0
    void demoInterrupted();
    void showsDimensionChanged();
    void dimensionTextChanged();
    void dimensionFontChanged();
    void shownValueChanged();
    void showingDefaultChanged();
    void accentColorChanged();
    void effectChanged();
    void changeBoxChanged();
    void isDraggingChanged();
    void dragValueChanged();
    void dragRangeChanged();

    //! The handle was let go inside of the item, with this value
    void valueDropped(const QVariant& value);

protected:
    void componentComplete() override;
    void itemChange(ItemChange change, const ItemChangeData& value) override;
    void geometryChange(const QRectF& newGeometry, const QRectF& oldGeometry) override;

    void hoverMoveEvent(QHoverEvent* event) override;
    void hoverLeaveEvent(QHoverEvent* event) override;
    void mousePressEvent(QMouseEvent* event) override;
    void mouseMoveEvent(QMouseEvent* event) override;
    void mouseReleaseEvent(QMouseEvent* event) override;
    void mouseUngrabEvent() override;
    void keyPressEvent(QKeyEvent* event) override;

private:
    friend class EngravingPreviewQueue;

    void listenStyle();

    //! NOTE Something the picture is made of changed: it is laid out again (and painted again)
    void invalidateLayout();
    void invalidateActiveEffect();
    //! NOTE Only how the picture is shown changed: it is painted again of the same layout
    void invalidatePaint();
    //! NOTE Has the queued turn of the event loop do what is due
    void enqueue();

    void render();

    void layoutMusic(const engraving::MStyle& style);
    std::vector<EngravingPreviewRenderer::Override> currentOverrides() const;
    void clearEffect();
    void clearComparisonPictures();
    void updateEffect(const engraving::MStyle& style);
    void paintPicture();

    //! NOTE A picture on the way to the value the option is shown with
    struct DemoFrame {
        QImage image;
        muse::PointF shift;     // of its top left corner from the one of the picture, in staff spaces
    };

    const engraving::MStyle* currentStyle() const;
    bool demoPassesThroughValues() const;
    std::optional<PropertyValue> demoValueAt(double position) const;
    const DemoFrame* demoFrameAt(double position);
    void endDemo();
    //! NOTE How much the value which is shown differs from the one the option has, in its units
    double shownDifference() const;
    double numberOfCurrentDimension() const;
    std::optional<PreviewOverlay::Dimension> placedDimension();
    void replaceDimension();

    double pixelsPerStaffSpace() const;
    QRectF pictureRect() const;
    QPointF toItem(const muse::PointF& inStaffSpaces) const;

    bool isHandleShown() const;
    void placeHandle();
    void updateHoverState(const QPointF& pos);
    PreviewOverlay overlay();

    void cancelDrag();
    void finishDrag();
    void setDragValue(const QVariant& value);
    QVariant valueOf(StyleId id, double number, const QString& axis) const;
    double currentNumberOf(StyleId id, const QString& axis) const;
    QPointF currentPointOf(StyleId id) const;

    QString m_music;
    QVariantMap m_overrides;
    QVariantMap m_sessionOverrides;
    double m_systemWidth = 0.0;
    bool m_showsPage = false;
    double m_zoom = 1.0;

    QString m_activeSid;
    QString m_activeAxis;
    StyleId m_activeStyleId = StyleId::NOSTYLE;
    QVariant m_probeValue;
    bool m_isDraggable = true;
    bool m_showsHandles = true;
    bool m_showsControlPoints = false;
    double m_demo = 0.0;
    std::map<int, DemoFrame> m_demoFrames;
    muse::PointF m_demoOriginShift;     // of the frame which is laid out
    bool m_isLaidOutForDemo = false;    // the renderer has the layout of a frame, not the one of the picture
    bool m_showsDimension = true;
    QString m_dimensionText;
    QFont m_dimensionFont;
    //! NOTE Where the dimension is drawn, relative to the picture; found once for a picture, so that it stays while the
    //! value moves
    std::optional<PreviewOverlay::Dimension> m_placedDimension;
    bool m_showingDefault = false;
    QColor m_accentColor = QColor(0x4A, 0x7D, 0xD9);

    double m_dragMinimum = -1e9;
    double m_dragMaximum = 1e9;
    double m_dragStep = 0.01;

    //! NOTE The style which the picture follows: the one of the current score
    INotationStylePtr m_style;

    std::unique_ptr<EngravingPreviewRenderer> m_renderer;
    bool m_isMusicLoaded = false;
    QString m_error;

    EngravingPreviewRenderer::Effect m_effect;
    std::optional<PropertyValue> m_activeProbe;
    muse::RectF m_changeBox;    // the union of the changed boxes, in staff spaces
    std::vector<std::vector<muse::PointF> > m_curves;

    PreviewHandle m_handle;
    bool m_isHandleHovered = false;
    QVariant m_dragValue;
    double m_pressedNumber = 0.0;   // the value when the drag began, in engine units
    double m_draggedNumber = 0.0;   // the value under the pointer, in engine units
    QPointF m_dragPictureTopLeft;   // pictureRect().topLeft() locked when the drag began
    muse::PointF m_dragOriginSp;    // renderer pictureOriginInStaffSpaces() locked when the drag began
    double m_dragPixelsPerSp = 7.0; // pixelsPerStaffSpace() locked when the drag began
    QString m_dragActiveSid;
    QString m_dragActiveAxis;
    StyleId m_dragStyleId = StyleId::NOSTYLE;

    QImage m_image;
    QImage m_defaultImage;
    muse::PointF m_defaultFrameShift;
    PreviewOverlay::Ghost m_probedGhost;
    PreviewOverlay::Ghost m_removedGhost;
    //! NOTE What the item has room for, in staff spaces from the top left corner of the picture: the picture, the one
    //! with the value the option is shown with, and the dimension
    muse::RectF m_frame;
    //! NOTE Room outside `m_image` needed so a flipped or extended probed ghost/preview is not clipped
    QMarginsF m_extraBounds;
    QSizeF m_naturalSize;
    QSizeF m_naturalPageSize;
    std::vector<muse::RectF> m_pages;   // where the pages are in the picture, in staff spaces, if it shows them
    QSizeF m_contentSize;
    bool m_needsLayout = true;
    bool m_needsPaint = true;
};
}
