/*
 * SPDX-License-Identifier: GPL-3.0-only
 * MuseScore-Studio-CLA-applies
 *
 * MuseScore Studio
 * Music Composition & Notation
 *
 * Copyright (C) 2024 MuseScore Limited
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

#include <gtest/gtest.h>
#include <gmock/gmock.h>

#include <algorithm>
#include <cmath>
#include <limits>
#include <optional>

#include <QColor>
#include <QContextMenuEvent>
#include <QCoreApplication>
#include <QElapsedTimer>
#include <QFocusEvent>
#include <QImage>
#include <QMouseEvent>
#include <QPainter>
#include <QPixmap>
#include <QQuickItem>

#include "actions/iactionsdispatcher.h"
#include "ui/iuicontextresolver.h"
#include "ui/tests/mocks/uiconfigurationmock.h"

#include "mocks/controlledviewmock.h"
#include "mocks/globalcontextmock.h"
#include "mocks/notationconfigurationmock.h"
#include "mocks/notationelementsmock.h"
#include "mocks/notationinteractionmock.h"
#include "mocks/notationmock.h"
#include "mocks/notationselectionmock.h"
#include "mocks/notationselectionrangemock.h"
#include "mocks/notationstylemock.h"
#include "playback/tests/mocks/playbackcontrollermock.h"

#include "engraving/dom/chord.h"
#include "engraving/dom/factory.h"
#include "engraving/dom/layoutbreak.h"
#include "engraving/dom/masterscore.h"
#include "engraving/dom/measure.h"
#include "engraving/dom/mscore.h"
#include "engraving/dom/segment.h"
#include "engraving/dom/slur.h"
#include "engraving/dom/stafftext.h"
#include "engraving/tests/utils/scorerw.h"
#include "notation/view/engravingoptions/engravingpreviewrenderer.h"

#include "notation/inotationnoteinput.h"
#include "notation/inotationpainting.h"
#include "notation/inotationviewstate.h"
#include "notation/view/abstractnotationpaintview.h"
#include "notation/view/notationviewinputcontroller.h"

using ::testing::_;
using ::testing::NiceMock;
using ::testing::Return;
using ::testing::ReturnRef;
using ::testing::InSequence;
using ::testing::SaveArg;

using namespace mu;
using namespace mu::notation;
using namespace muse;

static const String TEST_SCORE_PATH(u"data/test.mscx");
static constexpr bool FLUSH_SOUND = true;

class NotationViewInputControllerTests : public ::testing::Test
{
public:

    void SetUp() override
    {
        m_interaction = std::make_shared<NotationInteractionMock>();

        m_selection = std::make_shared<NotationSelectionMock>();
        ON_CALL(*m_interaction, selection())
        .WillByDefault(Return(m_selection));

        m_selectionRange = std::make_shared<NotationSelectionRangeMock>();
        ON_CALL(*m_selection, range())
        .WillByDefault(Return(m_selectionRange));

        ON_CALL(m_view, notationInteraction())
        .WillByDefault(Return(m_interaction));

        ON_CALL(m_view, currentScaling())
        .WillByDefault(Return(1));

        m_controller = new NotationViewInputController(&m_view, muse::modularity::globalCtx());

        m_configuration = std::make_shared<NotationConfigurationMock>();
        m_controller->configuration.set(m_configuration);

        m_playbackController = std::make_shared<playback::PlaybackControllerMock>();
        m_controller->playbackController.set(m_playbackController);

        setNoWaylandForLinux();
    }

    void TearDown() override
    {
        qDeleteAll(m_events);
        delete m_controller;
    }

    NotationViewInputController* m_controller = nullptr;
    ControlledViewMock m_view;
    std::shared_ptr<NotationConfigurationMock> m_configuration;
    std::shared_ptr<NotationInteractionMock> m_interaction;
    std::shared_ptr<NotationSelectionMock> m_selection;
    std::shared_ptr<NotationSelectionRangeMock> m_selectionRange;
    std::shared_ptr<playback::PlaybackControllerMock > m_playbackController;
    playback::IPlaybackController::PlayParams m_playParams;

    mutable QList<QInputEvent*> m_events;

    struct HitContextConfig
    {
        ElementType elementType = ElementType::INVALID;
        bool start = true;
    };

    QWheelEvent* make_wheelEvent(QPoint pixelDelta,
                                 QPoint angleDelta,
                                 Qt::KeyboardModifiers modifiers = Qt::NoModifier,
                                 QPointF pos = QPointF(100, 100)) const
    {
        QPointF globalPos = pos;
        Qt::MouseButtons buttons = Qt::NoButton;

        QWheelEvent* ev = new QWheelEvent(pos,  globalPos,  pixelDelta,  angleDelta,
                                          buttons, modifiers, Qt::ScrollPhase::NoScrollPhase, false);

        m_events << ev;

        return ev;
    }

    QMouseEvent* make_mousePressEvent(
        Qt::MouseButton button,
        Qt::KeyboardModifiers modifiers = Qt::NoModifier,
        QPointF pos = QPointF(100, 100)) const
    {
        QMouseEvent* ev = new QMouseEvent(QMouseEvent::Type::MouseButtonPress, pos, pos, button, {}, modifiers);

        m_events << ev;

        return ev;
    }

    notation::EngravingItem* findElement(ElementType type, ChordRest* chord) const
    {
        switch (type) {
        case ElementType::NOTE:
            return engraving::toChord(chord)->notes().front();
        case ElementType::DYNAMIC: {
            for (notation::EngravingItem* element : chord->segment()->annotations()) {
                if (element->type() == ElementType::DYNAMIC) {
                    return element;
                }
            }
            break;
        }
        case ElementType::HAIRPIN: {
            const mu::engraving::SpannerMap& spannerMap = chord->score()->spannerMap();
            auto intervals = spannerMap.findOverlapping(0, chord->score()->endTick().ticks());
            for (const auto& interval : intervals) {
                mu::engraving::Spanner* spanner = interval.value;
                if (spanner->isHairpin()) {
                    return spanner;
                }
            }
            break;
        }
        case ElementType::MEASURE:
            return chord->segment()->measure();
        default:
            break;
        }

        return nullptr;
    }

    INotationInteraction::HitElementContext hitContext(engraving::MasterScore* score, HitContextConfig config) const
    {
        INotationInteraction::HitElementContext context;

        Measure* firstMeasure = score->firstMeasure();
        Segment* segment = config.start ? firstMeasure->segments().firstCRSegment() : firstMeasure->segments().last();
        ChordRest* chord = segment->nextChordRest(0, !config.start);

        context.element = findElement(config.elementType, chord);
        context.staff = context.element->staff();

        return context;
    }

    INotationInteraction::HitElementContext hitMeasureContext(engraving::MasterScore* score, int index) const
    {
        INotationInteraction::HitElementContext context;

        engraving::MeasureBase* measure = score->measure(index);
        context.element = measure;
        context.staff = score->staff(0);

        return context;
    }

    void setNoWaylandForLinux()
    {
#ifdef Q_OS_LINUX
        //! [GIVEN] No Wayland display
        setenv("WAYLAND_DISPLAY", "OFF", false);
#endif
    }
};

namespace mu::playback {
inline bool operator==(const IPlaybackController::PlayParams& p1, const IPlaybackController::PlayParams& p2)
{
    return p1.duration == p2.duration && p1.flushSound == p2.flushSound;
}
}

/**
 * @brief WheelEvent_ScrollVertical
 * @details Received wheel event, without modifiers
 */
TEST_F(NotationViewInputControllerTests, WheelEvent_ScrollVertical)
{
    //! [THEN] Should be called vertical scroll with value 180
    EXPECT_CALL(m_view, moveCanvas(0, 180))
    .Times(1);

    //! [WHEN] User scrolled mouse wheel
    m_controller->wheelEvent(make_wheelEvent(QPoint(0, 180), QPoint(0, 120)));

    //! [THEN] Should be called vertical scroll with value 80
    EXPECT_CALL(m_view, moveCanvas(0, 80))
    .Times(1);

    //! [WHEN] User scrolled mouse wheel
    m_controller->wheelEvent(make_wheelEvent(QPoint(0, 80), QPoint(0, 120)));

    //! [GIVEN] pixelDelta is Null
    //!  dy = (angleDelta.y() * qMax(2.0, m_view->height() / 10.0)) / QWheelEvent::DefaultDeltasPerStep;

    //! [THEN] Should be called vertical scroll with value 50  (dy = (120 * 500 / 10) / 120 = 50)
    EXPECT_CALL(m_view, moveCanvas(0, 50))
    .Times(1);

    EXPECT_CALL(m_view, height())
    .WillOnce(Return(500));

    //! [WHEN] User scrolled mouse wheel
    m_controller->wheelEvent(make_wheelEvent(QPoint(), QPoint(0, 120)));
}

/**
 * @brief WheelEvent_ScrollHorizontal
 * @details Received wheel event, with key modifier ShiftModifier
 */
TEST_F(NotationViewInputControllerTests, WheelEvent_ScrollHorizontal)
{
    //! [THEN] Should be called horizontal scroll with value 120
    EXPECT_CALL(m_view, moveCanvasHorizontal(120))
    .Times(1);

    //! [WHEN] User scrolled mouse wheel
    m_controller->wheelEvent(make_wheelEvent(QPoint(0, 120), QPoint(), Qt::ShiftModifier));
}

/**
 * @brief WheelEvent_ScrollHorizontal
 * @details Received wheel event, with key modifier ControlModifier
 */
TEST_F(NotationViewInputControllerTests, DISABLED_WheelEvent_Zoom)
{
    //! CASE Received wheel event, with key modifier ControlModifier
    ValCh<int> currentZoom;
    currentZoom.val = 100;

//    ON_CALL(*m_configuration, currentZoom())
//    .WillByDefault(Return(currentZoom));

    //! CHECK Should be called zoomStep with value 110
//    EXPECT_CALL(env.view, setZoom(110, QPoint(100, 100)))
//    .Times(1);

    EXPECT_CALL(m_view, height())
    .WillOnce(Return(500));

    EXPECT_CALL(m_view, toLogical(QPointF(100, 100)))
    .WillOnce(Return(PointF(100, 100)));

    m_controller->wheelEvent(make_wheelEvent(QPoint(), QPoint(0, 120), Qt::ControlModifier, QPointF(100, 100)));
}

/**
 * @brief Mouse_Press_Range_Start_Drag_From_Selected_Element
 * @details User pressed left mouse button on already selected note
 *          The new note should be seeked and played, but no selected again
 */
TEST_F(NotationViewInputControllerTests, Mouse_Press_Range_Start_Drag_From_Selected_Element)
{
    //! [GIVEN] There is a test score
    engraving::MasterScore* score = engraving::ScoreRW::readScore(TEST_SCORE_PATH);

    //! [GIVEN] User selected new note that was already selected
    INotationInteraction::HitElementContext newContext = hitContext(score, { ElementType::NOTE, false /*last note*/ });
    newContext.element->setSelected(true);

    std::vector<EngravingItem*> selectedElements {
        newContext.element
    };

    EXPECT_CALL(*m_interaction, hitElement(_, _))
    .WillOnce(Return(newContext.element));

    EXPECT_CALL(*m_interaction, hitStaff(_))
    .WillOnce(Return(newContext.element->staff()));

    //! [GIVEN] The new hit element context with new note will be set
    EXPECT_CALL(*m_interaction, setHitElementContext(newContext))
    .Times(1);

    EXPECT_CALL(*m_interaction, hitElementContext())
    .Times(1)
    .WillOnce(ReturnRef(newContext));

    //! [GIVEN] There is a range selection
    ON_CALL(*m_selection, isRange())
    .WillByDefault(Return(true));

    ON_CALL(*m_selection, elements())
    .WillByDefault(ReturnRef(selectedElements));

    //! [GIVEN] No note enter mode, no playing
    EXPECT_CALL(m_view, isNoteEnterMode())
    .WillOnce(Return(false));

    ON_CALL(*m_playbackController, isPlaying())
    .WillByDefault(Return(false));

    //! [THEN] seek to the element before playing it
    {
        InSequence seq;

        //! [THEN] We will seek and play selected note, but no select again
        EXPECT_CALL(*m_playbackController, seekElement(newContext.element, FLUSH_SOUND))
        .Times(1);

        std::vector<const EngravingItem*> elements = { newContext.element };
        EXPECT_CALL(*m_playbackController, playElements(elements, m_playParams, false))
        .Times(1);
    }

    std::vector<EngravingItem*> selectElements = { newContext.element };
    EXPECT_CALL(*m_interaction, select(selectElements, _, _))
    .Times(0);

    //! [WHEN] User pressed left mouse button
    m_controller->mousePressEvent(make_mousePressEvent(Qt::LeftButton, Qt::NoModifier, QPointF(100, 100)));
}

/**
 * @brief Mouse_Press_On_Selected_Text_Element
 * @details User pressed left mouse button on already selected text element
 *          We should change text cursor position
 */
TEST_F(NotationViewInputControllerTests, Mouse_Press_On_Selected_Text_Element)
{
    //! [GIVEN] There is a test score
    engraving::MasterScore* score = engraving::ScoreRW::readScore(TEST_SCORE_PATH);

    //! [GIVEN] Previous selected dynamic
    INotationInteraction::HitElementContext oldContext = hitContext(score, { ElementType::DYNAMIC });

    //! [GIVEN] User selected new dynamic that was already selected
    INotationInteraction::HitElementContext newContext = oldContext;
    newContext.element->setSelected(true);

    std::vector<EngravingItem*> selectedElements {
        newContext.element
    };

    EXPECT_CALL(*m_interaction, hitElement(_, _))
    .WillOnce(Return(newContext.element));

    EXPECT_CALL(*m_interaction, hitStaff(_))
    .WillOnce(Return(newContext.element->staff()));

    //! [GIVEN] The new hit element context with new dynamic will be set
    EXPECT_CALL(*m_interaction, setHitElementContext(newContext))
    .Times(1);

    //! [GIVEN] There isn't a range selection
    ON_CALL(*m_selection, isRange())
    .WillByDefault(Return(false));

    ON_CALL(*m_selection, elements())
    .WillByDefault(ReturnRef(selectedElements));

    //! [GIVEN] No note enter mode, no playing
    EXPECT_CALL(m_view, isNoteEnterMode())
    .WillOnce(Return(false));

    ON_CALL(*m_playbackController, isPlaying())
    .WillByDefault(Return(false));

    //! [THEN] We will seek and play selected dynamic, but no select again
    EXPECT_CALL(*m_playbackController, seekElement(newContext.element, FLUSH_SOUND))
    .Times(1);

    std::vector<const EngravingItem*> elements = { newContext.element };
    EXPECT_CALL(*m_playbackController, playElements(elements, m_playParams, false))
    .Times(0);

    std::vector<EngravingItem*> selectElements = { newContext.element };
    EXPECT_CALL(*m_interaction, select(selectElements, _, _))
    .Times(0);

    //! [GIVEN] Hit element is text element
    EXPECT_CALL(*m_interaction, isTextSelected())
    .WillOnce(Return(true));
    EXPECT_CALL(*m_interaction, isTextEditingStarted())
    .WillOnce(Return(true));

    //! [THEN] We will change text cursor position
    EXPECT_CALL(*m_interaction, changeTextCursorPosition(_))
    .Times(1);

    //! [WHEN] User pressed left mouse button
    m_controller->mousePressEvent(make_mousePressEvent(Qt::LeftButton, Qt::NoModifier, QPointF(100, 100)));
}

