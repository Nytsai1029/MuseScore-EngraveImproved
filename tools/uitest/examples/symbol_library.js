// The library pane with symbols (Atelier skin): pictures of its groups, of a search and of a symbol put into the score.
//
//   tools/uitest/run.sh tools/uitest/examples/symbol_library.js path/to/score.msdz

const OUT_DIR = api.context.globalVal("out_dir")
const PANE = "NavigationLeftPanel"

function picture(name)
{
    api.autobot.sleep(500)
    api.autobot.saveScreenshots(OUT_DIR + "/" + name)
}

function control(panel, name)
{
    if (!api.navigation.triggerControl(PANE, panel, name)) {
        api.log.error("symbol_library: no control " + panel + "/" + name)
    }
    api.autobot.sleep(300)
}

function search(text)
{
    api.navigation.goToControl(PANE, "SymbolLibraryHeader", "SearchSymbols")
    api.keyboard.key("A", "Ctrl")
    api.keyboard.key("Backspace")
    api.keyboard.text(text)
    api.autobot.sleep(600)
}

var testCase = {
    name: "Symbols in the library pane",
    steps: [
        {name: "Wait for the score to open", func: function() {
            api.autobot.sleep(4000)
        }},
        {name: "Symbols", func: function() {
            picture("1-palettes")
            control("LibrarySwitch", "Library_symbols")
            picture("2-symbols")
        }},
        {name: "Nothing is selected", func: function() {
            control("SymbolLibrary", "builtin.sulPonticello")
            picture("3-nothing-selected")
        }},
        {name: "Put into the score", func: function() {
            // The first note
            api.dispatcher.dispatch("first-element")
            for (let i = 0; i < 4; ++i) {
                api.dispatcher.dispatch("next-element")
            }
            control("SymbolLibrary", "builtin.sulPonticello")
            control("SymbolLibrary", "builtin.snapPizzicato")
            picture("4-inserted")
        }},
        {name: "Search", func: function() {
            search("弓")
            picture("5-search-chinese")
            search("mallet")
            picture("6-search-english")
            search("qqqq")
            picture("7-nothing-found")
        }},
        {name: "Menu", func: function() {
            search("")
            control("SymbolLibraryHeader", "AddSymbol")
            picture("8-menu")
            api.navigation.escape()
        }}
    ]
}

function main()
{
    api.autobot.setInterval(200)
    api.autobot.runTestCase(testCase)
}
