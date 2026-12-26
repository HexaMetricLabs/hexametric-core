import QtQuick 2.15
import QtQuick.Controls 2.15

/**
* Drawing of an extruded part, seen from the front, right and above
*/
Item {
  id: root

  // Closed loops of {x, y} in meters. Holes are loops inside of another loop.
  property var outline: []
  property real length
  // Shown instead of the drawing if there is no outline
  property string message
  readonly property bool valid: outline !== undefined && outline.length > 0

  onOutlineChanged: canvas.requestPaint()
  onLengthChanged: canvas.requestPaint()

  function bounds() {
    var box = {left: Infinity, right: -Infinity, bottom: Infinity, top: -Infinity}
    outline.forEach(function (loop) {
      loop.forEach(function (point) {
        box.left = Math.min(box.left, point.x)
        box.right = Math.max(box.right, point.x)
        box.bottom = Math.min(box.bottom, point.y)
        box.top = Math.max(box.top, point.y)
      })
    })
    return box
  }

  // Very long or very short parts are drawn less extreme to stay readable
  readonly property real trueRatio: {
    if (!valid) {
      return 1
    }
    var box = bounds()
    return length / Math.max(box.right - box.left, box.top - box.bottom)
  }
  readonly property real ratio: Math.max(0.1, Math.min(4, trueRatio))

  Canvas {
    id: canvas
    anchors.fill: parent
    anchors.margins: 40
    visible: root.valid

    onPaint: {
      var ctx = getContext("2d")
      ctx.reset()
      if (!root.valid) {
        return
      }
      var box = root.bounds()
      var partWidth = box.right - box.left
      var partHeight = box.top - box.bottom

      // The length goes up and to the right, foreshortened by half
      var depth = root.ratio * Math.max(partWidth, partHeight) * 0.5
      var depthX = depth * 0.8
      var depthY = depth * 0.6
      var scale = Math.min(width / (partWidth + depthX), height / (partHeight + depthY))
      depthX *= scale
      depthY *= scale
      var left = (width - partWidth * scale - depthX) / 2 - box.left * scale
      var base = (height + partHeight * scale + depthY) / 2 + box.bottom * scale

      var loops = root.outline.map(function (loop) {
        return loop.map(function (point) {
          return {x: left + point.x * scale, y: base - point.y * scale}
        })
      })
      function trace(points) {
        ctx.moveTo(points[0].x, points[0].y)
        for (var i = 1; i < points.length; ++i) {
          ctx.lineTo(points[i].x, points[i].y)
        }
        ctx.closePath()
      }

      // Sides that face the viewer. Slices from back to front keep nearer
      // sides on top, also inside of holes and corners.
      var sides = []
      loops.forEach(function (points, index) {
        for (var i = 0; i < points.length; ++i) {
          var a = points[i]
          var b = points[(i + 1) % points.length]
          var size = Math.hypot(b.x - a.x, b.y - a.y)
          if (size === 0) {
            continue
          }
          // Outward normal, holes are found by testing a point next to the edge
          var normal = {x: (a.y - b.y) / size, y: (b.x - a.x) / size}
          if (root.isInside(loops, (a.x + b.x) / 2 + normal.x * 0.01,
                            (a.y + b.y) / 2 + normal.y * 0.01)) {
            normal = {x: -normal.x, y: -normal.y}
          }
          if (normal.x * depthX - normal.y * depthY > 0) {
            // Light comes from above
            var light = 0.42 + 0.22 * -normal.y + 0.06 * normal.x
            sides.push({a: a, b: b, color: Qt.hsla(0.58, 0.18, light, 1)})
          }
        }
      })
      var slices = Math.max(1, Math.min(40, Math.ceil(Math.hypot(depthX, depthY) / 6)))
      for (var slice = slices; slice > 0; --slice) {
        var far = slice / slices
        var near = (slice - 1) / slices
        sides.forEach(function (side) {
          ctx.fillStyle = side.color
          ctx.strokeStyle = side.color
          ctx.beginPath()
          trace([
            {x: side.a.x + depthX * near, y: side.a.y - depthY * near},
            {x: side.b.x + depthX * near, y: side.b.y - depthY * near},
            {x: side.b.x + depthX * far, y: side.b.y - depthY * far},
            {x: side.a.x + depthX * far, y: side.a.y - depthY * far}
          ])
          ctx.fill()
          ctx.stroke()
        })
      }

      // Cross-section at the front
      ctx.fillStyle = "#B9C9D9"
      ctx.strokeStyle = "#E8ECF0"
      ctx.fillRule = Qt.OddEvenFill
      ctx.beginPath()
      loops.forEach(trace)
      ctx.fill()
      ctx.stroke()
    }
  }

  function isInside(loops, x, y) {
    var inside = false
    loops.forEach(function (points) {
      for (var i = 0, j = points.length - 1; i < points.length; j = i++) {
        var a = points[i]
        var b = points[j]
        if ((a.y > y) !== (b.y > y)
            && x < (b.x - a.x) * (y - a.y) / (b.y - a.y) + a.x) {
          inside = !inside
        }
      }
    })
    return inside
  }

  Label {
    anchors.horizontalCenter: parent.horizontalCenter
    anchors.bottom: parent.bottom
    anchors.bottomMargin: 8
    visible: root.valid && root.ratio !== root.trueRatio
    text: "Length not to scale"
    color: "#A9B4C0"
  }

  Label {
    anchors.centerIn: parent
    visible: !root.valid
    text: root.message
    horizontalAlignment: Text.AlignHCenter
    lineHeight: 1.3
    color: "#A9B4C0"
  }
}
