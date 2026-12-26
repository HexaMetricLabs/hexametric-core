import QtQuick 2.15

/**
* Line icon on a grid of 16 x 16, which stays sharp at every size
*/
Canvas {
  id: root

  property string name
  property color color: Theme.text

  readonly property var paths: ({
    "add-file": "M9.5 14.5h-6v-13h6l3 3v3.5M9.5 1.5v3h3M12 10v5M9.5 12.5h5",
    "check": "M3 8.5l3.5 3.5L13 4.5",
    "chevron": "M4.5 6.5L8 10l3.5-3.5",
    "copy": "M5.5 5.5h8v9h-8zM10.5 3.5v-2h-8v10h1",
    "cube": "M8 1.5l5.7 3.25v6.5L8 14.5l-5.7-3.25v-6.5zM2.3 4.75L8 8l5.7-3.25M8 8v6.5",
    "error": "M8 1.75L14.5 13.5h-13zM8 6v3.7M8 11.2v0.9",
    "file": "M3.5 1.5h6l3 3v10h-9zM9.5 1.5v3h3",
    "fit": "M1.5 5v-3.5h3.5M11 1.5h3.5v3.5M14.5 11v3.5h-3.5M5 14.5h-3.5v-3.5M5 5.5h6v5h-6z",
    "open": "M1.5 13v-10h4.5l1.5 2h6v2.5M1.5 13l2.2-5.5h11.3l-2.2 5.5z",
    "result": "M3.5 1.5h9v13h-9zM5.5 4h5v2.5h-5zM5.5 9.25h1M7.5 9.25h1M9.5 9.25h1M5.5 11.75h1M7.5 11.75h1M9.5 11.75h1"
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
    ctx.scale(width / 16, height / 16)
    ctx.strokeStyle = color
    // Large icons keep thin lines
    ctx.lineWidth = 1.2 * Math.min(1, 24 / width)
    ctx.lineJoin = "round"
    ctx.lineCap = "round"
    ctx.path = paths[name]
    ctx.stroke()
  }
}
