/*
 * SPDX-License-Identifier: GPL-3.0-only
 * MuseScore-Studio-CLA-applies
 *
 * MuseScore Studio
 * Music Composition & Notation
 *
 * Copyright (C) 2026 MuseScore Limited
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

#include <memory>
#include <string>
#include <vector>

#include "io/path.h"

namespace mu::fontdesign {
class FontDesignProject;
using FontDesignProjectPtr = std::shared_ptr<FontDesignProject>;

//! 从零新建字体的基本信息（新建对话框收集）
struct NewFontParams {
    std::string fontName;
    double fontVersion = 1.0;
    double upem = 1000.0;
    std::string copyright;
    muse::io::path_t folder;    //! 保存位置：<folder>/<fontName>.otf + <fontName>.json
};

//! 保存会写到哪里，以及会不会盖掉别人的文件
struct SaveTargets {
    muse::io::path_t fontPath;
    muse::io::path_t metadataPath;
    //! 目标位置上已存在、但不是本项目自己的文件（另一个字体 / 另一份元数据）
    std::vector<muse::io::path_t> foreignFiles;
};

//! saveProject 的结果说明（不含成败，成败看 Ret）
struct SaveReport {
    std::vector<std::string> warnings;          // 导出回读校验的告警
    std::vector<muse::io::path_t> backups;      // 本次保存新建的原件备份（*.bak）
};
}
