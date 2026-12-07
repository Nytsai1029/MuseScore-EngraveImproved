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
.pragma library

//! NOTE: Single source of truth for Atelier Preferences sidebar semantic groups,
//! Apple System Settings squircle badge palette, and full bilingual setting search index.

function cleanLabel(text) {
    return String(text || "").replace(/[:：]\s*$/, "")
}

function sidebarGroups() {
    return [
        {
            id: "general-appearance",
            title: qsTrc("appshell/preferences", "General & Appearance"),
            pageIds: ["general", "appearance", "canvas", "save"]
        },
        {
            id: "score-input",
            title: qsTrc("appshell/preferences", "Score & Input"),
            pageIds: ["note-input", "score", "percussion"]
        },
        {
            id: "audio-hardware",
            title: qsTrc("appshell/preferences", "Audio & Hardware"),
            pageIds: ["audio-midi", "midi-device-mapping"]
        },
        {
            id: "workflow-advanced",
            title: qsTrc("appshell/preferences", "Workflow & Advanced"),
            pageIds: ["shortcuts", "import", "general-folders", "braille", "advanced"]
        }
    ]
}

function badgeColorForPage(pageId, isDark) {
    var lightPalette = {
        "general": "#636872",
        "appearance": "#5856D6",
        "canvas": "#0A78E6",
        "save": "#249A48",
        "note-input": "#D97706",
        "score": "#8B3FD9",
        "percussion": "#D9383A",
        "audio-midi": "#D6336C",
        "midi-device-mapping": "#0E8AA8",
        "shortcuts": "#2563EB",
        "import": "#0D9488",
        "general-folders": "#C97A00",
        "braille": "#4F46E5",
        "advanced": "#4B505A"
    }

    var darkPalette = {
        "general": "#6E737E",
        "appearance": "#6462E8",
        "canvas": "#1B88F5",
        "save": "#2FB457",
        "note-input": "#E58A17",
        "score": "#A259EC",
        "percussion": "#E5484D",
        "audio-midi": "#E5437C",
        "midi-device-mapping": "#1EA1BF",
        "shortcuts": "#3B7CF6",
        "import": "#17A89B",
        "general-folders": "#DE8E14",
        "braille": "#655DF0",
        "advanced": "#585D68"
    }

    var table = isDark ? darkPalette : lightPalette
    return table[pageId] || (isDark ? "#585D68" : "#636872")
}

function buildSidebarModel(availablePages, isDark) {
    var pagesById = {}
    var pages = availablePages || []

    for (var i = 0; i < pages.length; ++i) {
        pagesById[pages[i].id] = pages[i]
    }

    var groups = sidebarGroups()
    var placed = {}
    var entries = []
    var navRow = 1

    for (var g = 0; g < groups.length; ++g) {
        var group = groups[g]
        var groupPages = []

        for (var p = 0; p < group.pageIds.length; ++p) {
            var pid = group.pageIds[p]
            if (pagesById[pid]) {
                groupPages.push(pagesById[pid])
                placed[pid] = true
            }
        }

        // Include any unrecognized page in the final group so nothing is ever lost.
        if (g === groups.length - 1) {
            for (var k = 0; k < pages.length; ++k) {
                if (!placed[pages[k].id]) {
                    groupPages.push(pages[k])
                    placed[pages[k].id] = true
                }
            }
        }

        if (groupPages.length === 0) {
            continue
        }

        entries.push({
            isHeader: true,
            groupId: group.id,
            groupIndex: g,
            title: group.title,
            pageIds: groupPages.map(function(pg) { return pg.id })
        })

        for (var j = 0; j < groupPages.length; ++j) {
            var page = groupPages[j]
            entries.push({
                isHeader: false,
                groupId: group.id,
                id: page.id,
                title: page.title || "",
                icon: page.icon,
                badgeColor: badgeColorForPage(page.id, isDark),
                navRow: navRow++
            })
        }
    }

    return entries
}