/**
 * @brief Element_Popup_Waits_For_The_Mouse_Release
 * @details The popup is right at the element. While the button is down, it would cover the element that is dragged,
 *          so a click opens it on the release, and a drag does not open it at all
 */
TEST_F(NotationViewInputControllerTests, Element_Popup_Waits_For_The_Mouse_Release)
{
    engraving::MasterScore* score = engraving::ScoreRW::readScore(TEST_SCORE_PATH);
    Segment* segment = score->firstMeasure()->segments().firstCRSegment();
    engraving::StaffText* text = engraving::Factory::createStaffText(segment);
    text->setTrack(0);
    text->setXmlText(u"text");
    text->setSelected(true);

    INotationInteraction::HitElementContext context;
    context.element = text;
    context.staff = score->staff(0);
    std::vector<EngravingItem*> selectedElements { text };
    QQuickItem viewItem;

    ON_CALL(*m_interaction, hitElement(_, _)).WillByDefault(Return(text));
    ON_CALL(*m_interaction, hitStaff(_)).WillByDefault(Return(context.staff));
    ON_CALL(*m_interaction, hitElementContext()).WillByDefault(ReturnRef(context));
    ON_CALL(*m_interaction, editedText()).WillByDefault(Return(text));
    ON_CALL(*m_interaction, isTextSelected()).WillByDefault(Return(true));
    ON_CALL(*m_selection, elements()).WillByDefault(ReturnRef(selectedElements));
    ON_CALL(m_view, asItem()).WillByDefault(Return(&viewItem));

    auto makeEvent = [this](QEvent::Type type, const QPointF& pos) {
        QMouseEvent* event = new QMouseEvent(type, pos, pos, type == QEvent::MouseMove ? Qt::NoButton : Qt::LeftButton,
                                             Qt::LeftButton, Qt::NoModifier);
        m_events << event;
        return event;
    };

    //! [GIVEN] The text is being edited, so the click opens the popup of the text style
    ON_CALL(*m_interaction, isTextEditingStarted()).WillByDefault(Return(true));

    //! [WHEN] The button is down
    //! [THEN] There is no popup yet
    EXPECT_CALL(m_view, showElementPopup(_)).Times(0);
    m_controller->mousePressEvent(makeEvent(QEvent::MouseButtonPress, QPointF(100, 100)));
    ::testing::Mock::VerifyAndClearExpectations(&m_view);

    //! [WHEN] It is released at the same place
    //! [THEN] The popup opens
    ON_CALL(m_view, asItem()).WillByDefault(Return(&viewItem));
    ON_CALL(m_view, notationInteraction()).WillByDefault(Return(m_interaction));
    ON_CALL(m_view, currentScaling()).WillByDefault(Return(1));
    EXPECT_CALL(m_view, showElementPopup(ElementType::STAFF_TEXT)).Times(1);
    m_controller->mouseReleaseEvent(makeEvent(QEvent::MouseButtonRelease, QPointF(100, 100)));
    ::testing::Mock::VerifyAndClearExpectations(&m_view);

    //! [WHEN] The text is dragged as a whole
    //! [THEN] No popup opens, neither on the way nor at the end
    ON_CALL(m_view, asItem()).WillByDefault(Return(&viewItem));
    ON_CALL(m_view, notationInteraction()).WillByDefault(Return(m_interaction));
    ON_CALL(m_view, currentScaling()).WillByDefault(Return(1));
    EXPECT_CALL(m_view, showElementPopup(_)).Times(0);
    m_controller->mousePressEvent(makeEvent(QEvent::MouseButtonPress, QPointF(100, 100)));
    ON_CALL(*m_interaction, isTextEditingStarted()).WillByDefault(Return(false));
    m_controller->mouseMoveEvent(makeEvent(QEvent::MouseMove, QPointF(140, 120)));
    m_controller->mouseReleaseEvent(makeEvent(QEvent::MouseButtonRelease, QPointF(140, 120)));

    delete text;
    delete score;
}

/**
 * @brief Mouse_Press_On_Selected_Non_Text_Element
 * @details User pressed left mouse button on already selected non text element
 *          We shouldn't change text cursor position
 */
TEST_F(NotationViewInputControllerTests, Mouse_Press_On_Selected_Non_Text_Element)
{
    //! [GIVEN] There is a test score
    engraving::MasterScore* score = engraving::ScoreRW::readScore(TEST_SCORE_PATH);

    //! [GIVEN] Previous selected hairpin
    INotationInteraction::HitElementContext oldContext = hitContext(score, { ElementType::HAIRPIN });

    //! [GIVEN] User selected new hairpin that was already selected
    INotationInteraction::HitElementContext newContext = oldContext;
    newContext.element->setSelected(true);

    std::vector<EngravingItem*> selectedElements {
        newContext.element
    };

    EXPECT_CALL(*m_interaction, hitElement(_, _))
    .WillOnce(Return(newContext.element));

    EXPECT_CALL(*m_interaction, hitStaff(_))
    .WillOnce(Return(newContext.element->staff()));

    //! [GIVEN] The new hit element context with new hairpin will be set
    EXPECT_CALL(*m_interaction, setHitElementContext(newContext))
    .Times(1);

    //! [GIVEN] There isn't a range selection
    ON_CALL(*m_selection, isRange())
    .WillByDefault(Return(false));

    ON_CALL(*m_selection, elements())
    .WillByDefault(ReturnRef(selectedElements));

    //! [GIVEN] No note enter mode, no playing
    EXPECT_CALL(m_view, isNoteEnterMode())
    .WillOnce(Return(false));

    ON_CALL(*m_playbackController, isPlaying())
    .WillByDefault(Return(false));

    //! [THEN] We will seek and play selected hairpin, but no select again
    EXPECT_CALL(*m_playbackController, seekElement(newContext.element, FLUSH_SOUND))
    .Times(1);

    std::vector<const EngravingItem*> elements = { newContext.element };
    EXPECT_CALL(*m_playbackController, playElements(elements, m_playParams, false))
    .Times(0);

    std::vector<EngravingItem*> selectElements = { newContext.element };
    EXPECT_CALL(*m_interaction, select(selectElements, _, _))
    .Times(0);

    //! [GIVEN] Hit element isn't text element
    EXPECT_CALL(*m_interaction, isTextSelected())
    .WillOnce(Return(false));

    //! [THEN] No cursor changing, no editing grips and no starting edit element because needStartEditingAfterSelecting is false
    EXPECT_CALL(*m_interaction, changeTextCursorPosition(_))
    .Times(0);
    EXPECT_CALL(*m_interaction, startEditGrip(newContext.element, _))
    .Times(0);
    EXPECT_CALL(*m_interaction, startEditElement(newContext.element))
    .Times(0);

    //! [WHEN] User pressed left mouse button
    m_controller->mousePressEvent(make_mousePressEvent(Qt::LeftButton, Qt::NoModifier, QPointF(100, 100)));
}

/**
 * @brief Mouse_Press_Range_Start_Play_From_First_Playable_Element
 * @details User selected a range in a note that is located after the previous selected note
 *          The new note should be selected and played, but no seeked
 *          The first note from a range should be seeked
 */
TEST_F(NotationViewInputControllerTests, Mouse_Press_Range_Start_Play_From_First_Playable_Element)
{
    //! [GIVEN] There is a test score
    engraving::MasterScore* score = engraving::ScoreRW::readScore(TEST_SCORE_PATH);

    //! [GIVEN] Previous selected note
    INotationInteraction::HitElementContext oldContext = hitContext(score, { ElementType::NOTE, true /*first note*/ });

    //! [GIVEN] User selected new note that is located after the previous selected note
    INotationInteraction::HitElementContext newContext = hitContext(score, { ElementType::NOTE, false /*last note*/ });

    EXPECT_CALL(*m_interaction, hitElement(_, _))
    .WillOnce(Return(newContext.element));

    EXPECT_CALL(*m_interaction, hitStaff(_))
    .WillOnce(Return(newContext.element->staff()));

    //! [GIVEN] The new hit element context with new note will be set
    EXPECT_CALL(*m_interaction, setHitElementContext(newContext))
    .Times(1);

    EXPECT_CALL(*m_interaction, hitElementContext())
    .Times(1)
    .WillOnce(ReturnRef(newContext));

    //! [GIVEN] No note enter mode, no playing
    EXPECT_CALL(m_view, isNoteEnterMode())
    .WillOnce(Return(false));

    ON_CALL(*m_playbackController, isPlaying())
    .WillByDefault(Return(false));

    //! [THEN] We will select and play selected note, but no seek
    std::vector<EngravingItem*> selectElements = { newContext.element };
    EXPECT_CALL(*m_interaction, select(selectElements, _, _))
    .Times(1)
    .WillOnce([newContext] { newContext.element->setSelected(true); });

    //! [THEN] seek to the element before playing it
    {
        InSequence seq;

        //! [THEN] We will seek first note in the range
        EXPECT_CALL(*m_playbackController, seekElement(oldContext.element, FLUSH_SOUND))
        .Times(1);

        std::vector<const EngravingItem*> playElements = { newContext.element };
        EXPECT_CALL(*m_playbackController, playElements(playElements, m_playParams, false))
        .Times(1);
    }

    EXPECT_CALL(*m_playbackController, seekElement(newContext.element, FLUSH_SOUND))
    .Times(0);

    //! [GIVEN] There is a range selection with two notes
    ON_CALL(*m_selection, isRange())
    .WillByDefault(Return(true));

    selectElements.push_back(oldContext.element);
    EXPECT_CALL(*m_selection, elements())
    .WillOnce(ReturnRef(selectElements));

    //! [WHEN] User pressed left mouse button with ShiftModifier on the new note
    m_controller->mousePressEvent(make_mousePressEvent(Qt::LeftButton, Qt::ShiftModifier, QPointF(100, 100)));
}

/**
 * @brief Mouse_Press_On_Selected_Selected_Range
 * @details User pressed left mouse button on already selected range
 *           The selection shouldn't be changed, but the first measure in the range should be seeked
 */
TEST_F(NotationViewInputControllerTests, Mouse_Press_On_Already_Selected_Range)
{
    //! [GIVEN] There is a test score
    engraving::MasterScore* score = engraving::ScoreRW::readScore(TEST_SCORE_PATH);

    //! [GIVEN] User selects a measure
    INotationInteraction::HitElementContext context = hitMeasureContext(score, 0 /*first measure*/);

    EXPECT_CALL(*m_interaction, hitElement(_, _))
    .WillOnce(Return(context.element));

    EXPECT_CALL(*m_interaction, hitStaff(_))
    .WillOnce(Return(context.staff));

    //! [GIVEN] The new hit element context with new measure will be set
    EXPECT_CALL(*m_interaction, setHitElementContext(context))
    .Times(1);

    EXPECT_CALL(*m_interaction, hitElementContext())
    .Times(1)
    .WillOnce(ReturnRef(context));

    //! [GIVEN] There is a range selection
    ON_CALL(*m_selection, isRange())
    .WillByDefault(Return(true));
    ON_CALL(*m_selectionRange, containsItem(context.element, _))
    .WillByDefault(Return(true));

    std::vector<EngravingItem*> selectElements = { context.element };
    EXPECT_CALL(*m_selection, elements())
    .WillOnce(ReturnRef(selectElements));

    //! [THEN] We should seek measure from the range
    EXPECT_CALL(*m_playbackController, seekElement(context.element, FLUSH_SOUND))
    .Times(1);

    //! [THEN] No selection change
    EXPECT_CALL(*m_interaction, select(_, _, _))
    .Times(0);

    //! [WHEN] User pressed left mouse button
    m_controller->mousePressEvent(make_mousePressEvent(Qt::LeftButton, Qt::NoModifier, QPointF(100, 100)));
}

/**
 * @brief Mouse_Press_Shift_On_Selected_Selected_Range
 * @details User pressed left mouse button with Shift on already selected range
 *          This should result in a call to `select`, to extend/diminish the selection
 */
TEST_F(NotationViewInputControllerTests, Mouse_Press_Shift_On_Already_Selected_Range)
{
    //! [GIVEN] There is a test score
    engraving::MasterScore* score = engraving::ScoreRW::readScore(TEST_SCORE_PATH);

    //! [GIVEN] User selects a measure
    INotationInteraction::HitElementContext context = hitMeasureContext(score, 0 /*first measure*/);

    EXPECT_CALL(*m_interaction, hitElement(_, _))
    .WillOnce(Return(context.element));

    EXPECT_CALL(*m_interaction, hitStaff(_))
    .WillOnce(Return(context.staff));

    //! [GIVEN] The new hit element context with new measure will be set
    EXPECT_CALL(*m_interaction, setHitElementContext(context))
    .Times(1);

    EXPECT_CALL(*m_interaction, hitElementContext())
    .Times(1)
    .WillOnce(ReturnRef(context));

    //! [GIVEN] There is a range selection
    ON_CALL(*m_selection, isRange())
    .WillByDefault(Return(true));
    ON_CALL(*m_selectionRange, containsItem(context.element, _))
    .WillByDefault(Return(true));

    //! [THEN] We should seek measure from the range
    EXPECT_CALL(*m_playbackController, seekElement(context.element, FLUSH_SOUND))
    .Times(1);

    //! [THEN] Selection is extended/diminished
    std::vector<EngravingItem*> selectElements = { context.element };
    EXPECT_CALL(*m_interaction, select(selectElements, _, _))
    .Times(1);

    EXPECT_CALL(*m_selection, elements())
    .WillOnce(ReturnRef(selectElements));

    //! [WHEN] User pressed left mouse button
    m_controller->mousePressEvent(make_mousePressEvent(Qt::LeftButton, Qt::ShiftModifier, QPointF(100, 100)));
}

/**
 * @brief Mouse_Press_On_Already_Selected_Element
 * @details User pressed on already selected note
 *          The selected note should not be selected again, but should be played and seeked
 */
