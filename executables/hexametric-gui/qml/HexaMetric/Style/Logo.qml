import QtQuick 2.15

/**
* The HexaMetric cube, same shapes as desktop/hexametric.svg
*/
Canvas {
  width: 20
  height: width

  onPaint: {
    var ctx = getContext("2d")
    ctx.reset()
    ctx.scale(width / 128, height / 128)
    var faces = [
      ["#B9C9D9", "M64 8L112 36L64 64L16 36Z"],
      ["#6F879F", "M16 36L64 64V120L16 92Z"],
      ["#3D7EBF", "M112 36V92L64 120V64Z"]
    ]
    faces.forEach(function (face) {
      ctx.fillStyle = face[0]
      ctx.path = face[1]
      ctx.fill()
    })
  }
}