function allEntries() {
    var pGeneral = qsTrc("appshell/preferences", "General")
    var pAppearance = qsTrc("appshell/preferences", "Appearance")
    var pCanvas = qsTrc("appshell/preferences", "Canvas")
    var pSave = qsTrc("appshell/preferences", "Save")
    var pNoteInput = qsTrc("appshell/preferences", "Note input")
    var pScore = qsTrc("appshell/preferences", "Score")
    var pAudioMidi = qsTrc("appshell/preferences", "Audio & MIDI")
    var pMidiMappings = qsTrc("appshell/preferences", "MIDI mappings")
    var pPercussion = qsTrc("appshell/preferences", "Percussion")
    var pImport = qsTrc("appshell/preferences", "Import")
    var pShortcuts = qsTrc("appshell/preferences", "Shortcuts")
    var pFolders = qsTrc("appshell/preferences", "Folders")
    var pAdvanced = qsTrc("appshell/preferences", "Advanced")
    var pBraille = qsTrc("appshell/preferences", "Braille")

    return [
        // ---- General ----
        {
            key: "general.languages",
            pageId: "general",
            sectionKey: "languages",
            pageTitle: pGeneral,
            sectionTitle: qsTrc("appshell/preferences", "Languages"),
            title: qsTrc("appshell/preferences", "Languages"),
            keywords: ["language", "locale", "translation", "english", "chinese", "interface language", "restart",
                       "语言", "界面语言", "中文", "简体中文", "英文", "切换语言", "本地化"]
        },
        {
            key: "general.programStart",
            pageId: "general",
            sectionKey: "programStart",
            pageTitle: pGeneral,
            sectionTitle: qsTrc("appshell/preferences", "Program start"),
            title: qsTrc("appshell/preferences", "Program start"),
            keywords: ["startup", "launch", "start empty", "continue last session", "new score", "start with score", "welcome",
                       "程序启动", "启动", "上次进度", "继续上次", "新建乐谱", "启动乐谱", "开机"]
        },

        // ---- Appearance ----
        {
            key: "appearance.skin",
            pageId: "appearance",
            sectionKey: "skin",
            pageTitle: pAppearance,
            sectionTitle: qsTrc("appshell/preferences", "Interface skin"),
            title: qsTrc("appshell/preferences", "Interface skin"),
            keywords: ["skin", "atelier", "dorico", "default", "layout", "workspace", "window", "ui style",
                       "界面风格", "皮肤", "界面布局", "工作区", "经典", "风格"]
        },
        {
            key: "appearance.glassAppearance",
            pageId: "appearance",
            sectionKey: "skin",
            pageTitle: pAppearance,
            sectionTitle: qsTrc("appshell/preferences", "Interface skin"),
            title: qsTrc("appshell/preferences", "Glass appearance"),
            keywords: ["glass", "liquid glass", "standard", "tinted", "blur", "transparency", "frosted", "translucency",
                       "玻璃外观", "液态玻璃", "毛玻璃", "磨砂", "透明", "着色", "标准"]
        },
        {
            key: "appearance.themes",
            pageId: "appearance",
            sectionKey: "themes",
            pageTitle: pAppearance,
            sectionTitle: qsTrc("appshell/preferences", "Themes"),
            title: qsTrc("appshell/preferences", "Themes"),
            keywords: ["theme", "dark", "light", "dark mode", "light mode", "night", "color scheme",
                       "主题", "深色", "浅色", "暗黑", "暗色", "明亮", "夜间模式"]
        },
        {
            key: "appearance.followSystemTheme",
            pageId: "appearance",
            sectionKey: "themes",
            pageTitle: pAppearance,
            sectionTitle: qsTrc("appshell/preferences", "Themes"),
            title: qsTrc("appshell/preferences", "Follow system theme"),
            keywords: ["follow system", "system theme", "auto dark", "macos appearance",
                       "跟随系统主题", "自动切换", "系统外观"]
        },
        {
            key: "appearance.highContrast",
            pageId: "appearance",
            sectionKey: "themes",
            pageTitle: pAppearance,
            sectionTitle: qsTrc("appshell/preferences", "Themes"),
            title: qsTrc("appshell/preferences", "Enable high-contrast"),
            keywords: ["high contrast", "accessibility", "contrast", "white", "black",
                       "高对比度", "无障碍", "辅助功能", "对比度"]
        },
        {
            key: "appearance.accentColor",
            pageId: "appearance",
            sectionKey: "themes",
            pageTitle: pAppearance,
            sectionTitle: qsTrc("appshell/preferences", "Themes"),
            title: cleanLabel(qsTrc("appshell/preferences", "Accent color:")),
            keywords: ["accent", "accent color", "highlight", "tint", "swatch", "color",
                       "强调色", "主题色", "高亮色", "配色"]
        },
        {
            key: "appearance.uiColors",
            pageId: "appearance",
            sectionKey: "uiColors",
            pageTitle: pAppearance,
            sectionTitle: qsTrc("appshell/preferences", "UI colors"),
            title: qsTrc("appshell/preferences", "UI colors"),
            keywords: ["ui colors", "text and icons", "border color", "disabled text", "high contrast colors",
                       "用户界面颜色", "文本和图标", "边框颜色", "禁用文本"]
        },
        {
            key: "appearance.fontFace",
            pageId: "appearance",
            sectionKey: "uiFont",
            pageTitle: pAppearance,
            sectionTitle: qsTrc("appshell/preferences", "Appearance"),
            title: cleanLabel(qsTrc("appshell/preferences", "Font face:")),
            keywords: ["font", "font face", "font family", "ui font", "typeface",
                       "字型", "字体", "界面字体", "文字字体"]
        },
        {
            key: "appearance.bodyTextSize",
            pageId: "appearance",
            sectionKey: "uiFont",
            pageTitle: pAppearance,
            sectionTitle: qsTrc("appshell/preferences", "Appearance"),
            title: cleanLabel(qsTrc("appshell/preferences", "Body text size:")),
            keywords: ["font size", "text size", "body text", "pt", "scale", "ui size",
                       "正文字号", "字号", "字体大小", "界面缩放"]
        },
        {
            key: "appearance.background",
            pageId: "appearance",
            sectionKey: "background",
            pageTitle: pAppearance,
            sectionTitle: qsTrc("appshell/preferences", "Background"),
            title: qsTrc("appshell/preferences", "Background"),
            keywords: ["background", "canvas color", "wallpaper", "backdrop", "color",
                       "背景", "画布背景", "背景颜色", "壁纸", "底色"]
        },
        {
            key: "appearance.paper",
            pageId: "appearance",
            sectionKey: "paper",
            pageTitle: pAppearance,
            sectionTitle: qsTrc("appshell/preferences", "Paper"),
            title: qsTrc("appshell/preferences", "Paper"),
            keywords: ["paper", "notepaper", "page color", "foreground", "texture", "sheet", "wallpaper",
                       "纸张", "乐谱纸", "纸张颜色", "纸纹", "底图", "谱纸"]
        },
        {
            key: "appearance.invertScore",
            pageId: "appearance",
            sectionKey: "themeAdditionalOptions",
            pageTitle: pAppearance,
            sectionTitle: qsTrc("appshell/preferences", "Score canvas & paper"),
            title: qsTrc("appshell/preferences", "Invert score"),
            keywords: ["invert", "invert score", "dark score", "night mode", "white on black",
                       "黑底白谱", "反色", "反色谱面", "夜间谱面", "护眼"]
        },

        // ---- Canvas ----
        {
            key: "canvas.defaultZoom",
            pageId: "canvas",
            sectionKey: "zoom",
            pageTitle: pCanvas,
            sectionTitle: qsTrc("appshell/preferences", "Zoom"),
            title: cleanLabel(qsTrc("appshell/preferences", "Default zoom:")),
            keywords: ["zoom", "default zoom", "percentage", "page width", "whole page", "two pages", "magnification",
                       "缩放", "默认缩放", "缩放比例", "适合页宽", "整页", "双页", "放大"]
        },
        {
            key: "canvas.mouseZoomPrecision",
            pageId: "canvas",
            sectionKey: "zoom",
            pageTitle: pCanvas,
            sectionTitle: qsTrc("appshell/preferences", "Zoom"),
            title: cleanLabel(qsTrc("appshell/preferences", "Mouse zoom precision:")),
            keywords: ["mouse zoom", "wheel zoom", "precision", "sensitivity", "scroll zoom", "trackpad",
                       "鼠标缩放精度", "滚轮缩放", "缩放灵敏度", "缩放步进"]
        },
        {
            key: "canvas.scrollOrientation",
            pageId: "canvas",
            sectionKey: "scrollPages",
            pageTitle: pCanvas,
            sectionTitle: qsTrc("appshell/preferences", "Scroll pages"),
            title: qsTrc("appshell/preferences", "Scroll pages"),
            keywords: ["scroll", "scroll pages", "horizontal", "vertical", "page flow", "orientation", "direction",
                       "滚动页面", "翻页方向", "水平", "垂直", "横向", "纵向", "页面排列"]
        },
        {
            key: "canvas.limitScrollArea",
            pageId: "canvas",
            sectionKey: "scrollPages",
            pageTitle: pCanvas,
            sectionTitle: qsTrc("appshell/preferences", "Scroll pages"),
            title: qsTrc("appshell/preferences", "Limit scroll area to page borders"),
            keywords: ["limit scroll", "page borders", "scroll bounds", "canvas bounds",
                       "限制滚动", "将滚动区域限于页面内", "页边距", "边界"]
        },
        {
            key: "canvas.selectionProximity",
            pageId: "canvas",
            sectionKey: "miscellaneous",
            pageTitle: pCanvas,
            sectionTitle: qsTrc("appshell/preferences", "Miscellaneous"),
            title: cleanLabel(qsTrc("appshell/preferences", "Proximity for selecting elements:")),
            keywords: ["selection", "proximity", "click tolerance", "hit target", "px", "cursor",
                       "选取元素的容错距", "容错距", "选择距离", "点击容差", "像素"]
        },

        // ---- Save ----
        {
            key: "save.autoSave",
            pageId: "save",
            sectionKey: "autoSave",
            pageTitle: pSave,
            sectionTitle: qsTrc("appshell/preferences", "Auto save"),
            title: qsTrc("appshell/preferences", "Auto save"),
            keywords: ["auto save", "autosave", "backup", "recovery", "interval", "minutes", "periodic",
                       "自动保存", "定时保存", "备份", "恢复", "自动备份", "间隔", "分钟"]
        },

        // ---- Note input ----
        {
            key: "noteInput.defaultMode",
            pageId: "note-input",
            sectionKey: "noteInput",
            pageTitle: pNoteInput,
            sectionTitle: qsTrc("appshell/preferences", "Note input"),
            title: cleanLabel(qsTrc("appshell/preferences", "Default input mode:")),
            keywords: ["input mode", "default input", "by note name", "by duration", "step time", "note entry",
                       "默认输入模式", "输入模式", "按音名输入", "按时值输入", "打谱模式"]
        },
        {
            key: "noteInput.accidentals",
            pageId: "note-input",
            sectionKey: "noteInput",
            pageTitle: pNoteInput,
            sectionTitle: qsTrc("appshell/preferences", "Note input"),
            title: cleanLabel(qsTrc("appshell/preferences", "Apply accidentals, augmentation dots, and articulations:")),
            keywords: ["accidentals", "dots", "articulations", "next note", "previous note",
                       "变音号", "附点", "运音法", "演奏法", "下一个音符", "上一个音符"]
        },
        {
            key: "noteInput.durationCursor",
            pageId: "note-input",
            sectionKey: "noteInput",
            pageTitle: pNoteInput,
            sectionTitle: qsTrc("appshell/preferences", "Note input"),
            title: cleanLabel(qsTrc("appshell/preferences", "Input by duration mode cursor:")),
            keywords: ["duration cursor", "above staff", "on staff", "cursor",
                       "时值模式光标", "光标", "谱表之上", "在谱表内"]
        },
        {
            key: "noteInput.midiInput",
            pageId: "note-input",
            sectionKey: "midiInput",
            pageTitle: pNoteInput,
            sectionTitle: qsTrc("appshell/preferences", "MIDI devices"),
            title: qsTrc("appshell/preferences", "Enable MIDI input"),
            keywords: ["midi", "midi input", "midi keyboard", "controller", "key press", "real-time", "delay",
                       "启用MIDI输入", "MIDI键盘", "外接键盘", "按键输入", "实时输入", "音符间延迟", "延迟"]
        },
        {
            key: "noteInput.realtimeDelay",
            pageId: "note-input",
            sectionKey: "midiInput",
            pageTitle: pNoteInput,
            sectionTitle: qsTrc("appshell/preferences", "Real-time input modes"),
            title: cleanLabel(qsTrc("appshell/preferences", "Delay between notes:")),
            keywords: ["real-time", "realtime", "advance", "key release", "delay", "ms",
                       "实时输入模式", "音符间延迟", "松开按键", "毫秒"]
        },
        {
            key: "noteInput.notePreview",
            pageId: "note-input",
            sectionKey: "notePreview",
            pageTitle: pNoteInput,
            sectionTitle: qsTrc("appshell/preferences", "Note preview"),
            title: qsTrc("appshell/preferences", "Hear playback when adding, editing, and selecting notes"),
            keywords: ["preview", "playback", "sound", "audition", "chord", "nashville", "dynamics", "velocity", "duration",
                       "音符预览", "预览回放", "试听", "播放和弦", "和弦符号", "力度", "回放时长", "MIDI速度"]
        },
        {
            key: "noteInput.voiceAssignment",
            pageId: "note-input",
            sectionKey: "voiceAssignment",
            pageTitle: pNoteInput,
            sectionTitle: qsTrc("appshell/preferences", "Voice assignment"),
            title: qsTrc("appshell/preferences", "Voice assignment"),
            keywords: ["voice", "voices", "dynamics", "hairpins", "all voices", "single voice",
                       "声部指派", "声部", "力度", "楔形记号", "渐强", "渐弱", "所有声部"]
        },
        {
            key: "noteInput.fretboardDiagrams",
            pageId: "note-input",
            sectionKey: "fretboardDiagrams",
            pageTitle: pNoteInput,
            sectionTitle: qsTrc("appshell/preferences", "Fretboard diagrams"),
            title: qsTrc("appshell/preferences", "Fretboard diagrams"),
            keywords: ["fretboard", "guitar", "chord diagrams", "autofill", "chord symbols",
                       "品格图", "和弦图", "吉他", "自动填充"]
        },
        {
            key: "noteInput.noteColors",
            pageId: "note-input",
            sectionKey: "noteColors",
            pageTitle: pNoteInput,
            sectionTitle: qsTrc("appshell/preferences", "Note colors"),
            title: qsTrc("appshell/preferences", "Color notes outside of usable pitch range"),
            keywords: ["note colors", "pitch range", "out of range", "red notes", "guitar bends", "hammer-on", "pull-off",
                       "音符颜色", "超音域", "音域着色", "吉他推弦", "击弦", "勾弦"]
        },

        // ---- Score ----
        {
            key: "score.defaultFiles",
            pageId: "score",
            sectionKey: "defaultFiles",
            pageTitle: pScore,
            sectionTitle: qsTrc("appshell/preferences", "Default files"),
            title: qsTrc("appshell/preferences", "Default files"),
            keywords: ["default files", "default style", "part style", "score order", "mss", "xml", "instrument order",
                       "默认文件", "默认样式", "总谱样式", "分谱样式", "乐谱顺序列表", "乐器排序"]
        },

        // ---- Audio & MIDI ----
        {
            key: "audioMidi.audioDevice",
            pageId: "audio-midi",
            sectionKey: "audioApi",
            pageTitle: pAudioMidi,
            sectionTitle: qsTrc("appshell/preferences", "Audio"),
            title: cleanLabel(qsTrc("appshell/preferences", "Audio device:")),
            keywords: ["audio", "audio api", "audio device", "output", "speakers", "headphones", "sound card",
                       "coreaudio", "wasapi", "asio", "jack", "alsa", "driver",
                       "音频", "音频设备", "声卡", "扬声器", "耳机", "输出设备", "音频API", "驱动"]
        },
        {
            key: "audioMidi.bufferSize",
            pageId: "audio-midi",
            sectionKey: "audioApi",
            pageTitle: pAudioMidi,
            sectionTitle: qsTrc("appshell/preferences", "Audio"),
            title: cleanLabel(qsTrc("appshell/preferences", "Buffer size:")),
            keywords: ["buffer", "buffer size", "sample rate", "latency", "crackling", "glitches", "hz", "samples",
                       "缓冲区大小", "缓冲", "采样率", "延迟", "爆音", "卡顿"]
        },
        {
            key: "audioMidi.midiDevices",
            pageId: "audio-midi",
            sectionKey: "midiDevices",
            pageTitle: pAudioMidi,
            sectionTitle: qsTrc("appshell/preferences", "MIDI"),
            title: cleanLabel(qsTrc("appshell/preferences", "MIDI input:")) + " / " + cleanLabel(qsTrc("appshell/preferences", "MIDI output:")),
            keywords: ["midi", "midi input", "midi output", "midi 2.0", "synthesizer", "device", "port",
                       "MIDI输入", "MIDI输出", "MIDI设备", "外部音源", "合成器", "MIDI 2.0"]
        },
        {
            key: "audioMidi.mixer",
            pageId: "audio-midi",
            sectionKey: "mixer",
            pageTitle: pAudioMidi,
            sectionTitle: qsTrc("appshell/preferences", "Mixer"),
            title: qsTrc("appshell/preferences", "Toggle track mute by showing/hiding instruments in the Layout panel"),
            keywords: ["mixer", "mute", "hidden instruments", "layout panel", "tracks", "solo",
                       "混音器", "静音", "隐藏乐器", "轨道静音", "布局面板"]
        },
        {
            key: "audioMidi.onlineSounds",
            pageId: "audio-midi",
            sectionKey: "onlineSounds",
            pageTitle: pAudioMidi,
            sectionTitle: qsTrc("appshell/preferences", "Online sounds"),
            title: qsTrc("appshell/preferences", "Online sounds"),
            keywords: ["online sounds", "cloud sounds", "background processing", "progress", "error dialog",
                       "在线音色", "后台处理", "处理进度", "错误弹窗"]
        },

        // ---- MIDI mappings ----
        {
            key: "midiMapping.remoteControl",
            pageId: "midi-device-mapping",
            sectionKey: "midiMapping",
            pageTitle: pMidiMappings,
            sectionTitle: pMidiMappings,
            title: pMidiMappings,
            keywords: ["midi mapping", "midi mappings", "remote control", "controller", "pedal", "cc", "bind",
                       "MIDI映射", "MIDI遥控", "控制器映射", "踏板", "按键映射"]
        },

        // ---- Percussion ----
        {
            key: "percussion.autoShow",
            pageId: "percussion",
            sectionKey: "percussionAutoShow",
            pageTitle: pPercussion,
            sectionTitle: qsTrc("notation/percussion", "Triggering the percussion panel"),
            title: qsTrc("notation/percussion", "Triggering the percussion panel"),
            keywords: ["percussion", "drum", "drumset", "panel", "auto show", "auto close", "unpitched",
                       "打击乐", "鼓谱", "打击乐面板", "鼓谱面板", "自动打开", "自动关闭"]
        },
        {
            key: "percussion.legacyPanel",
            pageId: "percussion",
            sectionKey: "percussionLegacy",
            pageTitle: pPercussion,
            sectionTitle: qsTrc("appshell/preferences", "Legacy panel"),
            title: qsTrc("notation/percussion", "Use legacy percussion panel"),
            keywords: ["legacy percussion", "old drumset", "classic panel",
                       "旧面板", "旧版打击乐面板", "经典鼓谱面板"]
        },

        // ---- Import ----
        {
            key: "import.style",
            pageId: "import",
            sectionKey: "importStyle",
            pageTitle: pImport,
            sectionTitle: qsTrc("appshell/preferences", "Style used for import"),
            title: qsTrc("appshell/preferences", "Style used for import"),
            keywords: ["import style", "built-in style", "style file", "mss",
                       "导入样式", "用于导入的样式", "内建样式", "样式文件"]
        },
        {
            key: "import.charsets",
            pageId: "import",
            sectionKey: "charsets",
            pageTitle: pImport,
            sectionTitle: qsTrc("appshell/preferences", "Character set used when importing binary files"),
            title: cleanLabel(qsTrc("appshell/preferences", "Overture import character set:")),
            keywords: ["charset", "character set", "overture", "ove", "encoding", "gbk", "utf-8", "binary",
                       "字符集", "编码", "乱码", "Overture导入字符集"]
        },
        {
            key: "import.musicXml",
            pageId: "import",
            sectionKey: "musicXml",
            pageTitle: pImport,
            sectionTitle: qsTrc("appshell/preferences", "MusicXML"),
            title: qsTrc("appshell/preferences", "MusicXML"),
            keywords: ["musicxml", "mxl", "xml", "import layout", "breaks", "edwin", "default typeface", "infer text",
                       "导入版面", "换行", "分页符", "默认字体", "推断文本类型"]
        },
        {
            key: "import.midi",
            pageId: "import",
            sectionKey: "midiImport",
            pageTitle: pImport,
            sectionTitle: qsTrc("appshell/preferences", "MIDI"),
            title: cleanLabel(qsTrc("appshell/preferences", "Shortest note:")),
            keywords: ["midi import", "shortest note", "quantize", "quantization", "mid",
                       "最短音符", "MIDI导入", "量化", "时值"]
        },
        {
            key: "import.mei",
            pageId: "import",
            sectionKey: "mei",
            pageTitle: pImport,
            sectionTitle: qsTrc("appshell/preferences", "MEI"),
            title: qsTrc("appshell/preferences", "Import MEI layout"),
            keywords: ["mei", "music encoding initiative", "import mei layout",
                       "导入MEI布局", "MEI"]
        },

        // ---- Shortcuts ----
        {
            key: "shortcuts.all",
            pageId: "shortcuts",
            sectionKey: "shortcuts",
            pageTitle: pShortcuts,
            sectionTitle: pShortcuts,
            title: pShortcuts,
            keywords: ["shortcuts", "keyboard shortcuts", "keybindings", "hotkeys", "define", "import shortcuts", "export shortcuts",
                       "快捷键", "热键", "键位", "键盘快捷键", "自定义快捷键", "导入快捷键", "导出快捷键"]
        },

        // ---- Folders ----
        {
            key: "folders.scores",
            pageId: "general-folders",
            sectionKey: "folders",
            pageTitle: pFolders,
            sectionTitle: qsTrc("appshell/preferences", "Folders"),
            title: qsTrc("appshell/preferences", "Scores") + " · " + qsTrc("appshell/preferences", "Styles") + " · " + qsTrc("appshell/preferences", "Templates"),
            keywords: ["folders", "directories", "paths", "scores", "styles", "templates", "plugins",
                       "文件夹", "目录", "路径", "乐谱文件夹", "样式", "模板", "插件", "保存路径"]
        },
        {
            key: "folders.soundFontsVst",
            pageId: "general-folders",
            sectionKey: "folders",
            pageTitle: pFolders,
            sectionTitle: qsTrc("appshell/preferences", "Folders"),
            title: qsTrc("appshell/preferences", "SoundFonts") + " · " + qsTrc("appshell/preferences", "Musical symbol fonts") + " · " + qsTrc("appshell/preferences", "VST3"),
            keywords: ["soundfonts", "sf2", "sf3", "sfz", "vst", "vst3", "music fonts", "smufl", "plugins",
                       "声音字体", "音色库", "音乐符号字体", "谱号字体", "VST插件", "音源目录"]
        },

        // ---- Advanced ----
        {
            key: "advanced.all",
            pageId: "advanced",
            sectionKey: "advanced",
            pageTitle: pAdvanced,
            sectionTitle: pAdvanced,
            title: pAdvanced,
            keywords: ["advanced", "internal", "config", "keys", "hidden settings", "developer", "reset",
                       "高级", "高级设置", "内部配置", "配置项", "偏好值", "键值"]
        },

        // ---- Braille ----
        {
            key: "braille.enable",
            pageId: "braille",
            sectionKey: "brailleEnable",
            pageTitle: pBraille,
            sectionTitle: qsTrc("appshell/preferences", "Enable/disable"),
            title: qsTrc("appshell/preferences", "Show braille panel"),
            keywords: ["braille", "accessibility", "braille panel", "blind", "screen reader",
                       "盲文", "显示盲文面板", "盲文面板", "无障碍", "辅助功能"]
        },
        {
            key: "braille.advanced",
            pageId: "braille",
            sectionKey: "brailleAdvanced",
            pageTitle: pBraille,
            sectionTitle: qsTrc("appshell/preferences", "Advanced options"),
            title: cleanLabel(qsTrc("appshell/preferences", "Braille table for lyrics:")) + " · " + cleanLabel(qsTrc("appshell/preferences", "Interval direction:")),
            keywords: ["braille table", "lyrics", "interval direction", "louis",
                       "唱词盲文表", "盲文表", "音程方向"]
        }
    ]
}