TEST_F(NotationViewInputControllerTests, Mouse_Press_On_Already_Selected_Element)
{
    //! [GIVEN] There is a test score
    engraving::MasterScore* score = engraving::ScoreRW::readScore(TEST_SCORE_PATH);

    //! [GIVEN] Previous selected note
    INotationInteraction::HitElementContext oldContext = hitContext(score, { ElementType::NOTE });
    oldContext.element->setSelected(true);

    //! [GIVEN] User pressed on the previous selected note
    INotationInteraction::HitElementContext newContext = oldContext;

    EXPECT_CALL(*m_interaction, hitElement(_, _))
    .WillOnce(Return(newContext.element));

    EXPECT_CALL(*m_interaction, hitStaff(_))
    .WillOnce(Return(newContext.element->staff()));

    EXPECT_CALL(*m_interaction, setHitElementContext(newContext))
    .Times(1);

    std::vector<EngravingItem*> selectedElements = { oldContext.element };
    ON_CALL(*m_selection, elements())
    .WillByDefault(ReturnRef(selectedElements));

    //! [GIVEN] No note enter mode, no playing
    EXPECT_CALL(m_view, isNoteEnterMode())
    .WillOnce(Return(false));

    ON_CALL(*m_playbackController, isPlaying())
    .WillByDefault(Return(false));

    //! [THEN] We will no select already selected note, but play and seek
    EXPECT_CALL(*m_interaction, select(_, _, _))
    .Times(0);

    //! [THEN] seek to the element before playing it
    {
        InSequence seq;

        EXPECT_CALL(*m_playbackController, seekElement(newContext.element, FLUSH_SOUND))
        .Times(1);

        std::vector<const EngravingItem*> playElements = { newContext.element };
        EXPECT_CALL(*m_playbackController, playElements(playElements, m_playParams, false))
        .Times(1);
    }

    //! [GIVEN] There is no a range selection
    ON_CALL(*m_selection, isRange())
    .WillByDefault(Return(false));

    //! [WHEN] User pressed left mouse button with NoModifier on the new note
    m_controller->mousePressEvent(make_mousePressEvent(Qt::LeftButton, Qt::NoModifier, QPointF(100, 100)));
}

/**
 * @brief Mouse_Press_On_Range
 * @details User pressed selected new measure with ShiftModifier
 *          The new measure should be selected, shouldn't be played, previous measure should be seeked
 */
TEST_F(NotationViewInputControllerTests, Mouse_Press_On_Range)
{
    //! [GIVEN] There is a test score
    engraving::MasterScore* score = engraving::ScoreRW::readScore(TEST_SCORE_PATH);

    //! [GIVEN] Previous selected measure
    INotationInteraction::HitElementContext oldContext = hitMeasureContext(score, 0 /*first measure*/);

    //! [GIVEN] User selected new measure that is located after the previous selected measure
    INotationInteraction::HitElementContext newContext = hitMeasureContext(score, 1 /*second measure*/);
    EXPECT_CALL(*m_interaction, hitElement(_, _))
    .WillOnce(Return(newContext.element));

    EXPECT_CALL(*m_interaction, hitStaff(_))
    .WillOnce(Return(newContext.staff));

    //! [GIVEN] The new hit element context with new measure will be set
    EXPECT_CALL(*m_interaction, setHitElementContext(newContext))
    .Times(1);

    EXPECT_CALL(*m_interaction, hitElementContext())
    .Times(1)
    .WillOnce(ReturnRef(newContext));

    //! [GIVEN] No note enter mode, no playing
    EXPECT_CALL(m_view, isNoteEnterMode())
    .WillOnce(Return(false));

    ON_CALL(*m_playbackController, isPlaying())
    .WillByDefault(Return(false));

    //! [THEN] We will select new measure
    std::vector<EngravingItem*> selectElements = { newContext.element };
    EXPECT_CALL(*m_interaction, select(selectElements, _, _))
    .Times(1)
    .WillOnce([newContext] { newContext.element->setSelected(true); });

    //! [GIVEN] There is a range selection with two measures
    ON_CALL(*m_selection, isRange())
    .WillByDefault(Return(true));

    //! [THEN] No play measure
    std::vector<const EngravingItem*> playElements = { newContext.element };
    EXPECT_CALL(*m_playbackController, playElements(playElements, m_playParams, false))
    .Times(0);

    //! [THEN] Because it's a range selection, we should start playing from first measure in the range
    EXPECT_CALL(*m_playbackController, seekElement(oldContext.element, FLUSH_SOUND))
    .Times(1);

    selectElements.push_back(oldContext.element);
    EXPECT_CALL(*m_selection, elements())
    .WillOnce(ReturnRef(selectElements));

    //! [WHEN] User pressed left mouse button with ShiftModifier on the new note
    m_controller->mousePressEvent(make_mousePressEvent(Qt::LeftButton, Qt::ShiftModifier, QPointF(100, 100)));
}

/**
 * @brief Mouse_Press_On_Range_Context_Menu
 * @details The user pressed the right button on the selected measure
 *          The selection shouldn't be changed, context menu should be opened for selected measure
 */
TEST_F(NotationViewInputControllerTests, Mouse_Press_On_Range_Context_Menu)
{
    //! [GIVEN] There is a test score
    engraving::MasterScore* score = engraving::ScoreRW::readScore(TEST_SCORE_PATH);

    //! [GIVEN] User selected a measure
    INotationInteraction::HitElementContext selectMeasureContext = hitMeasureContext(score, 0 /*first measure*/);

    //! [GIVEN] User pressed the right button on the selected measure, same context
    INotationInteraction::HitElementContext contextMenuOnMeasureContext = selectMeasureContext;

    EXPECT_CALL(*m_interaction, hitElement(_, _))
    .WillOnce(Return(selectMeasureContext.element))
    //! right button click
    .WillOnce(Return(contextMenuOnMeasureContext.element));

    EXPECT_CALL(*m_interaction, hitStaff(_))
    .WillOnce(Return(selectMeasureContext.staff))
    //! right button click
    .WillOnce(Return(contextMenuOnMeasureContext.staff));

    //! [GIVEN] The new hit element context with new measure will be set
    EXPECT_CALL(*m_interaction, setHitElementContext(selectMeasureContext))
    .WillOnce(Return())
    //! right button click
    .WillOnce(Return());

    EXPECT_CALL(*m_interaction, hitElementContext())
    .WillOnce(ReturnRef(selectMeasureContext))
    //! right button click
    .WillOnce(ReturnRef(contextMenuOnMeasureContext))
#if QT_VERSION < QT_VERSION_CHECK(6, 9, 0)
    .WillOnce(ReturnRef(contextMenuOnMeasureContext)) // for context menu
#endif
    ;

    //! [GIVEN] No note enter mode, no playing
    EXPECT_CALL(m_view, isNoteEnterMode())
    .WillRepeatedly(Return(false));

    EXPECT_CALL(*m_playbackController, isPlaying())
    .WillRepeatedly(Return(false));

    //! [THEN] We will select new measure only one time
    std::vector<EngravingItem*> selectElements = { selectMeasureContext.element };
    EXPECT_CALL(*m_interaction, select(selectElements, _, _))
    .Times(1);

    EXPECT_CALL(*m_selection, isRange())
    .WillRepeatedly(Return(true));

    //! [GIVEN] Element is in selected range at the moment that it is selected for the second time
    EXPECT_CALL(*m_selectionRange, containsItem(contextMenuOnMeasureContext.element, _))
    .WillOnce(Return(true));

    std::vector<const EngravingItem*> playElements = { selectMeasureContext.element };
    EXPECT_CALL(*m_playbackController, playElements(playElements, m_playParams, false))
    .Times(0);

    EXPECT_CALL(*m_playbackController, seekElement(selectMeasureContext.element, FLUSH_SOUND))
    .WillOnce(Return())
    //! right button click
    .WillOnce(Return());

    //! [THEN] The selection shouldn't be changed
    EXPECT_CALL(*m_selection, elements())
    .WillRepeatedly(ReturnRef(selectElements));

#if QT_VERSION >= QT_VERSION_CHECK(6, 9, 0)
    //! Note: the context menu itself is shown by AbstractNotationPaintView::event
#else
    //! [THEN] Show context menu for measure
    EXPECT_CALL(m_view, showContextMenu(contextMenuOnMeasureContext.element->type(), _))
    .Times(1);
#endif

    //! [WHEN] User pressed left mouse button with ShiftModifier on the new measure
    m_controller->mousePressEvent(make_mousePressEvent(Qt::LeftButton, Qt::ShiftModifier, QPointF(100, 100)));

    //! [WHEN] User pressed right mouse button with NoModifier on the selected measure
    m_controller->mousePressEvent(make_mousePressEvent(Qt::RightButton, Qt::NoModifier, QPointF(100, 100)));
}

/**
 * @brief Mouse_Press_On_Range_Context_Menu_New_Selection
 * @details The user pressed the right button on the new measure
 *          The selection should be changed, context menu should be opened for new measure
 */
TEST_F(NotationViewInputControllerTests, Mouse_Press_On_Range_Context_Menu_New_Selection)
{
    //! [GIVEN] There is a test score
    engraving::MasterScore* score = engraving::ScoreRW::readScore(TEST_SCORE_PATH);

    //! [GIVEN] User selected a measure
    INotationInteraction::HitElementContext selectMeasureContext = hitMeasureContext(score, 0 /*first measure*/);

    //! [GIVEN] User pressed the right button on the selected measure, same context
    INotationInteraction::HitElementContext contextMenuOnMeasureContext = hitMeasureContext(score, 1 /*second measure*/);

    EXPECT_CALL(*m_interaction, hitElement(_, _))
    .WillOnce(Return(selectMeasureContext.element))
    //! right button click
    .WillOnce(Return(contextMenuOnMeasureContext.element));

    EXPECT_CALL(*m_interaction, hitStaff(_))
    .WillOnce(Return(selectMeasureContext.staff))
    //! right button click
    .WillOnce(Return(contextMenuOnMeasureContext.staff));

    EXPECT_CALL(*m_interaction, setHitElementContext(selectMeasureContext))
    .WillOnce(Return());
    EXPECT_CALL(*m_interaction, setHitElementContext(contextMenuOnMeasureContext))
    .WillOnce(Return());

    EXPECT_CALL(*m_interaction, hitElementContext())
    .WillOnce(ReturnRef(selectMeasureContext))
    //! right button click
    .WillOnce(ReturnRef(contextMenuOnMeasureContext))
#if QT_VERSION < QT_VERSION_CHECK(6, 9, 0)
    .WillOnce(ReturnRef(contextMenuOnMeasureContext)) // for context menu
#endif
    ;

    //! [GIVEN] No note enter mode, no playing
    EXPECT_CALL(m_view, isNoteEnterMode())
    .WillRepeatedly(Return(false));

    EXPECT_CALL(*m_playbackController, isPlaying())
    .WillRepeatedly(Return(false));

    EXPECT_CALL(*m_selection, isRange())
    .WillRepeatedly(Return(true));

    //! [THEN] The selection should be changed
    std::vector<EngravingItem*> selectElements = { selectMeasureContext.element };
    EXPECT_CALL(*m_interaction, select(selectElements, _, _))
    .Times(1);

    std::vector<EngravingItem*> contextMenuSelectElements = { contextMenuOnMeasureContext.element };
    EXPECT_CALL(*m_interaction, select(contextMenuSelectElements, _, _))
    .WillOnce(Return());

    EXPECT_CALL(*m_selection, elements())
    .WillOnce(ReturnRef(selectElements))
    .WillOnce(ReturnRef(contextMenuSelectElements));

    //! [GIVEN] New element is not in selected range at the moment that it is selected
    EXPECT_CALL(*m_selectionRange, containsItem(contextMenuOnMeasureContext.element, _))
    .WillOnce(Return(false));

    EXPECT_CALL(*m_playbackController, playElements(_, m_playParams, false))
    .Times(0);

    //! [THEN] We will seek each measures
    EXPECT_CALL(*m_playbackController, seekElement(selectMeasureContext.element, FLUSH_SOUND))
    .WillOnce(Return());

    EXPECT_CALL(*m_playbackController, seekElement(contextMenuOnMeasureContext.element, FLUSH_SOUND))
    .WillOnce(Return());

#if QT_VERSION >= QT_VERSION_CHECK(6, 9, 0)
    //! Note: the context menu itself is shown by AbstractNotationPaintView::event
#else
    //! [THEN] Show context menu for new measure
    EXPECT_CALL(m_view, showContextMenu(contextMenuOnMeasureContext.element->type(), _))
    .Times(1);
#endif

    //! [WHEN] User pressed left mouse button with ShiftModifier on the new measure
    m_controller->mousePressEvent(make_mousePressEvent(Qt::LeftButton, Qt::ShiftModifier, QPointF(100, 100)));

    //! [WHEN] User pressed right mouse button with NoModifier on the selected measure
    m_controller->mousePressEvent(make_mousePressEvent(Qt::RightButton, Qt::NoModifier, QPointF(100, 100)));
}

namespace {
class ControlledViewWithSafeRectMock : public ControlledViewMock
{
public:
    MOCK_METHOD(muse::RectF, safeViewRect, (), (const, override));
};

class TestNotationViewState : public INotationViewState
{
public:
    TestNotationViewState()
    {
        m_zoomType.val = ZoomType::Percentage;
    }

    muse::Ret read(const engraving::MscReader&, const muse::io::path_t& = "") override { return muse::make_ok(); }
    muse::Ret write(engraving::MscWriter&, const muse::io::path_t& = "") override { return muse::make_ok(); }

    bool isMatrixInited() const override { return m_isMatrixInited; }
    void setMatrixInited(bool inited) override { m_isMatrixInited = inited; }

    muse::draw::Transform matrix() const override { return m_matrix; }
    muse::async::Channel<muse::draw::Transform, NotationPaintView*> matrixChanged() const override { return m_matrixChanged; }
    void setMatrix(const muse::draw::Transform& matrix, NotationPaintView*) override { m_matrix = matrix; }

    muse::ValCh<int> zoomPercentage() const override { return {}; }

    muse::ValCh<ZoomType> zoomType() const override { return m_zoomType; }
    void setZoomType(ZoomType type) override { m_zoomType.val = type; }

    ViewMode viewMode() const override { return ViewMode::PAGE; }
    void setViewMode(const ViewMode&) override {}

    int centerTick() const override { return -1; }
    void setCenterTick(int) override {}

    muse::async::Notification stateChanged() const override { return {}; }
    void makeDefault() override {}

private:
    bool m_isMatrixInited = false;
    muse::draw::Transform m_matrix;
    muse::async::Channel<muse::draw::Transform, NotationPaintView*> m_matrixChanged;
    muse::ValCh<ZoomType> m_zoomType;
};

class RecordingNotationPainting : public INotationPainting
{
public:
    void setViewMode(const ViewMode&) override {}
    ViewMode viewMode() const override { return ViewMode::PAGE; }
    muse::async::Notification viewModeChanged() const override { return {}; }

    int pageCount() const override { return 1; }
    muse::SizeF pageSizeInch() const override { return muse::SizeF(8.27, 11.69); }
    muse::SizeF pageSizeInch(const Options&) const override { return muse::SizeF(8.27, 11.69); }

