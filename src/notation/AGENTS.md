# Notation module

Editing, commands, and the interface around the score, on top of `src/engraving`.

## Map

- `i*.h` at the top: the interfaces that other modules may use.
- `internal/`: their implementation. Edits go through `NotationInteraction`; `NotationActionController` connects
  actions to them, and `NotationUiActions` declares the actions.
- `view/`: models and painted items for QML. `view/widgets/` has the older QWidget dialogs, such as Format → Style.
- `qml/MuseScore/NotationScene/`: the QML. New files go into `notationscene.qrc`.

## Engraving Options

The searchable style dialog with live previews.

- Pages: `qml/MuseScore/NotationScene/internal/EngravingOptions/pages/`. An option names its style key with `sid`, and
  each style key is on one page only.
- Previews: `view/engravingoptions/`. `previewmusic.cpp` describes the music, and `musicStyle` sets the style values
  which make the effect of the option visible.
- `Notation_EngravingOptionsPagesTests` and `Notation_EngravingPreviewTests` check every option, for instance that its
  preview changes with it. Run them after any change to a page.

## Atelier interface

Atelier is one of three skins, next to Default and Dorico.

- Build its views as new QML. Reuse existing code for what things do (models, actions, the score view), not for how
  they are arranged or drawn. Leave the other two skins as they are.
- Take controls, dialog frames, and glass surfaces from `src/commonscene/qml/MuseScore/Atelier/` (`At*.qml`), and
  sizes and colors from `AtStyle.qml`.
- The window itself (toolbars, strips, panes, Home) is in `src/appshell/qml/Atelier/`.

Check interface changes with the `check-ui` skill, and strings with `update-translations`.