function tokenize(query) {
    var trimmed = String(query || "").trim().toLowerCase()
    if (!trimmed) {
        return []
    }
    return trimmed.split(/\s+/).filter(function(token) {
        return token.length > 0
    })
}

function scoreEntry(entry, tokens) {
    var titleLow = String(entry.title || "").toLowerCase()
    var sectionLow = String(entry.sectionTitle || "").toLowerCase()
    var pageLow = String(entry.pageTitle || "").toLowerCase()
    var pageIdLow = String(entry.pageId || "").toLowerCase()
    var keywordsList = entry.keywords || []
    var keywordsLow = keywordsList.join(" ").toLowerCase()

    var haystack = titleLow + " " + sectionLow + " " + pageLow + " " + pageIdLow + " " + keywordsLow
    var score = 0

    for (var i = 0; i < tokens.length; ++i) {
        var token = tokens[i]
        if (haystack.indexOf(token) === -1) {
            return -1
        }

        if (titleLow.indexOf(token) === 0) {
            score += 100
        } else if (titleLow.indexOf(token) !== -1) {
            score += 65
        } else if (sectionLow.indexOf(token) !== -1) {
            score += 45
        } else if (keywordsLow.indexOf(token) !== -1) {
            score += 35
        } else {
            score += 20
        }
    }

    return score
}

