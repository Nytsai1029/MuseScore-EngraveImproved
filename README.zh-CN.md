<p align="center">
  <img src="share/icons/musescore_logo_full.png" alt="MuseScore Engrave Improved logo" width="380">
</p>

<h1 align="center">MuseScore Engrave Improved</h1>

<p align="center">
  基于 MuseScore Studio 4.6.5 的分支，现处于 Beta 阶段，专注于更细致的制谱控制、更干净的乐谱间距、面向刻版的 Atelier 工作区，以及更可预期的 PDF / 图片输出。
</p>

<p align="center">
  <a href="README.md">English</a>
  ·
  <a href="https://github.com/Nytsai1029/MuseScore-EngraveImproved/releases">下载</a>
  ·
  <a href="examples/">示范工程</a>
  ·
  <a href="docs/releases/beta.md">Beta 说明</a>
  ·
  <a href="LICENSE.txt">许可证</a>
</p>

<p align="center">
  <img alt="C++" src="https://img.shields.io/badge/C%2B%2B-17-00599c">
  <img alt="Qt" src="https://img.shields.io/badge/Qt-6-41cd52">
  <img alt="Platforms" src="https://img.shields.io/badge/platforms-macOS%20%7C%20Windows%20%7C%20Linux-blue">
  <img alt="Status" src="https://img.shields.io/badge/status-beta-ea580c">
  <img alt="License" src="https://img.shields.io/badge/license-GPL--3.0--only-16a34a">
</p>

> [!WARNING]
> **Beta 阶段提示：** 本项目由个人开发，目前处于 Beta 阶段，并非正式稳定版，主要在 macOS 上开发和测试（Windows / Linux 测试相对较少）。功能、界面及 `.msdz` 格式细节仍可能调整。请务必为重要乐谱和字体保留备份，发布前请仔细核对导出的 PDF / PNG 效果。

## 示范工程

[`examples/`](examples/) 目录提供了一份刻版示范工程（[`Träumerei.msdz`](examples/Tr%C3%A4umerei.msdz)）以及使用本应用直接导出的 360 DPI 参考图（[`Träumerei.png`](examples/Tr%C3%A4umerei.png)）。

<p align="center">
  <a href="examples/">
    <img src="examples/Tr%C3%A4umerei.png" alt="MuseScore Engrave Improved 导出的 Träumerei 示范乐谱" width="720">
  </a>
</p>

<sub>
  注：<code>Träumerei.msdz</code> 使用了外部 / 系统字体（音乐字体 <code>Chaconne Ex</code>，文本字体 <code>Palatino</code>、<code>Century OS MT Std</code>、<code>CenturyNo1SB-Bold</code>）。若本机未安装对应字体，打开工程时会自动回退到替代字体；<code>Träumerei.png</code> 为当前版本下的参考导出效果。
</sub>

## 为什么做这个分支

MuseScore Engrave Improved 面向需要更精细手动制谱控制的乐谱。它基于 MuseScore Studio 4.6.5，加入了更丰富的排版参数、专门的刻版工作流、实时制谱选项预览、内置 SMuFL 字体设计器，以及更一致的导出体验。

这个项目不是要把 MuseScore 改造成另一个记谱软件，而是为编曲者、抄谱者和制谱师在熟悉的 MuseScore 环境里提供更直接、更可控的最终版面控制能力。

## 亮点

### 制谱与间距控制

- **横向间距：** 密度自适应间距（日式浄书风格）、同行内同音价等距、变音号与调号精细间距、兼顾加线的间距计算，以及跨谱表符杠间距偏移开关。
- **延音线、圆滑线与线条：** 延音线三基准跨度曲线、按音位分项端点微调、圆滑末端、调号拍号留白；关闭自动放置后自由拖动连线控制点；可拖动的放任号（laissez vibrer）；支持八度线折线与按住 Shift 按可见锚点水平对齐。
- **音符、符杠、符干与加线：** 自定义符杠定位与分音程档倾斜规则、按符头位置自定义符干长度、相邻加线自动缩短及避让相邻符头与符干，并支持单独隐藏指定加线而不扰动其余排版。
- **音符间距工具：** 在排版模式中拖动手柄调整音符间距，并自动吸附到等距。
- **力度、文字与清晰度：** SMuFL 字体渲染组合力度（如 `mf`、`pp`）自动优先使用预组合字形、带括号变音记号 SMuFL 合成字形、文本与线条独立遮罩小节线、斜向渐强渐弱开口保持竖直、表情与谱表文字倾斜、文字字距（tracking）、可编辑手型符号、速度与渐强渐弱等线条中间的文本，以及对齐参考线。

### 自定义符号

- 在符号编辑器中绘制自己的符号，存入符号库，点按放入乐谱或用 Shift+P 按名称输入；符头、音簇、方框、技法线与时长括号也可自定义。
- 线条的端头、虚线、文本与颜色可逐项设置，既可应用于全部同类线条，也可只改所选的一条；还可生成演奏说明页，列出乐谱所用的符号。

### Atelier 界面与实时制谱选项

