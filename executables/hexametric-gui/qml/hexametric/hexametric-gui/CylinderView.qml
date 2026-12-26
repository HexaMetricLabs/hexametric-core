import QtQuick 2.15
import QtQuick.Controls 2.15

/**
* Labelled drawing of a cylinder, in proportion to its dimensions
*/
Item {
  id: root

  property real radius
  property real length
  property string radiusText
  property string lengthText
  readonly property bool valid: isFinite(radius) && isFinite(length)
                                && radius > 0 && length > 0

  // Very long or very flat parts are drawn less extreme to stay readable
  readonly property real trueRatio: valid ? length / (2 * radius) : 1
  readonly property real ratio: Math.max(0.1, Math.min(8, trueRatio))
  readonly property real tilt: 0.14
  // Room for the length label to the right of the part
  readonly property real labelSpace: 120
  readonly property real drawWidth: Math.min(width - labelSpace - 24,
                                             (height - 130) / (ratio + 2 * tilt))
  readonly property real drawHeight: drawWidth * ratio
  readonly property real drawLeft: Math.min((width - drawWidth) / 2,
                                            width - labelSpace - drawWidth)

  onValidChanged: canvas.requestPaint()
  onDrawWidthChanged: canvas.requestPaint()
  onDrawHeightChanged: canvas.requestPaint()

  Canvas {
    id: canvas
    anchors.fill: parent
    visible: root.valid

    onPaint: {
      var ctx = getContext("2d")
      ctx.reset()
      if (!root.valid || root.drawWidth <= 0) {
        return
      }
      var w = root.drawWidth
      var h = root.drawHeight
      var ry = w * root.tilt
      var left = root.drawLeft
      var right = left + w
      var top = (height - h) / 2
      var bottom = top + h

      // Body
      var body = ctx.createLinearGradient(left, 0, right, 0)
      body.addColorStop(0, "#54687D")
      body.addColorStop(0.35, "#9DB2C7")
      body.addColorStop(1, "#43556A")
      ctx.fillStyle = body
      ctx.fillRect(left, top, w, h)
      ctx.beginPath()
      ctx.ellipse(left, bottom - ry, w, 2 * ry)
      ctx.fill()

      // Top face
      ctx.fillStyle = "#B9C9D9"
      ctx.beginPath()
      ctx.ellipse(left, top - ry, w, 2 * ry)
      ctx.fill()

      // Radius, from the center of the top face to its edge
      ctx.strokeStyle = "#1B1E23"
      ctx.lineWidth = 2
      ctx.beginPath()
      ctx.moveTo(left + w / 2, top)
      ctx.lineTo(right, top)
      ctx.stroke()

      // Length
      var x = right + 24
      ctx.strokeStyle = "#8FA3B8"
      ctx.lineWidth = 1
      ctx.beginPath()
      ctx.moveTo(x, top)
      ctx.lineTo(x, bottom)
      ctx.moveTo(x - 6, top)
      ctx.lineTo(x + 6, top)
      ctx.moveTo(x - 6, bottom)
      ctx.lineTo(x + 6, bottom)
      ctx.stroke()
    }
  }

  Label {
    visible: root.valid
    x: root.drawLeft + (root.drawWidth - width) / 2
    y: (root.height - root.drawHeight) / 2 - root.drawWidth * root.tilt - height - 8
    text: "Radius " + root.radiusText
  }

  Label {
    visible: root.valid
    x: root.drawLeft + root.drawWidth + 36
    anchors.verticalCenter: parent.verticalCenter
    text: root.lengthText
  }

  Label {
    anchors.horizontalCenter: parent.horizontalCenter
    anchors.bottom: parent.bottom
    anchors.bottomMargin: 12
    visible: root.valid && root.ratio !== root.trueRatio
    text: "Not to scale"
    color: "#A9B4C0"
  }

  Label {
    anchors.centerIn: parent
    visible: !root.valid
    text: "Enter valid dimensions to see the part"
    color: "#A9B4C0"
  }
}
