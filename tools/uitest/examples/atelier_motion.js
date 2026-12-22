// Measures how smoothly the Atelier skin moves: zoom, mode switch, panes, menus and note input.
//
//   UITEST_GPU=1 tools/uitest/run.sh tools/uitest/examples/atelier_motion.js path/to/score.msdz
//
// It needs the GPU mode, and the window of the app must stay visible: a covered window is not drawn.
// The results are in <out_dir>/timing.csv: for each action, the time between two frames as the user sees it
// (median, 95th percentile, longest), how many frames came late, and how long the interface was blocked to
// prepare the frame (sync) and to draw it (render).

const OUT_DIR = api.context.globalVal("out_dir")
const CSV = OUT_DIR + "/timing.csv"
const REPEATS = 2

function dispatch(code)
{
    api.dispatcher.dispatch(code)
}

function click(section, panel, control)
{
    if (!api.navigation.triggerControl(section, panel, control)) {
        api.log.error("atelier_motion: no control " + section + "/" + panel + "/" + control)
    }
}

function toolBar(control)
{
    click("TopTool", "MainToolBar", control)
}

function statusBar(control)
{
    click("NotationStatusBar", "NotationStatusBar", control)
}

// Records while the actions run, each followed by the time in which its motion can be seen
function measure(name, pauseMsec, actions)
{
    api.autobot.startFrameTiming()

    // The times are counted from the first frame on, so it has to be there before the first action,
    // or the stall which the action makes would not be seen
    api.autobot.sleep(40)

    for (let i = 0; i < actions.length; ++i) {
        actions[i]()
        api.autobot.sleep(pauseMsec)
    }
    api.autobot.stopFrameTiming(name, CSV)
    api.autobot.sleep(250)
}

function repeat(count, func)
{
    let result = []
    for (let i = 0; i < count; ++i) {
        result.push(func)
    }
    return result
}

function measureAll()
{
    const zoomIn = function() { statusBar("ZoomIn") }
    const zoomOut = function() { statusBar("ZoomOut") }

    measure("idle", 600, [function() {}])
    measure("zoom step", 500, [zoomIn, zoomOut])
    measure("zoom fast", 60, repeat(6, zoomIn).concat(repeat(6, zoomOut)))
    // The button closes the menu too. (Escape would also clear the selection in the score,
    // and the properties of what is selected take their own time)
    measure("zoom menu", 450, [function() { statusBar("Zoom") }, function() { statusBar("Zoom") }])

    measure("left pane", 500, [function() { toolBar("ToggleLeftPane") }, function() { toolBar("ToggleLeftPane") }])
    // By the action: two buttons of the toolbar have the same name, and one of them is hidden
    measure("right pane", 500, [function() { dispatch("inspector") }, function() { dispatch("inspector") }])
    measure("mixer", 500, [function() { toolBar("Mixer") }, function() { toolBar("Mixer") }])

    measure("mode switch", 600, [
        function() { toolBar("Segment_musescore://engrave") },
        function() { toolBar("Segment_musescore://notation") }
    ])

    dispatch("note-input")
    api.autobot.sleep(300)
    measure("zoom in note input", 60, repeat(6, zoomIn).concat(repeat(6, zoomOut)))
    dispatch("notation-escape")
    api.autobot.sleep(200)

    dispatch("notation-select-all")
    api.autobot.sleep(300)
    measure("zoom with selection", 60, repeat(6, zoomIn).concat(repeat(6, zoomOut)))
    dispatch("notation-escape")
    api.autobot.sleep(200)
}

var testCase = {
    name: "How smoothly the Atelier skin moves",
    steps: [
        {name: "Wait for the score to open", func: function() {
            api.autobot.sleep(4000)
            api.autobot.showMainWindowOnFront()
            api.autobot.sleep(500)
            dispatch("zoom-page-width")
            api.autobot.sleep(500)
            api.autobot.saveScreenshots(OUT_DIR + "/before")
        }},
        {name: "Measure", func: function() {
            for (let i = 0; i < REPEATS; ++i) {
                measureAll()
            }
        }},
        {name: "Picture", func: function() {
            api.autobot.saveScreenshots(OUT_DIR + "/after")
        }}
    ]
}

function main()
{
    api.autobot.setInterval(200)
    api.autobot.runTestCase(testCase)
}