    void paintView(muse::draw::Painter* painter, const muse::RectF& frameRect, bool) override
    {
        lastWorldTransform = painter->worldTransform();
        lastFrameRect = frameRect;
        ++paintViewCount;
    }

    void paintPdf(muse::draw::Painter*, const Options&) override {}
    void paintPrint(muse::draw::Painter*, const Options&) override {}
    void paintPng(muse::draw::Painter*, const Options&) override {}

    muse::draw::Transform lastWorldTransform;
    muse::RectF lastFrameRect;
    int paintViewCount = 0;
};

class TestNotationNoteInput : public INotationNoteInput
{
public:
    bool isNoteInputMode() const override { return false; }
    const NoteInputState& state() const override { return m_state; }

    void startNoteInput(NoteInputMethod, bool) override {}
    void endNoteInput(bool) override {}

    muse::async::Channel<bool> noteInputStarted() const override { return {}; }
    muse::async::Notification noteInputEnded() const override { return {}; }

    bool usingNoteInputMethod(NoteInputMethod) const override { return false; }
    void setNoteInputMethod(NoteInputMethod) override {}

    void addNote(const NoteInputParams&, NoteAddingMode) override {}
    void padNote(const Pad&) override {}
    muse::Ret putNote(const muse::PointF&, bool, bool) override { return muse::make_ok(); }
    void removeNote(const muse::PointF&) override {}

    void addTuplet(const TupletOptions&) override {}

    void doubleNoteInputDuration() override {}
    void halveNoteInputDuration() override {}

    void addSlur(mu::engraving::Slur*) override {}
    void resetSlur() override {}

    void addTie() override {}
    void addLaissezVib() override {}

    void setInputNote(const NoteInputParams&) override {}
    void setInputNotes(const NoteValList&) override {}
    void moveInputNotes(bool, PitchMode) override {}

    void setRestMode(bool) override {}
    void setAccidental(AccidentalType) override {}
    void setArticulation(SymbolId) override {}
    void setDrumNote(int) override {}
    void setCurrentVoice(voice_idx_t) override {}
    void setCurrentTrack(track_idx_t) override {}

    muse::RectF cursorRect() const override { return {}; }

    muse::async::Notification noteAdded() const override { return {}; }
    muse::async::Notification stateChanged() const override { return {}; }

private:
    NoteInputState m_state;
};

class TestUiContextResolver : public muse::ui::IUiContextResolver
{
public:
    muse::ui::UiContext currentUiContext() const override { return muse::ui::UiCtxUnknown; }
    muse::async::Notification currentUiContextChanged() const override { return {}; }
    bool match(const muse::ui::UiContext&, const muse::ui::UiContext&) const override { return false; }
    bool matchWithCurrent(const muse::ui::UiContext&) const override { return false; }
    bool isShortcutContextAllowed(const std::string&) const override { return false; }
};

class TestActionsDispatcher : public muse::actions::IActionsDispatcher
{
public:
    void dispatch(const muse::actions::ActionCode&) override {}
    void dispatch(const muse::actions::ActionCode&, const muse::actions::ActionData&) override {}
    void dispatch(const muse::actions::ActionQuery&) override {}

    muse::async::Channel<muse::actions::ActionCode> preDispatch() const override { return {}; }
    muse::async::Channel<muse::actions::ActionCode> postDispatch() const override { return {}; }

    void unReg(muse::actions::Actionable*) override {}
    void reg(muse::actions::Actionable*, const muse::actions::ActionCode&, const ActionCallBackWithNameAndData&) override {}
    void reg(muse::actions::Actionable*, const muse::actions::ActionQuery&, const ActionCallBackWithQuery&) override {}
    bool isReg(muse::actions::Actionable*) const override { return false; }
    muse::actions::ActionCodeList actionList() const override { return {}; }
};

class TestNotationPaintView : public AbstractNotationPaintView
{
public:
    TestNotationPaintView()
    {
        static_cast<muse::Injectable&>(*this) = muse::Injectable(muse::modularity::globalCtx());
    }

    using AbstractNotationPaintView::setNotation;
    using AbstractNotationPaintView::setMatrix;
    using AbstractNotationPaintView::setReadonly;
    using AbstractNotationPaintView::setTileCacheEnabled;
    using AbstractNotationPaintView::isInteractiveZoomActive;
    using AbstractNotationPaintView::invalidateSelectionTiles;
    using AbstractNotationPaintView::syncScoreVisualRevision;
    using AbstractNotationPaintView::tileCache;
    using AbstractNotationPaintView::inputController;
    using AbstractNotationPaintView::paint;
    using AbstractNotationPaintView::advanceZoomGlide;
    using AbstractNotationPaintView::isZoomGliding;
    using AbstractNotationPaintView::currentMatrix;

    void resetAndInit(std::optional<ZoomType> zoomType)
    {
        setMatrix(muse::draw::Transform());
        setMatrixInited(false);
        m_initialZoomType = zoomType;
        initZoomAndPosition();
    }

    RectF m_contentRect;
    std::optional<ZoomType> m_initialZoomType;
    bool m_canGlide = false;

protected:
    void onNotationSetup() override {}

    bool canGlideZoom() const override
    {
        return m_canGlide;
    }

    RectF notationContentRect() const override
    {
        return m_contentRect;
    }

    void initZoomAndPosition() override
    {
        inputController()->initZoom(m_initialZoomType);
        inputController()->initCanvasPos();
    }
};

struct ScopedPaintViewIoc
{
    ScopedPaintViewIoc(std::shared_ptr<INotationConfiguration> notationConfig,
                       std::shared_ptr<muse::ui::IUiConfiguration> uiConfig,
                       std::shared_ptr<muse::ui::IUiContextResolver> uiCtxResolver,
                       std::shared_ptr<muse::actions::IActionsDispatcher> dispatcher,
                       std::shared_ptr<context::IGlobalContext> globalContext,
                       std::shared_ptr<playback::IPlaybackController> playbackCtrl = nullptr)
        : m_hasPlaybackCtrl(playbackCtrl != nullptr)
    {
        auto* ioc = muse::modularity::globalIoc();
        ioc->registerExport<INotationConfiguration>("utests", notationConfig);
        ioc->registerExport<muse::ui::IUiConfiguration>("utests", uiConfig);
        ioc->registerExport<muse::ui::IUiContextResolver>("utests", uiCtxResolver);
        ioc->registerExport<muse::actions::IActionsDispatcher>("utests", dispatcher);
        ioc->registerExport<context::IGlobalContext>("utests", globalContext);
        if (m_hasPlaybackCtrl) {
            ioc->registerExport<playback::IPlaybackController>("utests", playbackCtrl);
        }
    }

    ~ScopedPaintViewIoc()
    {
        auto* ioc = muse::modularity::globalIoc();
        if (m_hasPlaybackCtrl) {
            ioc->unregister<playback::IPlaybackController>("utests");
        }
        ioc->unregister<context::IGlobalContext>("utests");
        ioc->unregister<muse::actions::IActionsDispatcher>("utests");
        ioc->unregister<muse::ui::IUiContextResolver>("utests");
        ioc->unregister<muse::ui::IUiConfiguration>("utests");
        ioc->unregister<INotationConfiguration>("utests");
    }

private:
    bool m_hasPlaybackCtrl = false;
};
}

class NotationViewViewportInsetsTests : public ::testing::Test
{
protected:
    void SetUp() override
    {
        m_view = std::make_unique<NiceMock<ControlledViewWithSafeRectMock> >();
        m_configuration = std::make_shared<NiceMock<NotationConfigurationMock> >();
        m_globalContext = std::make_shared<NiceMock<context::GlobalContextMock> >();
        m_notation = std::make_shared<NiceMock<NotationMock> >();
        m_style = std::make_shared<NiceMock<NotationStyleMock> >();
        m_interaction = std::make_shared<NiceMock<NotationInteractionMock> >();
        m_selection = std::make_shared<NiceMock<NotationSelectionMock> >();

        ON_CALL(*m_globalContext, currentNotation()).WillByDefault(Return(m_notation));
        ON_CALL(*m_notation, style()).WillByDefault(Return(m_style));
        ON_CALL(*m_interaction, selection()).WillByDefault(Return(m_selection));
        ON_CALL(*m_view, notationInteraction()).WillByDefault(Return(m_interaction));
        ON_CALL(*m_view, currentScaling()).WillByDefault(Return(1.0));

        ON_CALL(*m_configuration, possibleZoomPercentageList()).WillByDefault(Return(QList<int> { 5, 50, 100, 150, 1600 }));
        ON_CALL(*m_configuration, scalingFromZoomPercentage(_)).WillByDefault([](int pct) {
            return pct / 100.0;
        });
        ON_CALL(*m_configuration, zoomPercentageFromScaling(_)).WillByDefault([](qreal scaling) {
            return static_cast<int>(std::round(scaling * 100.0));
        });

        m_controller = std::make_unique<NotationViewInputController>(m_view.get(), muse::modularity::globalCtx());
        m_controller->configuration.set(m_configuration);
        m_controller->globalContext.set(m_globalContext);
        m_controller->setReadonly(true);
        m_controller->init();
        m_controller->setReadonly(false);
    }

    std::unique_ptr<NiceMock<ControlledViewWithSafeRectMock> > m_view;
    std::shared_ptr<NiceMock<NotationConfigurationMock> > m_configuration;
    std::shared_ptr<NiceMock<context::GlobalContextMock> > m_globalContext;
    std::shared_ptr<NiceMock<NotationMock> > m_notation;
    std::shared_ptr<NiceMock<NotationStyleMock> > m_style;
    std::shared_ptr<NiceMock<NotationInteractionMock> > m_interaction;
    std::shared_ptr<NiceMock<NotationSelectionMock> > m_selection;
    std::unique_ptr<NotationViewInputController> m_controller;
};

TEST_F(NotationViewViewportInsetsTests, SafeViewRect_ZeroInsetIdentityAndClamping)
{
    TestNotationPaintView paintView;
    paintView.setWidth(1200.0);
    paintView.setHeight(800.0);

    // Zero-inset identity
    EXPECT_EQ(paintView.safeViewRect(), RectF(0.0, 0.0, 1200.0, 800.0));
    EXPECT_EQ(paintView.viewport(), RectF(0.0, 0.0, 1200.0, 800.0));
    EXPECT_EQ(paintView.viewportTopLeft(), PointF(0.0, 0.0));

    // Normal floating-chrome insets
    paintView.setLeftViewportInset(300.0);
    paintView.setRightViewportInset(250.0);
    paintView.setTopViewportInset(96.0);
    paintView.setBottomViewportInset(48.0);
    EXPECT_EQ(paintView.safeViewRect(), RectF(300.0, 96.0, 650.0, 656.0));

    // Logical viewport and topLeft map safeViewRect through m_matrix.inverted()
    muse::draw::Transform matrix;
    matrix.scale(2.0, 2.0);
    paintView.setMatrix(matrix);
    EXPECT_NEAR(paintView.viewportTopLeft().x(), 150.0, 1e-6);
    EXPECT_NEAR(paintView.viewportTopLeft().y(), 48.0, 1e-6);
    EXPECT_NEAR(paintView.viewport().width(), 325.0, 1e-6);
    EXPECT_NEAR(paintView.viewport().height(), 328.0, 1e-6);

    // Negative and NaN insets sanitize to 0
    paintView.setLeftViewportInset(-25.0);
    EXPECT_DOUBLE_EQ(paintView.leftViewportInset(), 0.0);
    paintView.setRightViewportInset(std::numeric_limits<qreal>::quiet_NaN());
    EXPECT_DOUBLE_EQ(paintView.rightViewportInset(), 0.0);

    // Oversized insets clamp to 45% per edge
    paintView.setWidth(1000.0);
    paintView.setHeight(800.0);
    paintView.setLeftViewportInset(600.0);
    paintView.setRightViewportInset(700.0);
    paintView.setTopViewportInset(500.0);
    paintView.setBottomViewportInset(500.0);
    EXPECT_EQ(paintView.safeViewRect(), RectF(450.0, 360.0, 100.0, 80.0));

    // Tiny view enforces minimum 1.0 x 1.0 safe area
    paintView.setWidth(4.0);
    paintView.setHeight(4.0);
    EXPECT_DOUBLE_EQ(paintView.safeViewRect().width(), 1.0);
    EXPECT_DOUBLE_EQ(paintView.safeViewRect().height(), 1.0);

    // Zero-sized view keeps viewport invalid so layout init waits for real geometry
    paintView.setWidth(0.0);
    paintView.setHeight(0.0);
    EXPECT_FALSE(paintView.viewport().isValid());

    // Default IControlledView::safeViewRect() matches full view bounds
    NiceMock<ControlledViewMock> defaultView;
    ON_CALL(defaultView, width()).WillByDefault(Return(1280.0));
    ON_CALL(defaultView, height()).WillByDefault(Return(720.0));
    EXPECT_EQ(defaultView.safeViewRect(), RectF(0.0, 0.0, 1280.0, 720.0));
}

TEST_F(NotationViewViewportInsetsTests, DeferInsetZoomUpdate_PropertyAndSignals)
{
    TestNotationPaintView paintView;
    paintView.setWidth(1200.0);
    paintView.setHeight(800.0);

    int insetsSignals = 0;
    int deferSignals = 0;
    QObject::connect(&paintView, &AbstractNotationPaintView::viewportInsetsChanged, [&insetsSignals]() {
        ++insetsSignals;
    });
    QObject::connect(&paintView, &AbstractNotationPaintView::deferInsetZoomUpdateChanged, [&deferSignals]() {
        ++deferSignals;
    });

    EXPECT_FALSE(paintView.deferInsetZoomUpdate());
    paintView.setDeferInsetZoomUpdate(false);
    EXPECT_EQ(deferSignals, 0);

    paintView.setDeferInsetZoomUpdate(true);
    EXPECT_TRUE(paintView.deferInsetZoomUpdate());
    EXPECT_EQ(deferSignals, 1);

    paintView.setLeftViewportInset(280.0);
    paintView.setLeftViewportInset(280.0);
    EXPECT_EQ(insetsSignals, 1);

    paintView.setDeferInsetZoomUpdate(false);
    EXPECT_FALSE(paintView.deferInsetZoomUpdate());
    EXPECT_EQ(deferSignals, 2);
}

