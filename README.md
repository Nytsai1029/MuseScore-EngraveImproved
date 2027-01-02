<p align="center">
  <img src="share/icons/musescore_logo_full.png" alt="MuseScore Engrave Improved logo" width="380">
</p>

<h1 align="center">MuseScore Engrave Improved</h1>

<p align="center">
  A fork of MuseScore Studio 4.6.5, now in beta, for finer engraving control, cleaner score spacing, an engraving-first Atelier workspace, and predictable PDF/image output.
</p>

<p align="center">
  <a href="README.zh-CN.md">简体中文</a>
  ·
  <a href="https://github.com/Nytsai1029/MuseScore-EngraveImproved/releases">Releases</a>
  ·
  <a href="examples/">Examples</a>
  ·
  <a href="docs/releases/beta.md">Beta Notice</a>
  ·
  <a href="LICENSE.txt">License</a>
</p>

<p align="center">
  <img alt="C++" src="https://img.shields.io/badge/C%2B%2B-17-00599c">
  <img alt="Qt" src="https://img.shields.io/badge/Qt-6-41cd52">
  <img alt="Platforms" src="https://img.shields.io/badge/platforms-macOS%20%7C%20Windows%20%7C%20Linux-blue">
  <img alt="Status" src="https://img.shields.io/badge/status-beta-ea580c">
  <img alt="License" src="https://img.shields.io/badge/license-GPL--3.0--only-16a34a">
</p>

> [!WARNING]
> **Beta software:** This is a personal project and not yet a stable release. It is primarily developed and tested on macOS (Windows and Linux receive less testing). Features, UI, and `.msdz` format details may still change. Always keep backups of important scores and fonts, and review exported PDF/PNG output before publication.

## Example Score

The [`examples/`](examples/) directory includes an engraving showcase ([`Träumerei.msdz`](examples/Tr%C3%A4umerei.msdz)) alongside a 360 DPI reference PNG ([`Träumerei.png`](examples/Tr%C3%A4umerei.png)) exported directly from the app.

<p align="center">
  <a href="examples/">
    <img src="examples/Tr%C3%A4umerei.png" alt="Träumerei example engraving exported from MuseScore Engrave Improved" width="720">
  </a>
</p>

<sub>
  Note: <code>Träumerei.msdz</code> uses external/system fonts (<code>Chaconne Ex</code>, <code>Palatino</code>, <code>Century OS MT Std</code>, <code>CenturyNo1SB-Bold</code>). Opening it without those fonts installed will substitute fallback fonts; <code>Träumerei.png</code> shows the intended reference output.
</sub>

## Why This Fork

MuseScore Engrave Improved exists for scores that need more hands-on engraving control than the default editing surface exposes. It builds on MuseScore Studio 4.6.5 and adds deeper layout parameters, a dedicated engraving workflow, live style previews, built-in SMuFL font editing, and more consistent export behavior.

The goal is not to turn MuseScore into a completely different notation program. It is a focused fork for arrangers, copyists, and engravers who want to keep working in a familiar MuseScore environment while gaining finer control over the final page.

## Highlights

### Engraving & Spacing Control

- **Horizontal spacing:** density-adaptive spacing (Japanese engraving style), equal spacing for equal note values, fine-grained accidental and key-signature spacing, ledger-line-aware spacing, and cross-staff beam spacing controls.
- **Ties, slurs & lines:** three-anchor tie span curves, position-based tie endpoint tuning, rounded tie tips, key/time-signature clearance, free control-point dragging with auto placement off, draggable laissez vibrer lines, and broken/shaped ottava and line editing with anchor-aligned Shift-drag.
- **Notes, beams, stems & ledger lines:** custom beam positioning and interval-specific slant rules, position-based stem length control, automatic ledger-line shortening and collision avoidance (adjacent noteheads and stems), and hiding individual ledger lines without disturbing layout.
- **Note spacing tool:** drag handles in Engrave mode to adjust the space between notes, with snapping to equal distances.
- **Dynamics, text & clarity:** automatic SMuFL precomposed combined dynamics (`mf`, `pp`, etc.), SMuFL parenthesized accidentals, barline masking for text and lines, slanted hairpins with vertical ends, slanted expression/staff text, text letter spacing (tracking), editable hand symbols, text in the middle of tempo, dynamic, and text lines, and alignment guides.

### Custom Symbols

- Draw symbols in the symbol editor, keep them in a library, and enter them by click or by name with Shift+P. Noteheads, clusters, boxes, technique lines, and duration brackets can be customized too.
- Style the ends, dashes, text, and colors of each line, for all its uses or only for the selected one, and list the symbols of a score on a performance notes page.

### Atelier Interface & Live Engraving Options

