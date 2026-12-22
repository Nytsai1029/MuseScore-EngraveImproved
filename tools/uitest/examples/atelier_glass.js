// Takes pictures of the Liquid Glass of the Atelier skin where it is hard to get right: over white paper,
// over dense notes and over the empty canvas, with a menu, the mixer, and in each mode.
//
//   UITEST_GPU=1 UITEST_THEME=light tools/uitest/run.sh tools/uitest/examples/atelier_glass.js path/to/score.msdz
//
// The glass is only drawn in the GPU mode.

const OUT_DIR = api.context.globalVal("out_dir")

function shoot(name)
{
    api.autobot.sleep(700)
    api.autobot.saveScreenshots(OUT_DIR + "/" + name)
}

function click(section, panel, control)
{
    if (!api.navigation.triggerControl(section, panel, control)) {
        api.log.error("atelier_glass: no control " + section + "/" + panel + "/" + control)
    }
}

var testCase = {
    name: "The Liquid Glass of the Atelier skin",
    steps: [
        {name: "Wait for the score to open", func: function() {
            api.autobot.sleep(4000)
            api.autobot.showMainWindowOnFront()
        }},
        {name: "Whole page: canvas behind the panes", func: function() {
            api.dispatcher.dispatch("zoom-whole-page")
            shoot("1-canvas")
        }},
        {name: "Large notes: paper behind everything", func: function() {
            api.dispatcher.dispatch("zoom100")
            shoot("2-paper")
        }},
        {name: "Menu", func: function() {
            click("NotationStatusBar", "NotationStatusBar", "Zoom")
            shoot("3-menu")
            api.navigation.escape()
            api.autobot.sleep(400)
        }},
        {name: "Engrave", func: function() {
            click("TopTool", "MainToolBar", "Segment_musescore://engrave")
            shoot("4-engrave")
            click("TopTool", "MainToolBar", "Segment_musescore://notation")
            api.autobot.sleep(500)
        }},
        {name: "Mixer", func: function() {
            click("TopTool", "MainToolBar", "Mixer")
            shoot("5-mixer")
            click("TopTool", "MainToolBar", "Mixer")
            api.autobot.sleep(500)
        }},
        {name: "Preview", func: function() {
            click("TopTool", "MainToolBar", "Segment_musescore://publish")
            api.autobot.sleep(800)
            shoot("6-preview")
        }}
    ]
}

function main()
{
    api.autobot.setInterval(200)
    api.autobot.runTestCase(testCase)
}
