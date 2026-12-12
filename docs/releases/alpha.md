# MuseScore Engrave Improved Alpha

MuseScore Engrave Improved is an **alpha** fork of MuseScore Studio 4.6.5 for arrangers, copyists, and engravers who need finer control over spacing, lines, beams, ties, slurs, ledger lines, music fonts, and predictable PDF/image output.

## Alpha Disclaimer

This is a personal, unstable development build — **not** a production release. It is developed and primarily tested on macOS; Windows and Linux builds receive less attention and may have rough edges.

- Features, UI, and `.msdz` file details may change without notice.
- Expect occasional crashes, layout regressions, incomplete translations, and round-trip edge cases.
- Always keep backups of important scores and font files. Do not rely on an alpha build as your only copy.
- `.msdz` files carry fork-specific engraving data and layout fingerprints. Do not assume they open losslessly in stock MuseScore Studio, or that future versions of this fork will read today's files unchanged.
- Before publishing or sharing a score, open it, inspect the layout, export PDF/PNG, and compare the exported result against the editor view.

## Current Alpha Focus

- **Engraving & spacing controls:** density-adaptive spacing (Japanese engraving style), equal spacing for equal note values, accidental and ledger-line spacing, automatic ledger-line shortening/avoidance and individual ledger-line hiding, custom beam positioning and slant rules, position-based stem lengths, three-anchor tie span curves and endpoint tuning, free slur/tie control-point editing, broken/shaped ottava lines, automatic SMuFL precomposed combined dynamics (`mf`, `pp`, etc.), barline masking for text/lines, slanted hairpins and text, and alignment guides.
- **Atelier workspace & Engraving Options:** opt-in Atelier interface (Input / Engrave / Preview modes) alongside Default and Dorico skins; safe Engrave mode with keyboard nudging, ledger guides, system print preview, and layout drift indicators; searchable Engraving Options dialog with live preview, change highlights, and draggable preview handles.
- **Built-in SMuFL Font Designer:** inspect and edit SMuFL music font glyphs and metadata, and export OTF fonts with automatic OpenType GSUB `liga` ligatures.
- **File format & export:** `.msdz` fork format with layout fingerprinting, export to official MuseScore Studio `.mscz` with explicit layout values, PDF text vectorization, PDF creator presets, fallback italic/bold-italic PDF fix, and tile-rendered score canvas.
- **Offline-first workflow:** upstream cloud and online features that do not apply to this fork have been removed.

## Example Score

See [examples/](../../examples/) for a sample `.msdz` score and its reference PNG exported from the current alpha build.

## Feedback

Please report reproducible issues with a small score or font file, the expected result, the actual result, your platform, and the export format involved (PDF, PNG, MusicXML, OTF, etc.).

Licensed under GPL-3.0-only, same as upstream MuseScore Studio. See [LICENSE.txt](../../LICENSE.txt).
