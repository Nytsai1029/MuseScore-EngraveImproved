---
name: run-tests
description: Build and run the unit test suites of this repository, tell new failures from the known ones, and update reference files. Use after a C++ change, when a test fails, or when adding a regression test.
---

# Run the unit tests

Suites are registered in `build.debug` but not built by default, so build one by name. The script does it, runs the
suite in parallel from a scratch folder, and lists only the failures that are not known yet:

```bash
.agents/skills/run-tests/scripts/run_suite.sh engraving_tests
.agents/skills/run-tests/scripts/run_suite.sh engraving_tests --filter 'Engraving_BeamTests.*'
```

It ends with 0 if there is no new failure. Don't run a test program from the repository root: the tests write the
scores they compare into the current folder.

## Targets

Most are `<module>_tests`: `engraving_tests`, `notation_tests`, `appshell_tests`, `inspector_tests`,
`fontdesign_tests`, `symbols_tests`, `converter_tests`, `braille_tests`. The others:

- `project_test` (no `s`). `playback_test` has no tests yet.
- importers: `iex_<format>_tests`, for `bb`, `bww`, `capella`, `guitarpro`, `mei`, `midi`, `musicxml`, `tabledit`
- framework: `muse_<module>_tests`, but `muse_mpe_test`, `muse_network_test`, `muse_audioplugins_test`

`ninja -C build.debug unit_tests && ctest --test-dir build.debug` builds and runs everything, which takes long.

Which to run: the suite of the module you changed. After a change in `src/engraving`, also `notation_tests`, and the
importers if it changes what is written to a file, because they compare written scores too.

## Known failures

Some tests fail on `main`, 237 of them in `engraving_tests`, mostly because their reference files are out of date.
Their names are in `known-failures/<target>.txt`, recorded on 2027-01-01. Compare names, not counts.

- A known failure can hide a new one: the test fails either way. If your change concerns what it covers, compare the
  score it writes with the one written by the old code.
- In a new worktree, seven `MidiRendererBend_Tests.*` fail as well.
- To be certain, record the failures before you edit: run the script, keep `failed.txt` from the results folder, and
  pass it with `--compare` afterwards.
- When a known failure gets fixed, remove its name from the list in the same commit.

## Add a test

- Tests are in `src/<module>/tests/`, with their scores in `*_data/` folders next to them. Name the fixture
  `<Module>_<Behavior>Tests`.
- Check that the test fails without your change.
- A `<Style>` block in an `.mscx` is not read. Set the style in the test.

## Update reference files

Apply the difference that the failed comparison printed in the log, with `patch`. Don't copy the written file over the
reference: several tests use the same file name for different references. Run the suite again afterwards, because some
references are the input of other tests.
