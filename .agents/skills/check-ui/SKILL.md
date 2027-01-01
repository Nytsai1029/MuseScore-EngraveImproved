---
name: check-ui
description: Operate the installed app with a script, without a screen, and take screenshots of its windows. Use to check changes of QML, dialogs, panels, skins, or translations in the running app.
---

# Check the interface

Install the change (`ninja -C build.debug install`), then run a script on a copy of a score:

```bash
tools/uitest/run.sh tools/uitest/examples/screenshots.js score.msdz > /tmp/uitest.txt 2>&1; cat /tmp/uitest.txt
```

Redirect the output to a file. A pipe stays open until the timeout is over, even if the app has long ended.

The results are in `tmp/uitest/<script>/`: the PNG files, and `app.log`. Look at the pictures, and read the QML errors
which the command prints. Use a score in the current format: with an older file the app stops at the migration dialog.

The app runs in a profile of its own (`MUSE_APP_PROFILE`), so the settings and data of the user stay untouched.
Without a screen there are no shadows, glass, or other shader effects; `UITEST_GPU=1` runs on the real screen with
them.

## Environment

`UITEST_SKIN` (`atelier`, `default`, `dorico`), `UITEST_THEME` (`dark`, `light`), `UITEST_LANGUAGE` (`zh_CN`),
`UITEST_SCREEN_SIZE` (`1600x1000`), `UITEST_DPR` (2 for a Retina screen), `UITEST_TIMEOUT`, `UITEST_OUT`,
`UITEST_PROFILE`. The first value is the default; `tools/uitest/run.sh --help` explains them.

Check both themes, a narrow window, and the other skins if they share the component.

Runs can go in parallel if each has its own `UITEST_PROFILE`, `UITEST_OUT`, and copy of the score. Delete such a
profile afterwards: `defaults delete org.musescore.MuseScore4Development-<profile>`, and its folder in
`~/Library/Application Support/MuseScore/`.

## Write a script

Start from `tools/uitest/examples/screenshots.js`. Keep scripts for one task out of the repository, in `tmp/`.

- `api.dispatcher.dispatch("edit-style")` runs any action of the app.
- `api.navigation.triggerControl(section, panel, control)` and `goToControl` reach controls by their navigation names.
  They take the first control with that name, even a hidden one; in lists, move with the arrow keys.
- `api.keyboard.text("…")` and `api.keyboard.key("Return")` type. They don't reach QWidget dialogs.
- `api.autobot.saveScreenshots(dir)` saves every open window.

Things that look like bugs of the app but are not:

- A click on a button takes effect only after the script returns to the event loop, and so does typed text. Put the
  next action into a step of its own.
- `api.autobot.sleep` is cut short inside nested `async` functions. There, queue the function again until `Date.now()`
  has passed.
- In a question box the accented button has the focus, whatever default button the code passes.
