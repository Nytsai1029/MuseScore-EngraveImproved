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

set(MODULE_TEST symbols_tests)

set(MODULE_TEST_SRC
    ${PROJECT_SOURCE_DIR}/src/engraving/tests/utils/scorerw.cpp
    ${PROJECT_SOURCE_DIR}/src/engraving/tests/utils/scorerw.h

    ${CMAKE_CURRENT_LIST_DIR}/environment.cpp
    ${CMAKE_CURRENT_LIST_DIR}/starterset_tests.cpp
    ${CMAKE_CURRENT_LIST_DIR}/symboleditor_tests.cpp
    ${CMAKE_CURRENT_LIST_DIR}/symboleditormodel_tests.cpp
    ${CMAKE_CURRENT_LIST_DIR}/symbolentryparser_tests.cpp
    ${CMAKE_CURRENT_LIST_DIR}/symbolfinder_tests.cpp
    ${CMAKE_CURRENT_LIST_DIR}/symbolinserter_tests.cpp
    ${CMAKE_CURRENT_LIST_DIR}/symbollibrarymodel_tests.cpp
    ${CMAKE_CURRENT_LIST_DIR}/symbollibraryservice_tests.cpp
    ${CMAKE_CURRENT_LIST_DIR}/symbolproperties_tests.cpp
    ${CMAKE_CURRENT_LIST_DIR}/symbolsearch_tests.cpp
    )

set(MODULE_TEST_LINK
    engraving
    symbols
    )

set(MODULE_TEST_DATA_ROOT ${CMAKE_CURRENT_LIST_DIR})

set(MODULE_TEST_DEF
    SYMBOLS_TRANSLATIONS_FILE="${PROJECT_SOURCE_DIR}/share/locale/musescore_zh_CN.ts"
    )

include(SetupGTest)