TEST_F(NotationViewViewportInsetsTests, ZoomToPageWidth_SafeViewRectAndZeroInsetIdentity)
{
    constexpr double PAGE_WIDTH_INCHES = 8.0;
    const qreal pageWidth = PAGE_WIDTH_INCHES * mu::engraving::DPI + 2 * mu::engraving::MScore::horizontalPageGapOdd;

    ON_CALL(*m_style, styleValue(mu::engraving::Sid::pageWidth))
    .WillByDefault(Return(mu::engraving::PropertyValue(PAGE_WIDTH_INCHES)));

    ON_CALL(*m_view, width()).WillByDefault(Return(1400.0));
    ON_CALL(*m_view, height()).WillByDefault(Return(900.0));

    // Zero-inset identity: uses full width and legacy origin focus PointF()
    ON_CALL(*m_view, safeViewRect()).WillByDefault(Return(RectF(0.0, 0.0, 1400.0, 900.0)));
    qreal actualScale = 0.0;
    PointF actualFocus;
    EXPECT_CALL(*m_view, setZoomType(ZoomType::PageWidth)).Times(1);
    EXPECT_CALL(*m_view, setScaling(_, _, false))
    .WillOnce(::testing::DoAll(SaveArg<0>(&actualScale), SaveArg<1>(&actualFocus)));

    m_controller->zoomToPageWidth();
    EXPECT_NEAR(actualScale, 1400.0 / pageWidth, 1e-6);
    EXPECT_DOUBLE_EQ(actualFocus.x(), 0.0);
    EXPECT_DOUBLE_EQ(actualFocus.y(), 0.0);

    // With floating insets: uses safe width and safe center focus
    const RectF safe(300.0, 96.0, 800.0, 756.0);
    ON_CALL(*m_view, safeViewRect()).WillByDefault(Return(safe));
    EXPECT_CALL(*m_view, setZoomType(ZoomType::PageWidth)).Times(1);
    EXPECT_CALL(*m_view, setScaling(_, _, false))
    .WillOnce(::testing::DoAll(SaveArg<0>(&actualScale), SaveArg<1>(&actualFocus)));

    m_controller->zoomToPageWidth();
    EXPECT_NEAR(actualScale, 800.0 / pageWidth, 1e-6);
    EXPECT_NEAR(actualFocus.x(), safe.center().x(), 1e-6);
    EXPECT_NEAR(actualFocus.y(), safe.center().y(), 1e-6);
}

TEST_F(NotationViewViewportInsetsTests, ZoomToWholePage_SafeViewRectAndZeroInsetIdentity)
{
    constexpr double PAGE_WIDTH_INCHES = 8.0;
    constexpr double PAGE_HEIGHT_INCHES = 11.0;
    const qreal pageWidth = PAGE_WIDTH_INCHES * mu::engraving::DPI + 2 * mu::engraving::MScore::horizontalPageGapOdd;
    const qreal pageHeight = PAGE_HEIGHT_INCHES * mu::engraving::DPI + 2 * mu::engraving::MScore::horizontalPageGapOdd;

    ON_CALL(*m_style, styleValue(mu::engraving::Sid::pageWidth))
    .WillByDefault(Return(mu::engraving::PropertyValue(PAGE_WIDTH_INCHES)));
    ON_CALL(*m_style, styleValue(mu::engraving::Sid::pageHeight))
    .WillByDefault(Return(mu::engraving::PropertyValue(PAGE_HEIGHT_INCHES)));

    ON_CALL(*m_view, width()).WillByDefault(Return(1400.0));
    ON_CALL(*m_view, height()).WillByDefault(Return(900.0));

    // Zero-inset identity
    ON_CALL(*m_view, safeViewRect()).WillByDefault(Return(RectF(0.0, 0.0, 1400.0, 900.0)));
    qreal zeroInsetScale = 0.0;
    PointF actualFocus;
    EXPECT_CALL(*m_view, setZoomType(ZoomType::WholePage)).Times(1);
    EXPECT_CALL(*m_view, setScaling(_, _, false))
    .WillOnce(::testing::DoAll(SaveArg<0>(&zeroInsetScale), SaveArg<1>(&actualFocus)));

    m_controller->zoomToWholePage();
    EXPECT_NEAR(zeroInsetScale, std::min(1400.0 / pageWidth, 900.0 / pageHeight), 1e-6);
    EXPECT_DOUBLE_EQ(actualFocus.x(), 0.0);
    EXPECT_DOUBLE_EQ(actualFocus.y(), 0.0);

    // With floating insets (width-limited by left + right panes)
    const RectF safe(300.0, 96.0, 500.0, 756.0);
    ON_CALL(*m_view, safeViewRect()).WillByDefault(Return(safe));
    qreal insetScale = 0.0;
    EXPECT_CALL(*m_view, setZoomType(ZoomType::WholePage)).Times(1);
    EXPECT_CALL(*m_view, setScaling(_, _, false))
    .WillOnce(::testing::DoAll(SaveArg<0>(&insetScale), SaveArg<1>(&actualFocus)));

    m_controller->zoomToWholePage();
    EXPECT_NEAR(insetScale, std::min(500.0 / pageWidth, 756.0 / pageHeight), 1e-6);
    EXPECT_LT(insetScale, zeroInsetScale);
    EXPECT_NEAR(actualFocus.x(), safe.center().x(), 1e-6);
    EXPECT_NEAR(actualFocus.y(), safe.center().y(), 1e-6);
}

TEST_F(NotationViewViewportInsetsTests, InitCanvasPosAndZoomFocus_UseSafeViewRect)
{
    ON_CALL(*m_view, width()).WillByDefault(Return(1400.0));
    ON_CALL(*m_view, height()).WillByDefault(Return(900.0));
    ON_CALL(*m_view, notationContentRect()).WillByDefault(Return(RectF(0.0, 0.0, 500.0, 600.0)));

    // Asymmetric insets: left = 300, top = 100 -> safe = (300, 100, 1100, 800)
    const RectF safe(300.0, 100.0, 1100.0, 800.0);
    ON_CALL(*m_view, safeViewRect()).WillByDefault(Return(safe));
    ON_CALL(*m_view, viewportTopLeft()).WillByDefault(Return(PointF(300.0, 100.0)));

    qreal dx = 0.0;
    qreal dy = 0.0;
    EXPECT_CALL(*m_view, moveCanvas(_, _))
    .WillOnce(::testing::DoAll(SaveArg<0>(&dx), SaveArg<1>(&dy), Return(true)));

    m_controller->initCanvasPos();
    // Centered inside safe [300..1400] x [100..900] -> origin at (600, 200)
    EXPECT_NEAR(dx, 600.0, 1e-6);
    EXPECT_NEAR(dy, 200.0, 1e-6);

    // Zoom in with no selection focuses at safe.center()
    ON_CALL(*m_selection, isNone()).WillByDefault(Return(true));
    PointF zoomFocus;
    EXPECT_CALL(*m_view, setScaling(_, _, true))
    .WillOnce(SaveArg<1>(&zoomFocus));
    m_controller->zoomIn();
    EXPECT_NEAR(zoomFocus.x(), safe.center().x(), 1e-6);
    EXPECT_NEAR(zoomFocus.y(), safe.center().y(), 1e-6);

    // Zoom in with selection occluded behind left/top panes clamps focus into safe rect
    ON_CALL(*m_selection, isNone()).WillByDefault(Return(false));
    ON_CALL(*m_selection, canvasBoundingRect()).WillByDefault(Return(RectF(0.0, 0.0, 20.0, 20.0)));
    ON_CALL(*m_view, fromLogical(PointF(10.0, 10.0))).WillByDefault(Return(PointF(50.0, 20.0)));
    EXPECT_CALL(*m_view, setScaling(_, _, true))
    .WillOnce(SaveArg<1>(&zoomFocus));
    m_controller->zoomIn();
    EXPECT_NEAR(zoomFocus.x(), safe.left(), 1e-6);
    EXPECT_NEAR(zoomFocus.y(), safe.top(), 1e-6);

    // startOfScore anchors to safe viewportTopLeft + screen padding
    EXPECT_CALL(*m_view, moveCanvas(_, _))
    .WillOnce(::testing::DoAll(SaveArg<0>(&dx), SaveArg<1>(&dy), Return(true)));
    m_controller->startOfScore();
    EXPECT_NEAR(dx, 325.0, 1e-6);
    EXPECT_NEAR(dy, 125.0, 1e-6);
}

TEST_F(NotationViewViewportInsetsTests, ZoomToTwoPages_RespectsSafeViewRect)
{
    constexpr double PAGE_WIDTH_INCHES = 8.0;
    constexpr double PAGE_HEIGHT_INCHES = 11.0;
    const qreal pageWidth = PAGE_WIDTH_INCHES * mu::engraving::DPI + 2 * mu::engraving::MScore::horizontalPageGapOdd;
    const qreal pageHeight = PAGE_HEIGHT_INCHES * mu::engraving::DPI + 2 * mu::engraving::MScore::horizontalPageGapOdd;

    ON_CALL(*m_style, styleValue(mu::engraving::Sid::pageWidth))
    .WillByDefault(Return(mu::engraving::PropertyValue(PAGE_WIDTH_INCHES)));
    ON_CALL(*m_style, styleValue(mu::engraving::Sid::pageHeight))
    .WillByDefault(Return(mu::engraving::PropertyValue(PAGE_HEIGHT_INCHES)));

    muse::ValCh<muse::Orientation> horizontalOrientation;
    horizontalOrientation.val = muse::Orientation::Horizontal;
    ON_CALL(*m_configuration, canvasOrientation()).WillByDefault(Return(horizontalOrientation));

    ON_CALL(*m_view, width()).WillByDefault(Return(1600.0));
    ON_CALL(*m_view, height()).WillByDefault(Return(900.0));

    const RectF safe(300.0, 96.0, 1000.0, 756.0);
    ON_CALL(*m_view, safeViewRect()).WillByDefault(Return(safe));

    qreal actualScale = 0.0;
    PointF actualFocus;
    EXPECT_CALL(*m_view, setZoomType(ZoomType::TwoPages)).Times(1);
    EXPECT_CALL(*m_view, setScaling(_, _, false))
    .WillOnce(::testing::DoAll(SaveArg<0>(&actualScale), SaveArg<1>(&actualFocus)));

    m_controller->zoomToTwoPages();
    const qreal expectedScale = std::min(756.0 / pageHeight, 1000.0 / (pageWidth * 2.0 + 50.0));
    EXPECT_NEAR(actualScale, expectedScale, 1e-6);
    EXPECT_NEAR(actualFocus.x(), safe.center().x(), 1e-6);
    EXPECT_NEAR(actualFocus.y(), safe.center().y(), 1e-6);
}

TEST_F(NotationViewViewportInsetsTests, ScreenSpaceCentering_InitWholePageAndInsetTransition)
{
    constexpr double PAGE_WIDTH_INCHES = 8.27;
    constexpr double PAGE_HEIGHT_INCHES = 11.69;
    const RectF pageRect(0.0, 0.0, PAGE_WIDTH_INCHES * mu::engraving::DPI, PAGE_HEIGHT_INCHES * mu::engraving::DPI);

    auto viewState = std::make_shared<TestNotationViewState>();
    auto painting = std::make_shared<RecordingNotationPainting>();
    auto noteInput = std::make_shared<TestNotationNoteInput>();
    auto uiConfig = std::make_shared<NiceMock<muse::ui::UiConfigurationMock> >();
    auto uiCtxResolver = std::make_shared<TestUiContextResolver>();
    auto dispatcher = std::make_shared<TestActionsDispatcher>();

    const QPixmap emptyPixmap;
    const muse::ui::ThemeInfo emptyTheme;

    ON_CALL(*m_style, styleValue(mu::engraving::Sid::pageWidth))
    .WillByDefault(Return(mu::engraving::PropertyValue(PAGE_WIDTH_INCHES)));
    ON_CALL(*m_style, styleValue(mu::engraving::Sid::pageHeight))
    .WillByDefault(Return(mu::engraving::PropertyValue(PAGE_HEIGHT_INCHES)));

    ON_CALL(*m_notation, viewState()).WillByDefault(Return(viewState));
    ON_CALL(*m_notation, painting()).WillByDefault(Return(painting));
    ON_CALL(*m_notation, interaction()).WillByDefault(Return(m_interaction));
    ON_CALL(*m_notation, viewMode()).WillByDefault(Return(ViewMode::PAGE));
    ON_CALL(*m_interaction, noteInput()).WillByDefault(Return(noteInput));

    ON_CALL(*m_configuration, defaultZoomType()).WillByDefault(Return(ZoomType::Percentage));
    ON_CALL(*m_configuration, defaultZoom()).WillByDefault(Return(100));
    ON_CALL(*m_configuration, scalingFromZoomPercentage(_)).WillByDefault([](int pct) {
        return pct * 0.0015;
    });
    ON_CALL(*m_configuration, zoomPercentageFromScaling(_)).WillByDefault([](qreal scaling) {
        return static_cast<int>(std::round(scaling / 0.0015));
    });
    ON_CALL(*m_configuration, backgroundUseColor()).WillByDefault(Return(true));
    ON_CALL(*m_configuration, backgroundColor()).WillByDefault(Return(QColor(21, 22, 26)));
    ON_CALL(*m_configuration, backgroundWallpaper()).WillByDefault(ReturnRef(emptyPixmap));
    ON_CALL(*m_configuration, isLimitCanvasScrollArea()).WillByDefault(Return(false));
    ON_CALL(*uiConfig, currentTheme()).WillByDefault(ReturnRef(emptyTheme));

    ScopedPaintViewIoc iocGuard(m_configuration, uiConfig, uiCtxResolver, dispatcher, m_globalContext);

    TestNotationPaintView paintView;
    paintView.m_contentRect = pageRect;
    paintView.setWidth(1600.0);
    paintView.setHeight(1000.0);
    paintView.setReadonly(true);
    paintView.load();
    paintView.setNotation(m_notation);

    // 1. Direct initCanvasPos() at Percentage zoom with Atelier insets (302, 302, 108, 48)
    paintView.setLeftViewportInset(302.0);
    paintView.setRightViewportInset(302.0);
    paintView.setTopViewportInset(108.0);
    paintView.setBottomViewportInset(48.0);
    ASSERT_EQ(paintView.safeViewRect(), RectF(302.0, 108.0, 996.0, 844.0));

    paintView.resetAndInit(ZoomType::Percentage);
    {
        const RectF screenPage = paintView.fromLogical(pageRect);
        const RectF safe = paintView.safeViewRect();
        EXPECT_NEAR(screenPage.center().x(), safe.center().x(), 1.0);
        EXPECT_NEAR(screenPage.center().y(), safe.center().y(), 1.0);
        EXPECT_GE(screenPage.left(), safe.left());
        EXPECT_LE(screenPage.right(), safe.right());
        EXPECT_GE(screenPage.top(), safe.top());
        EXPECT_LE(screenPage.bottom(), safe.bottom());
    }

    // 2. Direct doZoomToWholePage() + initCanvasPos() with Atelier insets (302, 302, 108, 48)
    paintView.resetAndInit(ZoomType::WholePage);
    {
        const RectF screenPage = paintView.fromLogical(pageRect);
        const RectF safe = paintView.safeViewRect();
        EXPECT_NEAR(screenPage.center().x(), safe.center().x(), 1.0);
        EXPECT_NEAR(screenPage.center().y(), safe.center().y(), 1.0);
        EXPECT_GE(screenPage.left(), safe.left());
        EXPECT_LE(screenPage.right(), safe.right());
        EXPECT_GE(screenPage.top(), safe.top());
        EXPECT_LE(screenPage.bottom(), safe.bottom());
    }

    // 3. Insets transition 0 -> (302, 302, 108, 48) in WholePage mode
    paintView.setLeftViewportInset(0.0);
    paintView.setRightViewportInset(0.0);
    paintView.setTopViewportInset(0.0);
    paintView.setBottomViewportInset(0.0);
    paintView.resetAndInit(ZoomType::WholePage);
    {
        const RectF screenPage = paintView.fromLogical(pageRect);
        EXPECT_NEAR(screenPage.center().x(), 800.0, 1.0);
        EXPECT_NEAR(screenPage.center().y(), 500.0, 1.0);
    }

    paintView.setLeftViewportInset(302.0);
    paintView.setRightViewportInset(302.0);
    paintView.setTopViewportInset(108.0);
    paintView.setBottomViewportInset(48.0);
    {
        const RectF screenPage = paintView.fromLogical(pageRect);
        const RectF safe = paintView.safeViewRect();
        EXPECT_NEAR(screenPage.center().x(), safe.center().x(), 1.0);
        EXPECT_NEAR(screenPage.center().y(), safe.center().y(), 1.0);
        EXPECT_GE(screenPage.left(), safe.left());
        EXPECT_LE(screenPage.right(), safe.right());
        EXPECT_GE(screenPage.top(), safe.top());
        EXPECT_LE(screenPage.bottom(), safe.bottom());
    }

    // 4. Insets transition 0 -> (302, 302, 108, 48) and asymmetric right-pane close in Percentage mode
    paintView.setLeftViewportInset(0.0);
    paintView.setRightViewportInset(0.0);
    paintView.setTopViewportInset(0.0);
    paintView.setBottomViewportInset(0.0);
    paintView.resetAndInit(ZoomType::Percentage);

    paintView.setLeftViewportInset(302.0);
    paintView.setRightViewportInset(302.0);
    paintView.setTopViewportInset(108.0);
    paintView.setBottomViewportInset(48.0);
    {
        const RectF screenPage = paintView.fromLogical(pageRect);
        const RectF safe = paintView.safeViewRect();
        EXPECT_NEAR(screenPage.center().x(), safe.center().x(), 1.0);
        EXPECT_NEAR(screenPage.center().y(), safe.center().y(), 1.0);
    }

    paintView.setRightViewportInset(0.0);
    {
        const RectF screenPage = paintView.fromLogical(pageRect);
        const RectF safe = paintView.safeViewRect();
        EXPECT_NEAR(screenPage.center().x(), safe.center().x(), 1.0);
        EXPECT_NEAR(screenPage.center().y(), safe.center().y(), 1.0);
    }
}