- **Atelier 工作区：** 首次安装时的默认界面，仍可切换到默认与 Dorico 皮肤。它将工作拆分为 **输入｜排版｜预览** 三种模式，配统一工具栏、可调宽侧栏、液态玻璃材质与分谱直达切换。
- **独立排版模式：** 禁止误触音高与时值编辑，支持快捷键切换微调步长、加线参考线、选区谱行打印预览，以及状态栏排版一致性差异提示与定位。
- **实时制谱选项：** 可搜索、可按页按节重置的制谱选项对话框，支持实时乐谱预览、改动高亮、默认值对比、谱面直接拖动手柄调参，并补齐全部 69 项文本样式实时预览。

### 内置 SMuFL 字体设计器

- 可在独立窗口中浏览与编辑 SMuFL 音乐字体的字形轮廓与元数据，并在导出 OTF 字体时自动写出 OpenType GSUB `liga` 连字表。

### 导出、渲染与离线化整理

- **更一致的导出与渲染加速：** 改进回退字体斜体文本在 PDF 中的表现、支持 PDF 文字转矢量路径与创建程序预设、SVG Illustrator 兼容选项，以及瓦片渲染加速。
- **本地优先：** 移除本分支不适用的官方云端与在线服务（MuseScore.com 发布、Audio.com、学习 / MuseSounds 页面等），保存与浏览完全保持本地化。应用仅在启动时以及选择“检查更新”时向 GitHub 查询新版本。

## 与原版相比

| 需求 | 标准 MuseScore Studio | MuseScore Engrave Improved（Beta） |
| --- | --- | --- |
| 通用记谱编辑 | 功能完整且稳定 | 保留 MuseScore Studio 4.6.5 基础 |
| 精细手动制谱 | 可用，但直接覆写项有限 | 扩展间距、延音线 / 圆滑线、符杠、符干、加线与文字控制 |
| 样式编辑 | 静态样式对话框 | 可搜索的实时制谱选项，支持谱例高亮与手柄拖拽调参 |
| 工作区皮肤 | 单一编辑视图 | 新增 Atelier（输入 / 排版 / 预览）与 Dorico 皮肤 |
| 自定义符号 | 限于已有符号 | 符号编辑器与符号库，可自制符号、线条、方框与符头 |
| SMuFL 音乐字体 | 需借助外部字体工具 | 内置 SMuFL 字体设计器，支持 OTF 与 GSUB `liga` 导出 |
| 导出与编辑器一致 | 常见场景表现良好 | 改进回退斜体 PDF、新增文字转矢量路径与组合力度预组合字形 |
| 文件格式与兼容 | 标准 `.mscz` | 使用 `.msdz` 并记录排版指纹，同时支持导出官方 `.mscz` |

## 文件格式

本分支默认使用 `.msdz` 后缀保存乐谱，以将分支专属制谱数据与**排版指纹**同标准 MuseScore Studio 项目区分开，并在重新打开时提示版面是否与保存时一致。

如需交回标准 MuseScore Studio 打开，可使用导出官方 `.mscz` 功能（以显式数值写出排版）。当前处于 **Beta** 阶段，将正式乐谱放入 `.msdz` 工作流前请务必保留备份。

## 环境要求

- CMake 和 Ninja
- Qt 6 开发环境
- MuseScore Studio 支持的平台工具链
- macOS、Windows 或 Linux

平台相关的依赖配置以 `buildscripts/ci/` 下的脚本为准。

## 构建

配置、编译并安装本地 Debug 应用包（生成 `build.debug/` 和 `build.install/`）：

```bash
./ninja_build.sh -t installdebug
```

运行已安装的 macOS Debug 应用：

```bash
build.install/mscore.app/Contents/MacOS/mscore
```

## 导出检查

使用已安装的 app bundle 进行命令行无界面 PDF / PNG 导出检查（在 macOS 上不要传入 `-F` / `-R`，以免清空真实偏好设置）：

```bash
env HOME=/private/tmp/musescore-home QT_QPA_PLATFORM=offscreen \
  build.install/mscore.app/Contents/MacOS/mscore \
  -f -o /tmp/out.pdf examples/Träumerei.msdz
```

## 本地开发

常用的增量编辑、构建与安装循环：

```bash
ninja -C build.debug mscore
ninja -C build.debug install
```

单元测试已在 `build.debug` 中注册并按需编译，例如：

```bash
ninja -C build.debug engraving_tests
```

## 项目结构

```text
examples/           示范工程 .msdz 及参考导出 PNG
src/engraving/      制谱模型、布局、渲染、读写逻辑
src/notation/       记谱 UI 集成、Atelier 模式与实时制谱选项
src/symbols/        符号编辑器与符号库
src/fontdesign/     内置 SMuFL 字体设计器与 OTF / GSUB 导出
src/importexport/   PDF、PNG、SVG、MusicXML 以及其他导入导出路径
src/project/        项目打开、保存和导出行为
src/framework/      共享绘制、UI、音频、诊断和应用框架
share/              应用资源与多语言译文
fonts/              内置音乐和文本字体
buildscripts/       CI 和平台构建脚本
docs/               代码风格、发布说明与插件 API 文档
```

## 状态

当前为 **Beta** 阶段软件，由个人开发，并非正式稳定版。完整说明与免责声明请见 [`docs/releases/beta.md`](docs/releases/beta.md)。在公开或交付任何乐谱前，建议按「打开乐谱 → 检查版面 → 导出 PDF / PNG → 与编辑器视图逐页对比」的流程核验。

## 许可证

MuseScore Engrave Improved 沿用 MuseScore Studio 的 GPL-3.0-only 许可模型。详见 [`LICENSE.txt`](LICENSE.txt)。