function search(query, availablePages, isDark) {
    var trimmed = String(query || "").trim()
    var tokens = tokenize(trimmed)
    var emptyResult = {
        query: trimmed,
        totalMatches: 0,
        pageMatchCounts: {},
        groups: []
    }

    if (tokens.length === 0) {
        return emptyResult
    }

    var pageMeta = {}
    var pages = availablePages || []
    for (var p = 0; p < pages.length; ++p) {
        pageMeta[pages[p].id] = pages[p]
    }

    var entries = allEntries()
    var grouped = {}
    var pageMatchCounts = {}
    var totalMatches = 0

    for (var i = 0; i < entries.length; ++i) {
        var entry = entries[i]
        if (!pageMeta[entry.pageId]) {
            continue
        }

        var score = scoreEntry(entry, tokens)
        if (score < 0) {
            continue
        }

        totalMatches++
        pageMatchCounts[entry.pageId] = (pageMatchCounts[entry.pageId] || 0) + 1

        if (!grouped[entry.pageId]) {
            grouped[entry.pageId] = {
                pageId: entry.pageId,
                pageTitle: pageMeta[entry.pageId].title || entry.pageTitle,
                icon: pageMeta[entry.pageId].icon,
                badgeColor: badgeColorForPage(entry.pageId, isDark),
                bestScore: score,
                items: []
            }
        } else if (score > grouped[entry.pageId].bestScore) {
            grouped[entry.pageId].bestScore = score
        }

        grouped[entry.pageId].items.push({
            key: entry.key,
            pageId: entry.pageId,
            sectionKey: entry.sectionKey,
            pageTitle: pageMeta[entry.pageId].title || entry.pageTitle,
            sectionTitle: entry.sectionTitle,
            title: entry.title,
            score: score
        })
    }

    var groupList = []
    for (var pid in grouped) {
        var grp = grouped[pid]
        grp.items.sort(function(a, b) { return b.score - a.score })
        groupList.push(grp)
    }

    groupList.sort(function(a, b) {
        if (b.bestScore !== a.bestScore) {
            return b.bestScore - a.bestScore
        }
        return a.pageTitle.localeCompare(b.pageTitle)
    })

    return {
        query: trimmed,
        totalMatches: totalMatches,
        pageMatchCounts: pageMatchCounts,
        groups: groupList
    }
}