TEST_F(NotationViewViewportInsetsTests, Paint_PreservesPainterBaseTransformWhenGuiScalingDiffers)
{
    constexpr double PAGE_WIDTH_INCHES = 8.27;
    constexpr double PAGE_HEIGHT_INCHES = 11.69;
    const RectF pageRect(0.0, 0.0, PAGE_WIDTH_INCHES * mu::engraving::DPI, PAGE_HEIGHT_INCHES * mu::engraving::DPI);

    auto viewState = std::make_shared<TestNotationViewState>();
    auto painting = std::make_shared<RecordingNotationPainting>();
    auto noteInput = std::make_shared<TestNotationNoteInput>();
    auto uiConfig = std::make_shared<NiceMock<muse::ui::UiConfigurationMock> >();
    auto uiCtxResolver = std::make_shared<TestUiContextResolver>();
    auto dispatcher = std::make_shared<TestActionsDispatcher>();

    const QPixmap emptyPixmap;
    const muse::ui::ThemeInfo emptyTheme;

    ON_CALL(*m_style, styleValue(mu::engraving::Sid::pageWidth))
    .WillByDefault(Return(mu::engraving::PropertyValue(PAGE_WIDTH_INCHES)));
    ON_CALL(*m_style, styleValue(mu::engraving::Sid::pageHeight))
    .WillByDefault(Return(mu::engraving::PropertyValue(PAGE_HEIGHT_INCHES)));

    ON_CALL(*m_notation, viewState()).WillByDefault(Return(viewState));
    ON_CALL(*m_notation, painting()).WillByDefault(Return(painting));
    ON_CALL(*m_notation, interaction()).WillByDefault(Return(m_interaction));
    ON_CALL(*m_notation, viewMode()).WillByDefault(Return(ViewMode::PAGE));
    ON_CALL(*m_interaction, noteInput()).WillByDefault(Return(noteInput));

    ON_CALL(*m_configuration, scalingFromZoomPercentage(_)).WillByDefault([](int pct) {
        return pct * 0.0015;
    });
    ON_CALL(*m_configuration, zoomPercentageFromScaling(_)).WillByDefault([](qreal scaling) {
        return static_cast<int>(std::round(scaling / 0.0015));
    });
    ON_CALL(*m_configuration, backgroundUseColor()).WillByDefault(Return(true));
    ON_CALL(*m_configuration, backgroundColor()).WillByDefault(Return(QColor(21, 22, 26)));
    ON_CALL(*m_configuration, backgroundWallpaper()).WillByDefault(ReturnRef(emptyPixmap));
    ON_CALL(*m_configuration, isLimitCanvasScrollArea()).WillByDefault(Return(false));
    ON_CALL(*uiConfig, currentTheme()).WillByDefault(ReturnRef(emptyTheme));

    // Simulate offscreen/multi-monitor DPR mismatch where QScreen DPR (4.0) != paint node scale (2.0)
    ON_CALL(*m_configuration, guiScaling()).WillByDefault(Return(4.0));

    ScopedPaintViewIoc iocGuard(m_configuration, uiConfig, uiCtxResolver, dispatcher, m_globalContext);

    TestNotationPaintView paintView;
    paintView.m_contentRect = pageRect;
    paintView.setWidth(1600.0);
    paintView.setHeight(1000.0);
    paintView.setReadonly(true);
    paintView.load();
    paintView.setNotation(m_notation);

    paintView.setLeftViewportInset(302.0);
    paintView.setRightViewportInset(302.0);
    paintView.setTopViewportInset(108.0);
    paintView.setBottomViewportInset(48.0);
    paintView.resetAndInit(ZoomType::WholePage);

    const RectF safe = paintView.safeViewRect();

    // 2x QQuickPaintedItem backing texture: Qt pre-scales QPainter by (2.0, 2.0)
    {
        QImage backing(3200, 2000, QImage::Format_ARGB32_Premultiplied);
        QPainter qp(&backing);
        qp.scale(2.0, 2.0);

        paintView.paint(&qp);
        ASSERT_EQ(painting->paintViewCount, 1);

        const RectF devicePage = painting->lastWorldTransform.map(pageRect);
        const RectF renderedLogicalPage(devicePage.x() / 2.0, devicePage.y() / 2.0,
                                        devicePage.width() / 2.0, devicePage.height() / 2.0);
        EXPECT_NEAR(renderedLogicalPage.center().x(), safe.center().x(), 1.0);
        EXPECT_NEAR(renderedLogicalPage.center().y(), safe.center().y(), 1.0);
        EXPECT_GE(renderedLogicalPage.left(), safe.left() - 1.0);
        EXPECT_LE(renderedLogicalPage.right(), safe.right() + 1.0);
        EXPECT_GE(renderedLogicalPage.top(), safe.top() - 1.0);
        EXPECT_LE(renderedLogicalPage.bottom(), safe.bottom() + 1.0);
    }

    // 1x secondary window backing texture when mainWindow screen DPR is 2.0
    ON_CALL(*m_configuration, guiScaling()).WillByDefault(Return(2.0));
    {
        QImage backing(1600, 1000, QImage::Format_ARGB32_Premultiplied);
        QPainter qp(&backing);

        paintView.paint(&qp);
        ASSERT_EQ(painting->paintViewCount, 2);

        const RectF renderedLogicalPage = painting->lastWorldTransform.map(pageRect);
        EXPECT_NEAR(renderedLogicalPage.center().x(), safe.center().x(), 1.0);
        EXPECT_NEAR(renderedLogicalPage.center().y(), safe.center().y(), 1.0);
    }
}

TEST_F(NotationViewViewportInsetsTests, MouseContextMenu_RequiresPrecedingPressOnView)
{
    auto viewState = std::make_shared<TestNotationViewState>();
    auto painting = std::make_shared<RecordingNotationPainting>();
    auto noteInput = std::make_shared<TestNotationNoteInput>();
    auto uiConfig = std::make_shared<NiceMock<muse::ui::UiConfigurationMock> >();
    auto uiCtxResolver = std::make_shared<TestUiContextResolver>();
    auto dispatcher = std::make_shared<TestActionsDispatcher>();
    auto playbackCtrl = std::make_shared<NiceMock<playback::PlaybackControllerMock> >();
    auto selectionRange = std::make_shared<NiceMock<NotationSelectionRangeMock> >();

    const QPixmap emptyPixmap;
    const muse::ui::ThemeInfo emptyTheme;
    const std::vector<EngravingItem*> emptyElements;
    const INotationInteraction::HitElementContext emptyHitContext;

    ON_CALL(*m_notation, viewState()).WillByDefault(Return(viewState));
    ON_CALL(*m_notation, painting()).WillByDefault(Return(painting));
    ON_CALL(*m_notation, interaction()).WillByDefault(Return(m_interaction));
    ON_CALL(*m_notation, viewMode()).WillByDefault(Return(ViewMode::PAGE));
    ON_CALL(*m_interaction, noteInput()).WillByDefault(Return(noteInput));
    ON_CALL(*m_interaction, hitElementContext()).WillByDefault(ReturnRef(emptyHitContext));
    ON_CALL(*m_selection, elements()).WillByDefault(ReturnRef(emptyElements));
    ON_CALL(*m_selection, range()).WillByDefault(Return(selectionRange));
    ON_CALL(*m_selection, isRange()).WillByDefault(Return(false));
    ON_CALL(*m_selection, element()).WillByDefault(Return(nullptr));
    ON_CALL(*playbackCtrl, isPlaying()).WillByDefault(Return(false));

    ON_CALL(*m_configuration, backgroundUseColor()).WillByDefault(Return(true));
    ON_CALL(*m_configuration, backgroundColor()).WillByDefault(Return(QColor(21, 22, 26)));
    ON_CALL(*m_configuration, backgroundWallpaper()).WillByDefault(ReturnRef(emptyPixmap));
    ON_CALL(*m_configuration, isLimitCanvasScrollArea()).WillByDefault(Return(false));
    ON_CALL(*uiConfig, currentTheme()).WillByDefault(ReturnRef(emptyTheme));

    ScopedPaintViewIoc iocGuard(m_configuration, uiConfig, uiCtxResolver, dispatcher, m_globalContext, playbackCtrl);

    TestNotationPaintView paintView;
    paintView.setWidth(1600.0);
    paintView.setHeight(1000.0);
    paintView.setReadonly(true);
    paintView.load();
    paintView.setNotation(m_notation);
    paintView.setFocus(true);

    int menuShownCount = 0;
    QPointF lastMenuPos;
    QObject::connect(&paintView, &AbstractNotationPaintView::showContextMenuRequested,
                     [&menuShownCount, &lastMenuPos](int, const QPointF& pos) {
        ++menuShownCount;
        lastMenuPos = pos;
    });

    // 1. Stray QContextMenuEvent(Mouse) without a preceding right-click press on the view
    // (simulates right-clicking a Z1 floating toolbar/strip above a full-bleed NotationView)
    {
        QContextMenuEvent strayMenu(QContextMenuEvent::Mouse, QPoint(400, 24), QPoint(400, 24));
        strayMenu.accept();
        EXPECT_FALSE(QCoreApplication::sendEvent(&paintView, &strayMenu));
        EXPECT_FALSE(strayMenu.isAccepted());
        EXPECT_EQ(menuShownCount, 0);
    }

    // 2. Real right-click press on the view followed by QContextMenuEvent(Mouse) nearby opens the menu once
    {
        QMouseEvent rightPress(QEvent::MouseButtonPress, QPointF(400.0, 300.0), QPointF(400.0, 300.0),
                               Qt::RightButton, Qt::RightButton, Qt::NoModifier);
        QCoreApplication::sendEvent(&paintView, &rightPress);
        menuShownCount = 0;

        QContextMenuEvent mouseMenu(QContextMenuEvent::Mouse, QPoint(402, 301), QPoint(402, 301));
        EXPECT_TRUE(QCoreApplication::sendEvent(&paintView, &mouseMenu));
        EXPECT_EQ(menuShownCount, 1);
        EXPECT_NEAR(lastMenuPos.x(), 402.0, 1e-6);
        EXPECT_NEAR(lastMenuPos.y(), 301.0, 1e-6);

        // Consumed once: a subsequent stray mouse context menu event at the same position must not re-open
        QContextMenuEvent duplicateMenu(QContextMenuEvent::Mouse, QPoint(402, 301), QPoint(402, 301));
        duplicateMenu.accept();
        EXPECT_FALSE(QCoreApplication::sendEvent(&paintView, &duplicateMenu));
        EXPECT_FALSE(duplicateMenu.isAccepted());
        EXPECT_EQ(menuShownCount, 1);
    }

    // 3. Right-click press far from the subsequent QContextMenuEvent(Mouse) position (> 12px drift) is ignored
    {
        QMouseEvent rightPress(QEvent::MouseButtonPress, QPointF(400.0, 300.0), QPointF(400.0, 300.0),
                               Qt::RightButton, Qt::RightButton, Qt::NoModifier);
        QCoreApplication::sendEvent(&paintView, &rightPress);
        menuShownCount = 0;

        QContextMenuEvent driftedMenu(QContextMenuEvent::Mouse, QPoint(400, 24), QPoint(400, 24));
        driftedMenu.accept();
        EXPECT_FALSE(QCoreApplication::sendEvent(&paintView, &driftedMenu));
        EXPECT_FALSE(driftedMenu.isAccepted());
        EXPECT_EQ(menuShownCount, 0);
    }

    // 4. Non-context left press clears any pending mouse context menu permission
    {
        QMouseEvent rightPress(QEvent::MouseButtonPress, QPointF(400.0, 300.0), QPointF(400.0, 300.0),
                               Qt::RightButton, Qt::RightButton, Qt::NoModifier);
        QCoreApplication::sendEvent(&paintView, &rightPress);

        QMouseEvent leftPress(QEvent::MouseButtonPress, QPointF(400.0, 300.0), QPointF(400.0, 300.0),
                              Qt::LeftButton, Qt::LeftButton, Qt::NoModifier);
        QCoreApplication::sendEvent(&paintView, &leftPress);
        menuShownCount = 0;

        QContextMenuEvent blockedMenu(QContextMenuEvent::Mouse, QPoint(400, 300), QPoint(400, 300));
        blockedMenu.accept();
        EXPECT_FALSE(QCoreApplication::sendEvent(&paintView, &blockedMenu));
        EXPECT_FALSE(blockedMenu.isAccepted());
        EXPECT_EQ(menuShownCount, 0);
    }

    // 5. Focus-out clears any pending mouse context menu permission
    {
        QMouseEvent rightPress(QEvent::MouseButtonPress, QPointF(400.0, 300.0), QPointF(400.0, 300.0),
                               Qt::RightButton, Qt::RightButton, Qt::NoModifier);
        QCoreApplication::sendEvent(&paintView, &rightPress);

        QFocusEvent focusOut(QEvent::FocusOut, Qt::OtherFocusReason);
        QCoreApplication::sendEvent(&paintView, &focusOut);
        paintView.setFocus(true);
        menuShownCount = 0;

        QContextMenuEvent blockedMenu(QContextMenuEvent::Mouse, QPoint(400, 300), QPoint(400, 300));
        blockedMenu.accept();
        EXPECT_FALSE(QCoreApplication::sendEvent(&paintView, &blockedMenu));
        EXPECT_FALSE(blockedMenu.isAccepted());
        EXPECT_EQ(menuShownCount, 0);
    }

#ifdef Q_OS_MACOS
    // 6. macOS Ctrl+LeftClick on the view permits QContextMenuEvent(Mouse)
    {
        const Qt::KeyboardModifier macCtrlModifier
            = QCoreApplication::testAttribute(Qt::AA_MacDontSwapCtrlAndMeta)
              ? Qt::ControlModifier
              : Qt::MetaModifier;
        QMouseEvent ctrlClick(QEvent::MouseButtonPress, QPointF(420.0, 320.0), QPointF(420.0, 320.0),
                              Qt::LeftButton, Qt::LeftButton, macCtrlModifier);
        QCoreApplication::sendEvent(&paintView, &ctrlClick);
        menuShownCount = 0;

        QContextMenuEvent macMenu(QContextMenuEvent::Mouse, QPoint(420, 320), QPoint(420, 320));
        EXPECT_TRUE(QCoreApplication::sendEvent(&paintView, &macMenu));
        EXPECT_EQ(menuShownCount, 1);
    }
#endif

    // 7. Keyboard QContextMenuEvent(Keyboard) remains unaffected (no mouse press required)
    {
        menuShownCount = 0;
        QContextMenuEvent kbMenu(QContextMenuEvent::Keyboard, QPoint(), QPoint());
        EXPECT_TRUE(QCoreApplication::sendEvent(&paintView, &kbMenu));
        EXPECT_EQ(menuShownCount, 1);
    }
}

