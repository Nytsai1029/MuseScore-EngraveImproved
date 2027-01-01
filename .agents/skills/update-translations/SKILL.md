---
name: update-translations
description: Mark, extract, and translate user-facing strings (musescore_en.ts and musescore_zh_CN.ts). Use after adding, changing, or removing any string in C++, QML, or .ui files, and before committing such a change.
---

# Update the translations

The maintainer runs the app in Simplified Chinese. A string without a zh_CN translation shows up in English there.

## 1. Mark the string

- QML: `qsTrc("context", "…")`.
- C++: `mtrc`, `qtrc`, or `trc("context", "…")`, or `TranslatableString`.
- Qt Designer `.ui` files: nothing to do.
- `lupdate` can't see a literal that is only translated where it is used, as in `qtrc(ctx, keyReturnedFromCpp)`. Mark
  it where it is defined with `QT_TRANSLATE_NOOP("context", "…")`, with the same context as where it is used.
  Examples: `src/framework/global/utils.cpp`, `src/fontdesign/internal/fontdesigntypes.cpp`.

## 2. Extract

```bash
bash tools/translations/run_lupdate.sh
```

It needs Qt's `lupdate` on `PATH` and rewrites `share/locale/musescore_en.ts`. Ignore its parser warnings about `.mm`
and `.js` files, fluidsynth, and `api/v1`. Fix every error of the postprocessing step:

- straight quotes `'` `"`: write `‘’` `“”`, or `′` `″` for units
- `...`: write `…`
- spaces at the start or end, and double spaces

Only `editstyle.ui` and `symnames.cpp` are exempt.

If other sessions have uncommitted strings in the checkout, `lupdate` picks them up too. Look at the diff of
`musescore_en.ts` and keep only your own strings, or run it in a worktree that has only your changes.

## 3. Translate to zh_CN

In `share/locale/musescore_zh_CN.ts`, for each string you added or changed:

- If the message is there as `type="unfinished"`, fill it in and remove that attribute.
- Otherwise copy its `<message>` block from `musescore_en.ts` into the same `<context>`, with a finished
  `<translation>`.

Touch nothing else in that file, and don't run `lupdate` on it. Use the terms the file already has:

| English | Chinese |
| --- | --- |
| sp (staff space) | 谱间 |
| padding | 内距 |
| tie | 延音线 |
| lyrics dash | 短横线 |
| extension line | 延长线 |
| fret number | 品格号 |
| letter spacing | 字间距 |
| Reset “…” value | 重置“…”值 |

A message without a `<location>` in `musescore_en.ts` is no longer used. Don't translate it.

## 4. Check

```bash
ninja -C build.debug translations   # builds the .qm files
ninja -C build.debug install        # puts them into the app, which reads them at startup
```

Commit `musescore_en.ts` and `musescore_zh_CN.ts` together with the code. All other `.ts` files are those of MuseScore
Studio: leave them alone.
