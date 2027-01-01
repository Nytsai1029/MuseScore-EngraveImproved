# Engraving module

The score model and the layout. It runs without a user interface, and most work of the fork lands here.

## Map

- `dom/`: the score as objects, Score → Page → System → Measure → Segment → Chord/Rest → Note, all based on
  `EngravingItem`. Cast with `item->isType()` / `toType()`, not `dynamic_cast`. What the layout computes is kept in
  the `LayoutData` of each element, apart from the algorithms.
- `rendering/score/`: layout and painting. `ScoreRenderer::layoutScore()` is the entry, `TLayout::layoutItem()`
  dispatches by type, and each element has its own file (`ChordLayout`, `BeamLayout`, `SlurTieLayout`,
  `HorizontalSpacing`, …).
- `style/`: `styledef.h` lists the style keys (`Sid`), `styledef.cpp` their names and defaults.
- `rw/`: the file format. `write/` and `read460/` are the current version; `rwregister.cpp` picks the reader.
- `officialexport/`: export to the `.mscz` of official MuseScore Studio.
- `symbols/`: custom symbols.
- `types/` enums and types, `infrastructure/` SMuFL and fonts, `compat/` adapters for old formats.

## Rules

- **Existing scores keep their layout.** Put a change that would move things in saved scores behind a new style option
  that is off by default, and ask first if that doesn't fit.
- **A new style option** needs a `Sid` in `styledef.h`, its definition at the same position in `styledef.cpp`, and a
  place in the interface (`src/notation/AGENTS.md`). A key that only the fork has must default to the behavior of
  official MuseScore: `officialexport/` relies on that and leaves such keys out.
- **Opening a saved score gives the same layout as before it was closed.** Layout code must not read what an earlier
  layout left behind, such as the x of a segment in the next measure: after opening, nothing is there yet. Cover each
  new cause with a `reopenedBarsMatch…` test in `tests/layoutconsistency_tests.cpp`.
- **Storage changes** also concern the older readers. `read114` to `read400` share code, so a change in one can affect
  the others; `read410` is a separate copy for versions 410 to 459. See `rw/README.h`.
- The SMuFL symbols in `types/symid_p.h` and `types/symnames.cpp` are generated with `tools/fonttools/smufl2sym.sh`
  and copied in. Don't edit them by hand.

## Tests

`engraving_tests`, in `tests/` with the scores in the `*_data/` folders next to the sources. Name a fixture
`Engraving_<Behavior>Tests`. Many reference tests are known to fail: use the `run-tests` skill to tell them from new
ones.

Visual comparison of whole scores: `vtest/`. Its scores are also good material for comparing exports (`check-export`).
