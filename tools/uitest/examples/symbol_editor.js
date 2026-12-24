// The symbol editor (Atelier skin): makes a symbol, a line, a notehead and a shape, and takes pictures of each.
//
//   tools/uitest/run.sh tools/uitest/examples/symbol_editor.js path/to/score.msdz

const OUT_DIR = api.context.globalVal("out_dir")
const PANE = "NavigationLeftPanel"
const DIALOG = "SymbolEditorDialog"

function picture(name)
{
    api.autobot.sleep(500)
    api.autobot.saveScreenshots(OUT_DIR + "/" + name)
}

function control(section, panel, name)
{
    if (!api.navigation.triggerControl(section, panel, name)) {
        api.log.error("symbol_editor: no control " + panel + "/" + name)
    }
    api.autobot.sleep(300)
}

function tool(name)
{
    control(DIALOG, "SymbolTools", name)
}

function addGlyph(searchText)
{
    tool("glyph")
    api.keyboard.text(searchText)
    api.autobot.sleep(400)
    api.keyboard.key("Return")
    api.autobot.sleep(300)
}

// Opens the editor with a row of the menu "New symbol"
function openEditor(menuRow)
{
    control(PANE, "LibrarySwitch", "Library_symbols")
    control(PANE, "SymbolLibraryHeader", "AddSymbol")
    for (let i = 0; i < menuRow; ++i) {
        api.navigation.down()
    }
    api.navigation.trigger()
    api.autobot.sleep(1500)
}

function save()
{
    control(DIALOG, "DialogButtons", "save")
    api.autobot.sleep(700)
}

var testCase = {
    name: "Symbol editor",
    steps: [
        {name: "Wait for the score to open", func: function() {
            api.autobot.sleep(4000)
        }},
        {name: "Symbol", func: function() {
            openEditor(0)
            picture("1-new")
            tool("glyph")
            picture("2-glyphs")
            api.keyboard.text("snap")
            api.autobot.sleep(400)
            api.keyboard.key("Return")
            addGlyph("下弓")
            picture("3-two-glyphs")
            api.keyboard.key("Right", "Shift")
            api.keyboard.key("Up", "Shift")
            picture("4-moved")
            tool("undo")
            save()
        }},
        {name: "Line", func: function() {
            openEditor(1)
            picture("5-line")
            save()
        }},
        {name: "Notehead", func: function() {
            openEditor(2)
            addGlyph("diamond")
            picture("6-notehead")
            save()
        }},
        {name: "Shape", func: function() {
            openEditor(3)
            picture("7-box")
            control(DIALOG, "SymbolSettings", "shape.type_1")
            picture("8-contour")
            save()
        }},
        {name: "My symbols", func: function() {
            picture("9-my-symbols")
        }}
    ]
}

function main()
{
    api.autobot.setInterval(200)
    api.autobot.runTestCase(testCase)
}
