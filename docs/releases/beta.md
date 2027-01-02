# MuseScore Engrave Improved Beta

MuseScore Engrave Improved is a fork of MuseScore Studio 4.6.5, now in **beta**, for arrangers, copyists, and engravers who need finer control over spacing, lines, beams, ties, slurs, ledger lines, music fonts, and predictable PDF/image output.

## Beta Disclaimer

This is a personal project and **not** yet a stable release. It is developed and primarily tested on macOS; Windows and Linux builds receive less attention and may have rough edges.

- Features, UI, and `.msdz` file details may change without notice.
- Expect occasional crashes, layout regressions, incomplete translations, and round-trip edge cases.
- Always keep backups of important scores and font files. Do not keep your only copy in a beta build.
- `.msdz` files carry fork-specific engraving data and layout fingerprints. Do not assume they open losslessly in stock MuseScore Studio, or that future versions of this fork will read today's files unchanged.
- Before publishing or sharing a score, open it, inspect the layout, export PDF/PNG, and compare the exported result against the editor view.

## Current Beta Focus

- **Engraving & spacing controls:** density-adaptive spacing (Japanese engraving style), equal spacing for equal note values, accidental and ledger-line spacing, automatic ledger-line shortening/avoidance and individual ledger-line hiding, custom beam positioning and slant rules, position-based stem lengths, three-anchor tie span curves and endpoint tuning, free slur/tie control-point editing, broken/shaped ottava lines, automatic SMuFL precomposed combined dynamics (`mf`, `pp`, etc.), barline masking for text/lines, slanted hairpins and text, and alignment guides.
- **Custom symbols:** symbol editor and library, entry by name with Shift+P, custom noteheads, boxes, technique lines, and duration brackets, and a performance notes page.
- **Atelier workspace & Engraving Options:** Atelier interface (Input / Engrave / Preview modes), the default of new installations, alongside Default and Dorico skins; note spacing tool; safe Engrave mode with keyboard nudging, ledger guides, system print preview, and layout drift indicators; searchable Engraving Options dialog with live preview, change highlights, and draggable preview handles.
- **Built-in SMuFL Font Designer:** inspect and edit SMuFL music font glyphs and metadata, and export OTF fonts with automatic OpenType GSUB `liga` ligatures.
- **File format & export:** `.msdz` fork format with layout fingerprinting, export to official MuseScore Studio `.mscz` with explicit layout values, PDF text vectorization, PDF creator presets, fallback italic/bold-italic PDF fix, and tile-rendered score canvas.
- **Offline-first workflow:** upstream cloud and online features that do not apply to this fork have been removed. The app only asks GitHub for newer releases, at startup and on request.

## Example Score

See [examples/](../../examples/) for a sample `.msdz` score and its reference PNG exported from the app.

## Feedback

Please report reproducible issues with a small score or font file, the expected result, the actual result, your platform, and the export format involved (PDF, PNG, MusicXML, OTF, etc.).

Licensed under GPL-3.0-only, same as upstream MuseScore Studio. See [LICENSE.txt](../../LICENSE.txt).
