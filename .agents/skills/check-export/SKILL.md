---
name: check-export
description: Export scores to PDF, PNG, or SVG with the installed app, without a screen, and compare the pictures before and after a change. Use to check changes of layout, rendering, import, or export.
---

# Check an export

Run the installed app (`ninja -C build.debug install` first), and write everything to a scratch folder outside the
repository:

```bash
env HOME=/private/tmp/musescore-home QT_QPA_PLATFORM=offscreen \
  build.install/mscore.app/Contents/MacOS/mscore -f -o /tmp/out.pdf input.msdz
```

**Never pass `-F` or `-R`.** They wipe the real preferences, which another `HOME` does not protect. Then look for
`ASSERT FAILED` in the log: the app carries on after a failed assertion.

## Options

| Option | Effect |
| --- | --- |
| `-o out.png`, `-o out.svg` | One file per page: `out-1.png`, `out-2.png`, … |
| `-o out.msdz` | Saves the score again, with a new layout fingerprint |
| `-r 300` | Resolution of the PNG |
| `-T 40` | Trims the PNG to the music, with a margin of 40 pixels |
| `-S style.mss` | Loads a style file. A `<Style>` block in a bare `.mscx` is not read |
| `-j job.json` | Several exports in one run: `[{"in": "a.mscz", "out": "a.png"}, …]` |

## Compare before and after

The same layout gives the same PNG, byte for byte, so `cmp` is a valid check.

1. Export with the app that is installed now, before you install the change. If the change is already built in,
   install the old code elsewhere with `cmake --install build.debug --prefix <scratch>/before` and run it from there.
   It takes about 320 MB: delete it when you are done. Do the same with the new code if the maintainer's app is
   running (`pgrep -fl MacOS/mscore`), instead of installing over it.
2. Build and install the change, and export again with the same options.
3. Run `cmp` on each pair, and look at every pair that differs.

`vtest/scores/` has about 800 small scores for this. Write one job file per process and run four processes at the same
time; all scores then take about 15 seconds at 200 DPI:

```bash
python3 - vtest/scores <scratch>/after <<'PY'
import json, pathlib, sys
scores, out = pathlib.Path(sys.argv[1]).resolve(), pathlib.Path(sys.argv[2]).resolve()
out.mkdir(parents=True, exist_ok=True)
files = sorted(f for f in scores.iterdir() if f.suffix in (".mscz", ".mscx"))
for i in range(4):
    jobs = [{"in": str(f), "out": str(out / f"{f.stem}{f.suffix[1:]}.png")} for f in files[i::4]]
    (out / f"job{i}.json").write_text(json.dumps(jobs))
PY
```

## Measure positions

In the SVG a notehead is `<path class="Note" transform="matrix(a,b,c,d,X,Y)">`, at X and Y. `StaffLines` and `BarLine`
are polylines, and accidentals are separate paths left of their note.

## Fonts

The app prefers music fonts installed on the system to those in `fonts/`, by name. Look for `Adding custom SMuFL font`
in the log before you conclude anything from the shape or the metadata of a glyph. Unit tests use the bundled fonts.
