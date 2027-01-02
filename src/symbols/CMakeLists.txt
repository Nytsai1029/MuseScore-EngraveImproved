# SPDX-License-Identifier: GPL-3.0-only
# MuseScore-Studio-CLA-applies
#
# MuseScore Studio
# Music Composition & Notation
#
# Copyright (C) 2026 MuseScore Limited
#
# This program is free software: you can redistribute it and/or modify
# it under the terms of the GNU General Public License version 3 as
# published by the Free Software Foundation.
#
# This program is distributed in the hope that it will be useful,
# but WITHOUT ANY WARRANTY; without even the implied warranty of
# MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
# GNU General Public License for more details.
#
# You should have received a copy of the GNU General Public License
# along with this program.  If not, see <https://www.gnu.org/licenses/>.

declare_module(symbols)

set(MODULE_QRC
    ${CMAKE_CURRENT_LIST_DIR}/symbols.qrc
    )

set(MODULE_QML_IMPORT ${CMAKE_CURRENT_LIST_DIR}/qml)

set(MODULE_SRC
    ${CMAKE_CURRENT_LIST_DIR}/isymbolinserter.h
    ${CMAKE_CURRENT_LIST_DIR}/isymbollibraryservice.h
    ${CMAKE_CURRENT_LIST_DIR}/symbolsmodule.cpp
    ${CMAKE_CURRENT_LIST_DIR}/symbolsmodule.h
    ${CMAKE_CURRENT_LIST_DIR}/symbolstypes.h
    ${CMAKE_CURRENT_LIST_DIR}/internal/glyphsymbols.cpp
    ${CMAKE_CURRENT_LIST_DIR}/internal/glyphsymbols.h
    ${CMAKE_CURRENT_LIST_DIR}/internal/symbolentryparser.cpp
    ${CMAKE_CURRENT_LIST_DIR}/internal/symbolentryparser.h
    ${CMAKE_CURRENT_LIST_DIR}/internal/symbolfinder.cpp
    ${CMAKE_CURRENT_LIST_DIR}/internal/symbolfinder.h
    ${CMAKE_CURRENT_LIST_DIR}/internal/symbolinserter.cpp
    ${CMAKE_CURRENT_LIST_DIR}/internal/symbolinserter.h
    ${CMAKE_CURRENT_LIST_DIR}/internal/symbollibraryservice.cpp
    ${CMAKE_CURRENT_LIST_DIR}/internal/symbollibraryservice.h
    ${CMAKE_CURRENT_LIST_DIR}/internal/symbolnames.cpp
    ${CMAKE_CURRENT_LIST_DIR}/internal/symbolnames.h
    ${CMAKE_CURRENT_LIST_DIR}/internal/symbolpainter.cpp
    ${CMAKE_CURRENT_LIST_DIR}/internal/symbolpainter.h
    ${CMAKE_CURRENT_LIST_DIR}/internal/symbolpreviewscore.cpp
    ${CMAKE_CURRENT_LIST_DIR}/internal/symbolpreviewscore.h
    ${CMAKE_CURRENT_LIST_DIR}/internal/symbolsearch.cpp
    ${CMAKE_CURRENT_LIST_DIR}/internal/symbolsearch.h
    ${CMAKE_CURRENT_LIST_DIR}/internal/symbolsactioncontroller.cpp
    ${CMAKE_CURRENT_LIST_DIR}/internal/symbolsactioncontroller.h
    ${CMAKE_CURRENT_LIST_DIR}/internal/symbolsuiactions.cpp
    ${CMAKE_CURRENT_LIST_DIR}/internal/symbolsuiactions.h
    ${CMAKE_CURRENT_LIST_DIR}/view/glyphpickermodel.cpp
    ${CMAKE_CURRENT_LIST_DIR}/view/glyphpickermodel.h
    ${CMAKE_CURRENT_LIST_DIR}/view/scorestyle.h
    ${CMAKE_CURRENT_LIST_DIR}/view/symbolcanvas.cpp
    ${CMAKE_CURRENT_LIST_DIR}/view/symbolcanvas.h
    ${CMAKE_CURRENT_LIST_DIR}/view/symboleditormodel.cpp
    ${CMAKE_CURRENT_LIST_DIR}/view/symboleditormodel.h
    ${CMAKE_CURRENT_LIST_DIR}/view/symbolentrymodel.cpp
    ${CMAKE_CURRENT_LIST_DIR}/view/symbolentrymodel.h
    ${CMAKE_CURRENT_LIST_DIR}/view/symbolgroups.cpp
    ${CMAKE_CURRENT_LIST_DIR}/view/symbolgroups.h
    ${CMAKE_CURRENT_LIST_DIR}/view/symbollibrarymodel.cpp
    ${CMAKE_CURRENT_LIST_DIR}/view/symbollibrarymodel.h
    ${CMAKE_CURRENT_LIST_DIR}/view/symbolpreview.cpp
    ${CMAKE_CURRENT_LIST_DIR}/view/symbolpreview.h
    ${CMAKE_CURRENT_LIST_DIR}/view/symbolview.cpp
    ${CMAKE_CURRENT_LIST_DIR}/view/symbolview.h
    ${CMAKE_CURRENT_LIST_DIR}/internal/editor/layergeometry.cpp
    ${CMAKE_CURRENT_LIST_DIR}/internal/editor/layergeometry.h
    ${CMAKE_CURRENT_LIST_DIR}/internal/editor/lineendhandles.cpp
    ${CMAKE_CURRENT_LIST_DIR}/internal/editor/lineendhandles.h
    ${CMAKE_CURRENT_LIST_DIR}/internal/editor/pathnodes.cpp
    ${CMAKE_CURRENT_LIST_DIR}/internal/editor/pathnodes.h
    ${CMAKE_CURRENT_LIST_DIR}/internal/editor/svgimport.cpp
    ${CMAKE_CURRENT_LIST_DIR}/internal/editor/svgimport.h
    ${CMAKE_CURRENT_LIST_DIR}/internal/editor/symbolcanvascontroller.cpp
    ${CMAKE_CURRENT_LIST_DIR}/internal/editor/symbolcanvascontroller.h
    ${CMAKE_CURRENT_LIST_DIR}/internal/editor/symboleditordocument.cpp
    ${CMAKE_CURRENT_LIST_DIR}/internal/editor/symboleditordocument.h
    ${CMAKE_CURRENT_LIST_DIR}/internal/editor/symbollooks.cpp
    ${CMAKE_CURRENT_LIST_DIR}/internal/editor/symbollooks.h
    ${CMAKE_CURRENT_LIST_DIR}/internal/editor/symbolproperties.cpp
    ${CMAKE_CURRENT_LIST_DIR}/internal/editor/symbolproperties.h
    )

set(MODULE_LINK
    engraving
    notation
    muse_draw
    muse_ui
    muse_uicomponents
    muse_actions
    Qt::Quick
    )

setup_module()

if (MUE_BUILD_SYMBOLS_TESTS)
    add_subdirectory(tests)
endif()