- **Atelier workspace:** the interface of new installations, with the Default and Dorico skins still available. Atelier splits work into **Input**, **Engrave**, and **Preview** modes with a unified toolbar, resizable panels, liquid-glass styling, and direct part switching.
- **Dedicated Engrave mode:** disables note input and pitch/duration edits while offering configurable keyboard nudging steps, ledger guides, system print preview, and layout drift detection.
- **Live Engraving Options:** searchable style dialog with live rendered score examples, change highlights, default comparison, interactive draggable preview handles, and live previews across all 69 text styles.

### Built-in SMuFL Font Designer

- Inspect and edit SMuFL music font glyphs and metadata in a dedicated window, and export OTF fonts with automatic OpenType GSUB `liga` ligature tables for combined dynamics.

### Export, Rendering & Offline Cleanup

- **Predictable output & faster canvas:** preserves italic/bold-italic fallback text in PDF, optional PDF text vectorization, PDF creator metadata presets, SVG Illustrator compatibility, and tile-based score rendering acceleration.
- **Local-first workflow:** removes non-functional upstream online services (MuseScore.com publish, Audio.com, MuseSounds/Learn) so saving and navigation stay local. The app only asks GitHub for newer releases, at startup and when you choose Check for update.

## How It Compares

| Need | Standard MuseScore Studio | MuseScore Engrave Improved (Beta) |
| --- | --- | --- |
| General notation editing | Full-featured and stable | Keeps the MuseScore Studio 4.6.5 foundation |
| Fine manual engraving | Available, with limited direct overrides | Adds extensive spacing, tie/slur, beam, stem, ledger-line, and text controls |
| Style editing | Static style dialog | Searchable Engraving Options with live score previews and draggable handles |
| Workspace modes | Single-mode score view | Adds Atelier (Input / Engrave / Preview) and Dorico skins |
| Custom symbols | Limited to existing symbols | Symbol editor and library for your own symbols, lines, boxes, and noteheads |
| SMuFL music fonts | External font tools required | Built-in SMuFL Font Designer with OTF + GSUB `liga` export |
| Export matching editor view | Good for common cases | Fixes fallback italic PDF issues, adds PDF text vectorization and precomposed dynamics |
| File format & compatibility | Standard `.mscz` | Uses `.msdz` with layout fingerprints, plus export to official `.mscz` |

## File Format

Scores edited in this fork default to the `.msdz` suffix. This keeps fork-specific engraving data and **layout fingerprints** separate from stock MuseScore Studio projects, and lets the app detect layout differences when a score is reopened.

When you need to hand a score back to stock MuseScore Studio, you can export to official `.mscz` with explicit layout values written out. Because this fork is in **beta**, always keep backups of important scores before moving them into an `.msdz` workflow.

## Requirements

- CMake and Ninja
- Qt 6 development environment
- A platform toolchain supported by MuseScore Studio
- macOS, Windows, or Linux

For platform-specific dependency setup, use the scripts under `buildscripts/ci/` as the source of truth.

## Build

Configure, build, and install a local debug bundle (`build.debug/` and `build.install/`):

```bash
./ninja_build.sh -t installdebug
```

Run the installed macOS debug app:

```bash
build.install/mscore.app/Contents/MacOS/mscore
```

## Export Check

Use the installed app bundle for headless PDF or PNG export checks (avoid `-F` / `-R` on macOS, as they reset the real preferences plist):

```bash
env HOME=/private/tmp/musescore-home QT_QPA_PLATFORM=offscreen \
  build.install/mscore.app/Contents/MacOS/mscore \
  -f -o /tmp/out.pdf examples/Träumerei.msdz
```

## Local Development

Common incremental edit-build-install loop:

```bash
ninja -C build.debug mscore
ninja -C build.debug install
```

Unit tests are registered in `build.debug` and built on demand per module:

```bash
ninja -C build.debug engraving_tests
```

## Project Structure

```text
examples/           Example .msdz scores and reference PNG exports
src/engraving/      Engraving model, layout, rendering, read/write logic
src/notation/       Notation UI integration, Atelier modes, Engraving Options
src/symbols/        Symbol editor and symbol library
src/fontdesign/     Built-in SMuFL music font editor and OTF/GSUB exporter
src/importexport/   PDF, PNG, SVG, MusicXML, and other import/export paths
src/project/        Project open/save/export behavior
src/framework/      Shared drawing, UI, audio, diagnostics, and app framework
share/              Application resources and translations
fonts/              Bundled music and text fonts
buildscripts/       CI and platform build scripts
docs/               Code style, release notes, and plugin API documentation
```

## Status

This is **beta** software: a personal project, not yet a stable release. See [`docs/releases/beta.md`](docs/releases/beta.md) for the full beta notice and disclaimer. Before publishing any score, open it, inspect the layout, export PDF/PNG, and compare the exported output against the editor view.

## License

MuseScore Engrave Improved follows MuseScore Studio's GPL-3.0-only licensing model. See [`LICENSE.txt`](LICENSE.txt).
