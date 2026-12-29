import QtQuick          2.11
import QtQuick.Layouts  1.11

import QGroundControl                       1.0
import QGroundControl.Controls              1.0
import QGroundControl.ScreenTools           1.0
import QGroundControl.Palette               1.0

// AntennaGraphIndicator
Item {
    id: root
    anchors.top:    parent.top
    anchors.bottom: parent.bottom
    width:          graph.width

    property bool showIndicator: true

    property var antennaController: QGroundControl.antennaController ? QGroundControl.antennaController : null
    property var telemetry:         antennaController ? antennaController.telemetry : null
    property var telemetryValues:   telemetry ? telemetry.telemetryValues : []

    property var channelNames:  ["forward_bitrate", "actual_bitrate", "reverse_bitrate"]
    property var channelColors: ["red", "yellow", "blue"]
    property var history:       [[], [], []]
    property var valueScales:   [1, 1, 1000]
    property int historyLength: 60
    property real defaultMin:   0.0
    property real defaultMax:   10000.0

    property var fbValue: _findTelemetryValue("forward_bitrate")
    property var abValue: _findTelemetryValue("actual_bitrate")
    property var rbValue: _findTelemetryValue("reverse_bitrate")

    QGCPalette { id: qgcPal }

    function _findTelemetryValue(name) {
        if (!telemetryValues || telemetryValues.length === 0) return null
        for (var i = 0; i < telemetryValues.length; i++) {
            if (telemetryValues[i].name === name) return telemetryValues[i]
        }
        return null
    }

    function _appendHistory(channelIndex, val) {
        history[channelIndex].push(val)
        if (history[channelIndex].length > historyLength) {
            history[channelIndex].shift()
        }
        canvas.requestPaint()
    }

    Connections {
        target: fbValue
        onValueChanged: _appendHistory(0, fbValue.value)
    }

    Connections {
        target: abValue
        onValueChanged: _appendHistory(1, abValue.value)
    }

    Connections {
        target: rbValue
        onValueChanged: _appendHistory(2, rbValue.value)
    }

    Item {
        id:                     graph
        width:                  ScreenTools.defaultFontPixelWidth * 20
        height:                 ScreenTools.defaultFontPixelHeight * 2.4
        anchors.verticalCenter: parent.verticalCenter

        Component.onCompleted: canvas.requestPaint()

        Canvas {
            id: canvas
            anchors.fill: parent

            onWidthChanged:  requestPaint()
            onHeightChanged: requestPaint()

            onPaint: {
                var ctx = getContext("2d")
                ctx.clearRect(0, 0, width, height)

                var w = width, h = height, pad = 1.5

                var mn = root.defaultMin
                var mx = root.defaultMax
                var hasAnyData = false

                for (var c = 0; c < channelNames.length; c++) {
                    var chHist = history[c]
                    if (!chHist || chHist.length === 0) continue
                    hasAnyData = true

                    var scale = (valueScales && c < valueScales.length) ? valueScales[c] : 1
                    for (var i = 0; i < chHist.length; ++i) {
                        var scaledVal = chHist[i] * scale
                        if (scaledVal < mn) mn = scaledVal
                        if (scaledVal > mx) mx = scaledVal
                    }
                }

                if (!hasAnyData) {
                    ctx.strokeStyle = Qt.rgba(qgcPal.text.r, qgcPal.text.g, qgcPal.text.b, 0.2)
                    ctx.lineWidth = 1
                    ctx.setLineDash([2, 2])
                    ctx.beginPath()
                    ctx.moveTo(pad, h * 0.5)
                    ctx.lineTo(w - pad, h * 0.5)
                    ctx.stroke()
                    ctx.setLineDash([])
                    return
                }

                var range = mx - mn
                if (range < 1e-6) range = 1

                ctx.strokeStyle = "#ffffff"
                ctx.lineWidth = 1
                ctx.beginPath()
                ctx.moveTo(pad, h - pad)
                ctx.lineTo(w - pad, h - pad)
                ctx.stroke()

                var N = Math.max(2, historyLength)
                var totalW = w - 2 * pad
                var slotW  = totalW / (N - 1)

                for (var channelIndex = 0; channelIndex < channelNames.length; channelIndex++) {
                    var hist = history[channelIndex]
                    if (!hist || hist.length === 0) continue

                    var chScale = (valueScales && channelIndex < valueScales.length) ? valueScales[channelIndex] : 1
                    var color   = channelColors[channelIndex % channelColors.length]
                    var len     = hist.length
                    var leftPad = totalW - slotW * (len - 1)

                    if (len >= 2) {
                        ctx.strokeStyle = color
                        ctx.lineWidth   = 1.5
                        ctx.lineJoin    = "round"
                        ctx.beginPath()
                        for (var j = 0; j < len; ++j) {
                            var x = pad + leftPad + j * slotW
                            var y = h - pad - (h - 2 * pad) * (hist[j] * chScale - mn) / range
                            if (j === 0) ctx.moveTo(x, y)
                            else         ctx.lineTo(x, y)
                        }
                        ctx.stroke()
                    }

                    var dotX = pad + leftPad + (len - 1) * slotW
                    var dotY = h - pad - (h - 2 * pad) * (hist[len - 1] * chScale - mn) / range
                    ctx.fillStyle = color
                    ctx.beginPath()
                    ctx.arc(dotX, dotY, 1.8, 0, Math.PI * 2)
                    ctx.fill()
                }
            }
        }
    }
}
