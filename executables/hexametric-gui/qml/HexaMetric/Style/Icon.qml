import QtQuick 2.15

/**
* Line icon in the style of Material Symbols, on a grid of 24 x 24. It stays
* sharp at every size.
*/
Canvas {
  id: root

  property string name
  property color color: Theme.text

  readonly property string cube: "M12 3.5l7.5 4.25v8.5L12 20.5l-7.5-4.25v-8.5z"
  readonly property string circle: "M12 3.5a8.5 8.5 0 1 0 .01 0z"

  readonly property var paths: ({
    "check": "M5 12.5l4.5 4.5L19 7.5",
    "check-circle": circle + "M8 12.2l2.8 2.8L16 9.6",
    "chevron": "M7 10l5 5 5-5",
    "circle": circle,
    "close": "M6.5 6.5l11 11M17.5 6.5l-11 11",
    "copy": "M9 3.5h9a1 1 0 0 1 1 1v11a1 1 0 0 1-1 1H9a1 1 0 0 1-1-1v-11a1 1 0 0 1 1-1zM5 7.5v12a1 1 0 0 0 1 1h9.5",
    "cube": cube + "M4.5 7.75L12 12l7.5-4.25M12 12v8.5",
    "error": circle + "M12 7.5v5.3M12 16v.3",
    "export": "M12 15.5v-11M8 8.3l4-4 4 4M4.5 14.5v4a1 1 0 0 0 1 1h13a1 1 0 0 0 1-1v-4",
    "file": "M13 3.5H6.5a1 1 0 0 0-1 1v15a1 1 0 0 0 1 1h11a1 1 0 0 0 1-1V9zM13 3.5V9h5.5",
    "fit": "M4 8.5V5a1 1 0 0 1 1-1h3.5M15.5 4H19a1 1 0 0 1 1 1v3.5M20 15.5V19a1 1 0 0 1-1 1h-3.5M8.5 20H5a1 1 0 0 1-1-1v-3.5M8.5 9h7v6h-7z",
    "grid": "M8 6h8l4.5 12h-17zM5.8 12h12.4M12 6v12",
    "home": "M5 10.5l7-6 7 6V19a.8.8 0 0 1-.8.8h-3.7v-5.5h-5v5.5H5.8A.8.8 0 0 1 5 19z",
    "hourglass": "M7 3.5h10M7 20.5h10M8 3.5v3.2c0 2 4 3.3 4 5.3s-4 3.3-4 5.3v3.2M16 3.5v3.2c0 2-4 3.3-4 5.3s4 3.3 4 5.3v3.2",
    "import": "M12 4.5v10.5M8 11.2l4 4 4-4M4.5 15v3.5a1 1 0 0 0 1 1h13a1 1 0 0 0 1-1V15",
    "layers": "M12 4l8.5 4.5L12 13 3.5 8.5zM3.5 12.3L12 16.8l8.5-4.5M3.5 16l8.5 4.5L20.5 16",
    "more": "M12 4.8a.6.6 0 1 0 .01 0zM12 11.4a.6.6 0 1 0 .01 0zM12 18a.6.6 0 1 0 .01 0z",
    "new": "M13 3.5H6.5a1 1 0 0 0-1 1v15a1 1 0 0 0 1 1h11a1 1 0 0 0 1-1V9zM13 3.5V9h5.5M12 11.8v5.4M9.3 14.5h5.4",
    "orthographic": "M4.5 4.5h15v15h-15zM4.5 12h15M12 4.5v15",
    "perspective": "M4.5 7.5l15-4v17l-15-4zM4.5 12h15M11 5.8v12.4",
    "result": "M6.5 3.5h11a1 1 0 0 1 1 1v15a1 1 0 0 1-1 1h-11a1 1 0 0 1-1-1v-15a1 1 0 0 1 1-1zM8.5 7h7v3h-7zM8.7 13.5h.1M12 13.5h.1M15.3 13.5h.1M8.7 17h.1M12 17h.1M15.3 17h.1",
    "search": "M10.5 4.5a6 6 0 1 0 .01 0zM15 15l4.8 4.8",
    "settings": "M4 7h8.5M17.5 7H20M4 17h2.5M11.5 17H20M15 4.7a2.3 2.3 0 1 0 .01 0zM9 14.7a2.3 2.3 0 1 0 .01 0z",
    "shaded": "",
    "shaded-edges": cube + "M4.5 7.75L12 12l7.5-4.25M12 12v8.5",
    "window-close": "M5 5l14 14M19 5l-14 14",
    "window-maximize": "M5 5h14v14H5z",
    "window-minimize": "M5 12h14",
    "window-restore": "M5 8.5h10.5V19H5zM8.5 8.5V5H19v10.5h-3.5",
    "wireframe": cube + "M4.5 7.75L19.5 16.25M19.5 7.75L4.5 16.25M12 3.5v17",
    // Cross-sections
    "shape-angle": "M6 4.5h3.5V16h10v3.5H6z",
    "shape-beam": "M5 4.5h14v3.2h-5.2v8.6H19v3.2H5v-3.2h5.2V7.7H5z",
    "shape-channel": "M6 4.5h12.5v3.4H9.6v8.2h8.9v3.4H6z",
    "shape-cylinder": circle,
    "shape-ellipse": "M12 6.8a8.5 5.2 0 1 0 .01 0z",
    "shape-flat-bar": "M3.5 9h17v6h-17z",
    "shape-hexagon-bar": "M7.5 4.2h9L21 12l-4.5 7.8h-9L3 12z",
    "shape-octagon-bar": "M8.5 3.8h7l4.7 4.7v7l-4.7 4.7h-7l-4.7-4.7v-7z",
    "shape-pipe": circle + "M12 7.2a4.8 4.8 0 1 1-.01 0z",
    "shape-rectangular-tube": "M3.5 6.5h17v11h-17zM6.7 9.7v4.6h10.6V9.7z",
    "shape-sheet": "M3 10.6h18v2.8H3z",
    "shape-square-bar": "M5 5h14v14H5z",
    "shape-square-tube": "M4.5 4.5h15v15h-15zM8 8v8h8V8z",
    "shape-t-bar": "M4.5 4.5h15v3.6h-5.7v11.4h-3.6V8.1H4.5z",
    "shape-stl-file": cube + "M4.5 7.75L12 12l7.5-4.25M12 12v8.5",
    "shape-dxf-file": "M13 3.5H6.5a1 1 0 0 0-1 1v15a1 1 0 0 0 1 1h11a1 1 0 0 0 1-1V9zM13 3.5V9h5.5M8.8 16.5l2.4-4 2 2.4 2-3"
  })

  // Areas with their opacity
  readonly property var fills: ({
    "shaded": [["M12 3.5l7.5 4.25L12 12 4.5 7.75z", 0.95], ["M4.5 7.75L12 12v8.5l-7.5-4.25z", 0.7],
               ["M19.5 7.75v8.5L12 20.5V12z", 0.45]],
    "shaded-edges": [[cube, 0.3]]
  })

  width: Theme.iconSize
  height: width

  onNameChanged: requestPaint()
  onColorChanged: requestPaint()

  onPaint: {
    var ctx = getContext("2d")
    ctx.reset()
    if (!name) {
      return
    }
    var section = name.indexOf("shape-") === 0
    // Shapes that were added later have no icon of their own
    var path = paths[name] === undefined ? paths["cube"] : paths[name]
    var areas = fills[name] || (section && name.indexOf("-file") < 0 ? [[path, 0.22]] : [])
    ctx.scale(width / 24, height / 24)
    ctx.fillStyle = color
    areas.forEach(function (area) {
      ctx.globalAlpha = area[1]
      ctx.path = area[0]
      ctx.fill()
    })
    ctx.globalAlpha = 1
    if (!path) {
      return
    }
    ctx.strokeStyle = color
    // Large icons keep thin lines
    ctx.lineWidth = 1.7 * Math.min(1, 26 / width)
    ctx.lineJoin = "round"
    ctx.lineCap = "round"
    ctx.path = path
    ctx.stroke()
  }
}
