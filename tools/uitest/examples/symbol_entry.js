// The box to type symbols in (Shift+P, Atelier skin): pictures of the box while something is typed, and of the score after it.
//
//   tools/uitest/run.sh tools/uitest/examples/symbol_entry.js path/to/score.msdz

const OUT_DIR = api.context.globalVal("out_dir")

function picture(name)
{
    api.autobot.sleep(500)
    api.autobot.saveScreenshots(OUT_DIR + "/" + name)
}

function open()
{
    api.dispatcher.dispatch("symbol-entry")
    api.autobot.sleep(500)
}

function type(text)
{
    api.keyboard.key("A", "Ctrl")
    api.keyboard.key("Backspace")
    api.keyboard.text(text)
    api.autobot.sleep(600)
}

function press(key)
{
    api.keyboard.key(key)
    api.autobot.sleep(500)
}

var testCase = {
    name: "Entry of symbols by their names",
    steps: [
        {name: "Wait for the score to open", func: function() {
            api.autobot.sleep(4000)
        }},
        {name: "Nothing is selected", func: function() {
            open()
            type("pont")
            press("Return")
            picture("1-nothing-selected")
            press("Escape")
        }},
        {name: "One symbol", func: function() {
            // The first note
            api.dispatcher.dispatch("first-element")
            for (let i = 0; i < 4; ++i) {
                api.dispatcher.dispatch("next-element")
            }
            open()
            picture("2-empty")
            type("pon")
            picture("3-typing")
            press("Return")
            picture("4-inserted")
        }},
        {name: "Return on the symbol opens the box again", func: function() {
            press("Return")
            picture("5-reopened")
            type("近指板")
            picture("6-chinese")
            press("Return")
            picture("7-replaced")
        }},
        {name: "Other things that can be typed", func: function() {
            open()
            type("pont -> tasto -> ord")
            picture("8-chain")
            type("box -> 3")
            picture("9-box")
            type("snare drum effect")
            picture("10-glyph")
            type("p")
            api.navigation.down()
            api.navigation.down()
            picture("11-second-choice")
            type("qqqq")
            press("Return")
            picture("12-unknown")
            press("Escape")
            picture("13-closed")
        }}
    ]
}

function main()
{
    api.autobot.setInterval(200)
    api.autobot.runTestCase(testCase)
}