TEST_F(NotationViewViewportInsetsTests, TileCache_SelectionClearInvalidatesTilesAfterRangeAndLargeSelection)
{
    auto viewState = std::make_shared<TestNotationViewState>();
    auto painting = std::make_shared<RecordingNotationPainting>();
    auto noteInput = std::make_shared<TestNotationNoteInput>();
    auto uiConfig = std::make_shared<NiceMock<muse::ui::UiConfigurationMock> >();
    auto uiCtxResolver = std::make_shared<TestUiContextResolver>();
    auto dispatcher = std::make_shared<TestActionsDispatcher>();
    auto playbackCtrl = std::make_shared<NiceMock<playback::PlaybackControllerMock> >();

    const QPixmap emptyPixmap;
    const muse::ui::ThemeInfo emptyTheme;

    bool isNone = true;
    bool isRange = false;
    std::vector<EngravingItem*> selectedElements;

    ON_CALL(*m_notation, viewState()).WillByDefault(Return(viewState));
    ON_CALL(*m_notation, painting()).WillByDefault(Return(painting));
    ON_CALL(*m_notation, interaction()).WillByDefault(Return(m_interaction));
    ON_CALL(*m_notation, viewMode()).WillByDefault(Return(ViewMode::PAGE));
    ON_CALL(*m_interaction, noteInput()).WillByDefault(Return(noteInput));
    ON_CALL(*m_selection, isNone()).WillByDefault([&]() { return isNone; });
    ON_CALL(*m_selection, isRange()).WillByDefault([&]() { return isRange; });
    ON_CALL(*m_selection, elements()).WillByDefault(ReturnRef(selectedElements));
    ON_CALL(*playbackCtrl, isPlaying()).WillByDefault(Return(false));
    ON_CALL(*m_configuration, backgroundUseColor()).WillByDefault(Return(true));
    ON_CALL(*m_configuration, backgroundColor()).WillByDefault(Return(QColor(21, 22, 26)));
    ON_CALL(*m_configuration, backgroundWallpaper()).WillByDefault(ReturnRef(emptyPixmap));
    ON_CALL(*m_configuration, isLimitCanvasScrollArea()).WillByDefault(Return(false));
    ON_CALL(*uiConfig, currentTheme()).WillByDefault(ReturnRef(emptyTheme));

    ScopedPaintViewIoc iocGuard(m_configuration, uiConfig, uiCtxResolver, dispatcher, m_globalContext, playbackCtrl);

    TestNotationPaintView paintView;
    paintView.setWidth(1440.0);
    paintView.setHeight(900.0);
    paintView.setTileCacheEnabled(true);
    paintView.load();
    paintView.setNotation(m_notation);

    // 1. Select All (range selection) invalidates all tiles
    paintView.tileCache().resetPendingInvalidations();
    isNone = false;
    isRange = true;
    paintView.invalidateSelectionTiles();
    EXPECT_TRUE(paintView.tileCache().isFullInvalidationPending());

    // Simulate SceneGraph sync consuming the invalidation after painting selected blue/green highlights
    paintView.tileCache().resetPendingInvalidations();
    EXPECT_FALSE(paintView.tileCache().isFullInvalidationPending());

    // 2. Click empty space to clear selection: MUST invalidate all cached tiles so stale highlights vanish
    isNone = true;
    isRange = false;
    paintView.invalidateSelectionTiles();
    EXPECT_TRUE(paintView.tileCache().isFullInvalidationPending());

    // 3. Large element-list selection (>16 elements) -> clear selection must also invalidate all tiles
    paintView.tileCache().resetPendingInvalidations();
    selectedElements.assign(20, nullptr);
    isNone = false;
    isRange = false;
    paintView.invalidateSelectionTiles();
    EXPECT_TRUE(paintView.tileCache().isFullInvalidationPending());

    paintView.tileCache().resetPendingInvalidations();
    selectedElements.clear();
    isNone = true;
    paintView.invalidateSelectionTiles();
    EXPECT_TRUE(paintView.tileCache().isFullInvalidationPending());

    // 4. Subsequent clear when already empty should NOT trigger redundant full invalidations
    paintView.tileCache().resetPendingInvalidations();
    paintView.invalidateSelectionTiles();
    EXPECT_FALSE(paintView.tileCache().isFullInvalidationPending());
    EXPECT_EQ(paintView.tileCache().pendingDirtyRectCount(), 0u);
}

TEST_F(NotationViewViewportInsetsTests, TileCache_InteractiveZoomActivatesOnScaleChangeAndSettles)
{
    auto viewState = std::make_shared<TestNotationViewState>();
    auto painting = std::make_shared<RecordingNotationPainting>();
    auto noteInput = std::make_shared<TestNotationNoteInput>();
    auto uiConfig = std::make_shared<NiceMock<muse::ui::UiConfigurationMock> >();
    auto uiCtxResolver = std::make_shared<TestUiContextResolver>();
    auto dispatcher = std::make_shared<TestActionsDispatcher>();
    auto playbackCtrl = std::make_shared<NiceMock<playback::PlaybackControllerMock> >();

    const QPixmap emptyPixmap;
    const muse::ui::ThemeInfo emptyTheme;

    ON_CALL(*m_notation, viewState()).WillByDefault(Return(viewState));
    ON_CALL(*m_notation, painting()).WillByDefault(Return(painting));
    ON_CALL(*m_notation, interaction()).WillByDefault(Return(m_interaction));
    ON_CALL(*m_notation, viewMode()).WillByDefault(Return(ViewMode::PAGE));
    ON_CALL(*m_interaction, noteInput()).WillByDefault(Return(noteInput));
    ON_CALL(*playbackCtrl, isPlaying()).WillByDefault(Return(false));
    ON_CALL(*m_configuration, backgroundUseColor()).WillByDefault(Return(true));
    ON_CALL(*m_configuration, backgroundColor()).WillByDefault(Return(QColor(21, 22, 26)));
    ON_CALL(*m_configuration, backgroundWallpaper()).WillByDefault(ReturnRef(emptyPixmap));
    ON_CALL(*m_configuration, isLimitCanvasScrollArea()).WillByDefault(Return(false));
    ON_CALL(*uiConfig, currentTheme()).WillByDefault(ReturnRef(emptyTheme));

    ScopedPaintViewIoc iocGuard(m_configuration, uiConfig, uiCtxResolver, dispatcher, m_globalContext, playbackCtrl);

    TestNotationPaintView paintView;
    paintView.setWidth(1440.0);
    paintView.setHeight(900.0);
    paintView.setTileCacheEnabled(true);
    paintView.load();
    paintView.setNotation(m_notation);

    // Pure pan does not trigger interactive zoom
    muse::draw::Transform panMat;
    panMat.translate(-120.0, 0.0);
    paintView.setMatrix(panMat);
    EXPECT_FALSE(paintView.isInteractiveZoomActive());

    // Scale change activates interactive GPU-zoom mode
    muse::draw::Transform zoomMat = panMat;
    zoomMat.scale(1.25, 1.25);
    paintView.setMatrix(zoomMat);
    EXPECT_TRUE(paintView.isInteractiveZoomActive());

    // After settle interval (~90 ms), interactive zoom clears for crisp 1:1 re-rasterization
    QElapsedTimer waitTimer;
    waitTimer.start();
    while (paintView.isInteractiveZoomActive() && waitTimer.elapsed() < 500) {
        QCoreApplication::processEvents(QEventLoop::AllEvents, 20);
    }
    EXPECT_FALSE(paintView.isInteractiveZoomActive());
}

TEST_F(NotationViewViewportInsetsTests, TileCache_SyncScoreVisualRevisionInvalidatesOnEngineChange)
{
    EngravingPreviewRenderer renderer(nullptr);
    ASSERT_TRUE(renderer.setMusic(QStringLiteral("c''4 r4 r2")));

    mu::engraving::MasterScore* score = const_cast<mu::engraving::MasterScore*>(renderer.score());
    ASSERT_TRUE(score);
    score->doLayout();

    auto viewState = std::make_shared<TestNotationViewState>();
    auto painting = std::make_shared<RecordingNotationPainting>();
    auto noteInput = std::make_shared<TestNotationNoteInput>();
    auto elements = std::make_shared<NiceMock<NotationElementsMock> >();
    auto uiConfig = std::make_shared<NiceMock<muse::ui::UiConfigurationMock> >();
    auto uiCtxResolver = std::make_shared<TestUiContextResolver>();
    auto dispatcher = std::make_shared<TestActionsDispatcher>();
    auto playbackCtrl = std::make_shared<NiceMock<playback::PlaybackControllerMock> >();

    const QPixmap emptyPixmap;
    const muse::ui::ThemeInfo emptyTheme;

    ON_CALL(*m_notation, viewState()).WillByDefault(Return(viewState));
    ON_CALL(*m_notation, painting()).WillByDefault(Return(painting));
    ON_CALL(*m_notation, interaction()).WillByDefault(Return(m_interaction));
    ON_CALL(*m_notation, elements()).WillByDefault(Return(elements));
    ON_CALL(*m_notation, viewMode()).WillByDefault(Return(ViewMode::PAGE));
    ON_CALL(*m_interaction, noteInput()).WillByDefault(Return(noteInput));
    ON_CALL(*elements, msScore()).WillByDefault(Return(score));
    ON_CALL(*playbackCtrl, isPlaying()).WillByDefault(Return(false));
    ON_CALL(*m_configuration, backgroundUseColor()).WillByDefault(Return(true));
    ON_CALL(*m_configuration, backgroundColor()).WillByDefault(Return(QColor(21, 22, 26)));
    ON_CALL(*m_configuration, backgroundWallpaper()).WillByDefault(ReturnRef(emptyPixmap));
    ON_CALL(*m_configuration, isLimitCanvasScrollArea()).WillByDefault(Return(false));
    ON_CALL(*uiConfig, currentTheme()).WillByDefault(ReturnRef(emptyTheme));

    ScopedPaintViewIoc iocGuard(m_configuration, uiConfig, uiCtxResolver, dispatcher, m_globalContext, playbackCtrl);

    TestNotationPaintView paintView;
    paintView.setWidth(1440.0);
    paintView.setHeight(900.0);
    paintView.setTileCacheEnabled(true);
    paintView.load();
    paintView.setNotation(m_notation);

    // Baseline sync latches initial score revision without redundant invalidation
    paintView.tileCache().resetPendingInvalidations();
    EXPECT_FALSE(paintView.syncScoreVisualRevision());
    EXPECT_FALSE(paintView.tileCache().isFullInvalidationPending());

    // Any engine-level layout/mutation bumps visualRevision -> next sync invalidates tile cache
    score->doLayout();
    EXPECT_TRUE(paintView.syncScoreVisualRevision());
    EXPECT_TRUE(paintView.tileCache().isFullInvalidationPending());

    // Subsequent sync with unchanged revision does not re-invalidate
    paintView.tileCache().resetPendingInvalidations();
    EXPECT_FALSE(paintView.syncScoreVisualRevision());
    EXPECT_FALSE(paintView.tileCache().isFullInvalidationPending());
}

TEST_F(NotationViewViewportInsetsTests, TileCache_MultiSegmentSpannerSelectionInvalidatesAllSegments)
{
    EngravingPreviewRenderer renderer(nullptr);
    ASSERT_TRUE(renderer.setMusic(QStringLiteral("c''4 r4 r2 | d''4 r4 r2")));

    mu::engraving::MasterScore* score = const_cast<mu::engraving::MasterScore*>(renderer.score());
    ASSERT_TRUE(score);

    mu::engraving::Measure* m1 = score->firstMeasure();
    ASSERT_TRUE(m1);
    mu::engraving::Measure* m2 = m1->nextMeasure();
    ASSERT_TRUE(m2);

    mu::engraving::LayoutBreak* lb = mu::engraving::Factory::createLayoutBreak(m1);
    lb->setLayoutBreakType(mu::engraving::LayoutBreakType::LINE);
    m1->add(lb);

    mu::engraving::Chord* c1 = mu::engraving::toChord(m1->first(mu::engraving::SegmentType::ChordRest)->element(0));
    mu::engraving::Chord* c2 = mu::engraving::toChord(m2->first(mu::engraving::SegmentType::ChordRest)->element(0));
    ASSERT_TRUE(c1 && c2);

    mu::engraving::Slur* slur = score->addSlur(c1, c2, nullptr);
    score->doLayout();
    ASSERT_TRUE(slur);
    ASSERT_GE(slur->spannerSegments().size(), 2u);

    auto viewState = std::make_shared<TestNotationViewState>();
    auto painting = std::make_shared<RecordingNotationPainting>();
    auto noteInput = std::make_shared<TestNotationNoteInput>();
    auto elements = std::make_shared<NiceMock<NotationElementsMock> >();
    auto uiConfig = std::make_shared<NiceMock<muse::ui::UiConfigurationMock> >();
    auto uiCtxResolver = std::make_shared<TestUiContextResolver>();
    auto dispatcher = std::make_shared<TestActionsDispatcher>();
    auto playbackCtrl = std::make_shared<NiceMock<playback::PlaybackControllerMock> >();

    const QPixmap emptyPixmap;
    const muse::ui::ThemeInfo emptyTheme;

    bool isNone = true;
    std::vector<EngravingItem*> selectedElements;

    ON_CALL(*m_notation, viewState()).WillByDefault(Return(viewState));
    ON_CALL(*m_notation, painting()).WillByDefault(Return(painting));
    ON_CALL(*m_notation, interaction()).WillByDefault(Return(m_interaction));
    ON_CALL(*m_notation, elements()).WillByDefault(Return(elements));
    ON_CALL(*m_notation, viewMode()).WillByDefault(Return(ViewMode::PAGE));
    ON_CALL(*m_interaction, noteInput()).WillByDefault(Return(noteInput));
    ON_CALL(*elements, msScore()).WillByDefault(Return(score));
    ON_CALL(*m_selection, isNone()).WillByDefault([&]() { return isNone; });
    ON_CALL(*m_selection, isRange()).WillByDefault(Return(false));
    ON_CALL(*m_selection, elements()).WillByDefault(ReturnRef(selectedElements));
    ON_CALL(*playbackCtrl, isPlaying()).WillByDefault(Return(false));
    ON_CALL(*m_configuration, backgroundUseColor()).WillByDefault(Return(true));
    ON_CALL(*m_configuration, backgroundColor()).WillByDefault(Return(QColor(21, 22, 26)));
    ON_CALL(*m_configuration, backgroundWallpaper()).WillByDefault(ReturnRef(emptyPixmap));
    ON_CALL(*m_configuration, isLimitCanvasScrollArea()).WillByDefault(Return(false));
    ON_CALL(*uiConfig, currentTheme()).WillByDefault(ReturnRef(emptyTheme));

    ScopedPaintViewIoc iocGuard(m_configuration, uiConfig, uiCtxResolver, dispatcher, m_globalContext, playbackCtrl);

    TestNotationPaintView paintView;
    paintView.setWidth(1440.0);
    paintView.setHeight(900.0);
    paintView.setTileCacheEnabled(true);
    paintView.load();
    paintView.setNotation(m_notation);

    // Selecting ONLY the first SpannerSegment must invalidate ALL sibling segments across systems
    paintView.tileCache().resetPendingInvalidations();
    selectedElements = { slur->spannerSegments().front() };
    isNone = false;
    paintView.invalidateSelectionTiles();
    EXPECT_FALSE(paintView.tileCache().isFullInvalidationPending());
    EXPECT_EQ(paintView.tileCache().pendingDirtyRectCount(), slur->spannerSegments().size());

    // Deselecting must invalidate ALL previously recorded segment rects so no stale highlight remains
    paintView.tileCache().resetPendingInvalidations();
    selectedElements.clear();
    isNone = true;
    paintView.invalidateSelectionTiles();
    EXPECT_FALSE(paintView.tileCache().isFullInvalidationPending());
    EXPECT_EQ(paintView.tileCache().pendingDirtyRectCount(), slur->spannerSegments().size());
}

//! NOTE Everything that a view needs to be zoomed
class NotationViewZoomGlideTests : public NotationViewViewportInsetsTests
{
public:
    void SetUp() override
    {
        NotationViewViewportInsetsTests::SetUp();

        ON_CALL(*m_notation, viewState()).WillByDefault(Return(m_viewState));
        ON_CALL(*m_notation, painting()).WillByDefault(Return(m_painting));
        ON_CALL(*m_notation, interaction()).WillByDefault(Return(m_interaction));
        ON_CALL(*m_notation, viewMode()).WillByDefault(Return(ViewMode::PAGE));
        ON_CALL(*m_interaction, noteInput()).WillByDefault(Return(m_noteInput));
        ON_CALL(*m_selection, isNone()).WillByDefault(Return(true));
        ON_CALL(*m_playbackCtrl, isPlaying()).WillByDefault(Return(false));
        ON_CALL(*m_configuration, backgroundUseColor()).WillByDefault(Return(true));
        ON_CALL(*m_configuration, backgroundColor()).WillByDefault(Return(QColor(21, 22, 26)));
        ON_CALL(*m_configuration, backgroundWallpaper()).WillByDefault(ReturnRef(m_emptyPixmap));
        ON_CALL(*m_configuration, isLimitCanvasScrollArea()).WillByDefault(Return(false));
        ON_CALL(*m_uiConfig, currentTheme()).WillByDefault(ReturnRef(m_emptyTheme));

        m_ioc = std::make_unique<ScopedPaintViewIoc>(m_configuration, m_uiConfig, m_uiCtxResolver, m_dispatcher,
                                                     m_globalContext, m_playbackCtrl);
    }

    std::unique_ptr<TestNotationPaintView> makeView(bool glide,
                                                    const RectF& contentRect = RectF(0.0, 0.0, 20000.0, 20000.0))
    {
        auto view = std::make_unique<TestNotationPaintView>();
        view->setWidth(1440.0);
        view->setHeight(900.0);
        view->setTileCacheEnabled(true);
        view->load();
        view->setNotation(m_notation);
        view->m_canGlide = glide;
        view->m_contentRect = contentRect;

        muse::draw::Transform matrix;
        matrix.translate(-137.0, 59.0);
        matrix.scale(0.5, 0.5);
        view->setMatrix(matrix);
        return view;
    }

    static int runGlide(TestNotationPaintView& view)
    {
        int frames = 0;
        while (view.isZoomGliding() && frames < 1000) {
            view.advanceZoomGlide(1.0 / 120.0);
            ++frames;
        }
        return frames;
    }

    static void expectSameMatrix(const muse::draw::Transform& actual, const muse::draw::Transform& expected)
    {
        EXPECT_NEAR(actual.m11(), expected.m11(), 1e-9);
        EXPECT_NEAR(actual.m22(), expected.m22(), 1e-9);
        EXPECT_NEAR(actual.dx(), expected.dx(), 1e-6);
        EXPECT_NEAR(actual.dy(), expected.dy(), 1e-6);
    }

    std::shared_ptr<TestNotationViewState> m_viewState = std::make_shared<TestNotationViewState>();
    std::shared_ptr<RecordingNotationPainting> m_painting = std::make_shared<RecordingNotationPainting>();
    std::shared_ptr<TestNotationNoteInput> m_noteInput = std::make_shared<TestNotationNoteInput>();
    std::shared_ptr<NiceMock<muse::ui::UiConfigurationMock> > m_uiConfig
        = std::make_shared<NiceMock<muse::ui::UiConfigurationMock> >();
    std::shared_ptr<TestUiContextResolver> m_uiCtxResolver = std::make_shared<TestUiContextResolver>();
    std::shared_ptr<TestActionsDispatcher> m_dispatcher = std::make_shared<TestActionsDispatcher>();
    std::shared_ptr<NiceMock<playback::PlaybackControllerMock> > m_playbackCtrl
        = std::make_shared<NiceMock<playback::PlaybackControllerMock> >();
    const QPixmap m_emptyPixmap;
    const muse::ui::ThemeInfo m_emptyTheme;
    std::unique_ptr<ScopedPaintViewIoc> m_ioc;
};

TEST_F(NotationViewZoomGlideTests, EndsWhereTheSameStepWithoutMotionDoes)
{
    //! [GIVEN] A long score, and one which is smaller than the view, so that it is kept in the middle
    for (const RectF& contentRect : { RectF(0.0, 0.0, 20000.0, 20000.0), RectF(0.0, 0.0, 300.0, 400.0) }) {
        //! [GIVEN] Two views of the same place, one of which shows a step of the zoom as a motion
        auto direct = makeView(false, contentRect);
        auto gliding = makeView(true, contentRect);

        //! [WHEN] Both are zoomed in
        direct->zoomIn();
        gliding->zoomIn();

        //! [THEN] One is there at once, and the other is on its way
        EXPECT_FALSE(direct->isZoomGliding());
        ASSERT_TRUE(gliding->isZoomGliding());
        gliding->advanceZoomGlide(1.0 / 120.0);
        EXPECT_GT(gliding->currentScaling(), 0.5);
        EXPECT_LT(gliding->currentScaling(), direct->currentScaling());
        EXPECT_TRUE(gliding->isInteractiveZoomActive());

        //! [THEN] At the end they are at the same place, and the sharp tiles do not have to wait
        EXPECT_LT(runGlide(*gliding), 120);
        expectSameMatrix(gliding->currentMatrix(), direct->currentMatrix());
        EXPECT_FALSE(gliding->isInteractiveZoomActive());
    }
}

TEST_F(NotationViewZoomGlideTests, StepsAddUp)
{
    //! [GIVEN] The steps of the zoom are 5, 50, 100, 150 and 1600 percent
    auto view = makeView(true);

    //! [WHEN] The button is pressed again before the first step has ended
    view->zoomIn();
    view->advanceZoomGlide(1.0 / 120.0);
    view->zoomIn();

    //! [THEN] The second step goes on from the end of the first
    runGlide(*view);
    EXPECT_NEAR(view->currentScaling(), m_configuration->scalingFromZoomPercentage(150), 1e-9);

    //! [WHEN] The other button is pressed on the way
    view->zoomIn();
    view->advanceZoomGlide(1.0 / 120.0);
    view->zoomOut();
    runGlide(*view);
    EXPECT_NEAR(view->currentScaling(), m_configuration->scalingFromZoomPercentage(150), 1e-9);
}

TEST_F(NotationViewZoomGlideTests, ScrollOnTheWayIsKept)
{
    auto still = makeView(true);
    auto scrolled = makeView(true);

    for (TestNotationPaintView* view : { still.get(), scrolled.get() }) {
        view->zoomIn();
        view->advanceZoomGlide(1.0 / 120.0);
    }

    scrolled->moveCanvas(0.0, 200.0);
    runGlide(*still);
    runGlide(*scrolled);

    EXPECT_NEAR(scrolled->currentScaling(), still->currentScaling(), 1e-9);
    EXPECT_GT(scrolled->currentMatrix().dy(), still->currentMatrix().dy() + 90.0);
}

TEST_F(NotationViewZoomGlideTests, PinchOnTheWayHasTheLastWord)
{
    auto view = makeView(true);
    view->zoomIn();
    view->advanceZoomGlide(1.0 / 120.0);

    view->setScaling(0.7, PointF(300.0, 300.0));
    view->advanceZoomGlide(1.0 / 120.0);

    EXPECT_FALSE(view->isZoomGliding());
    EXPECT_NEAR(view->currentScaling(), 0.7, 1e-9);
}

class NotationViewInsetGlideTests : public NotationViewZoomGlideTests
{
public:
    void SetUp() override
    {
        NotationViewZoomGlideTests::SetUp();

        ON_CALL(*m_style, styleValue(mu::engraving::Sid::pageWidth)).WillByDefault(Return(mu::engraving::PropertyValue(8.27)));
        ON_CALL(*m_style, styleValue(mu::engraving::Sid::pageHeight)).WillByDefault(Return(mu::engraving::PropertyValue(11.69)));
    }

    //! NOTE A pane on the left opens, while the one on the right stays open
    static void openPane(TestNotationPaintView& view, double progress)
    {
        view.setRightViewportInset(296.0);
        view.setLeftViewportInset(308.0 * progress);
    }
};

TEST_F(NotationViewInsetGlideTests, EndsWhereOneChangeOfTheInsetsDoes)
{
    for (ZoomType zoomType : { ZoomType::Percentage, ZoomType::PageWidth, ZoomType::WholePage, ZoomType::TwoPages }) {
        for (const RectF& contentRect : { RectF(0.0, 0.0, 20000.0, 20000.0), RectF(0.0, 0.0, 600.0, 800.0) }) {
            SCOPED_TRACE(::testing::Message() << "zoom type " << static_cast<int>(zoomType)
                                              << ", content width " << contentRect.width());

            //! [GIVEN] Two views of the same place
            auto direct = makeView(false, contentRect);
            auto gliding = makeView(false, contentRect);
            for (TestNotationPaintView* view : { direct.get(), gliding.get() }) {
                view->setMatrixInited(true);
                openPane(*view, 0.0);
            }
            m_viewState->setZoomType(zoomType);

            //! [WHEN] The pane is open at once in one view, and moves in the other
            openPane(*direct, 1.0);

            gliding->setInsetsGliding(true);
            for (int step = 1; step <= 24; ++step) {
                openPane(*gliding, step / 24.0);
            }
            gliding->setInsetsGliding(false);

            //! [THEN] They end at the same place
            expectSameMatrix(gliding->currentMatrix(), direct->currentMatrix());
            EXPECT_FALSE(gliding->isInteractiveZoomActive());

            m_viewState->setZoomType(ZoomType::Percentage);
        }
    }
}

TEST_F(NotationViewInsetGlideTests, ScoreMovesALittleInEachFrame)
{
    auto view = makeView(false);
    view->setMatrixInited(true);
    openPane(*view, 0.0);

    view->setInsetsGliding(true);
    double previous = view->currentMatrix().dx();
    for (int step = 1; step <= 24; ++step) {
        openPane(*view, step / 24.0);
        const double current = view->currentMatrix().dx();
        EXPECT_GT(current, previous);
        EXPECT_LT(current - previous, 20.0);
        previous = current;
    }
    view->setInsetsGliding(false);
}

TEST_F(NotationViewInsetGlideTests, ScrollOnTheWayIsKept)
{
    auto still = makeView(false);
    auto scrolled = makeView(false);

    for (TestNotationPaintView* view : { still.get(), scrolled.get() }) {
        view->setMatrixInited(true);
        openPane(*view, 0.0);
        view->setInsetsGliding(true);
        openPane(*view, 0.5);
    }

    //! [WHEN] The user scrolls while the pane opens
    scrolled->moveCanvas(0.0, -150.0);

    for (TestNotationPaintView* view : { still.get(), scrolled.get() }) {
        openPane(*view, 1.0);
        view->setInsetsGliding(false);
    }

    EXPECT_NEAR(scrolled->currentMatrix().dx(), still->currentMatrix().dx(), 1e-6);
    EXPECT_NEAR(scrolled->currentMatrix().dy(), still->currentMatrix().dy() - 75.0, 1e-6);
}
