import QtQuick          2.11
import QtQuick.Layouts  1.11

import QGroundControl                       1.0
import QGroundControl.Controls              1.0
import QGroundControl.ScreenTools           1.0
import QGroundControl.Palette               1.0

// AntennaGraphIndicator
Item {
    id:             root
    anchors.top:    parent.top
    anchors.bottom: parent.bottom
    width:          graph.width

    property bool showIndicator: true

    property var antennaController: QGroundControl.antennaController ? QGroundControl.antennaController : null
    property var telemetry:         antennaController ? antennaController.telemetry : null
    property var telemetryValues:   telemetry ? telemetry.telemetryValues : []

    property var channelNames:  ["forward_bitrate", "actual_bitrate", "reverse_bitrate"]
    property var channelColors: ["red", "yellow", "blue"]
    property var valueScales:   [1, 1, 1000]

    property real defaultMin:   0.0
    property real defaultMax:   10000.0
    property real windowDurationMs: 5000
    property int  maxSamplesPerChannel: 100
    property var  history: [[], [], []]

    QGCPalette { id: qgcPal }

    function _findTelemetryValue(name) {
        if (!telemetryValues || telemetryValues.length === 0) return null
        for (var i = 0; i < telemetryValues.length; i++) {
            if (telemetryValues[i].name === name) return telemetryValues[i]
        }
        return null
    }

    function _channelIndexForName(name) {
        for (var i = 0; i < channelNames.length; i++) {
            if (channelNames[i] === name) return i
        }
        return -1
    }

    function _onChannelValue(name, value) {
        var idx = _channelIndexForName(name)
        if (idx < 0) return

        var now = Date.now()
        var arr = history[idx]
        arr.push({ t: now, v: value })

        var cutoff = now - windowDurationMs - 500
        while (arr.length > 0 && arr[0].t < cutoff) {
            arr.shift()
        }
        while (arr.length > maxSamplesPerChannel) {
            arr.shift()
        }

        history[idx] = arr
        canvas.requestPaint()
    }

    Repeater {
        model: channelNames
        Item {
            id: _repeaterItem
            visible: false

            property var _target: root._findTelemetryValue(modelData)

            Connections {
                target: _repeaterItem._target
                ignoreUnknownSignals: true
                function onValueChanged() {
                    root._onChannelValue(modelData, _repeaterItem._target.value)
                }
            }
        }
    }

    Timer {
        interval: 50
        running: true
        repeat: true
        onTriggered: canvas.requestPaint()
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

                var now = Date.now()
                var tStart = now - windowDurationMs

                var mn = root.defaultMin
                var mx = root.defaultMax
                var hasAnyData = false

                for (var c = 0; c < channelNames.length; c++) {
                    var chHist = history[c]
                    if (!chHist || chHist.length === 0) continue

                    var scale = (valueScales && c < valueScales.length) ? valueScales[c] : 1
                    for (var i = 0; i < chHist.length; ++i) {
                        if (chHist[i].t < tStart) continue
                        hasAnyData = true

                        var sv = chHist[i].v * scale
                        if (sv < mn) mn = sv
                        if (sv > mx) mx = sv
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

                var totalW = w - 2 * pad

                for (var channelIndex = 0; channelIndex < channelNames.length; channelIndex++) {
                    var hist = history[channelIndex]
                    if (!hist || hist.length === 0) continue

                    var chScale = (valueScales && channelIndex < valueScales.length) ? valueScales[channelIndex] : 1
                    var color   = channelColors[channelIndex % channelColors.length]

                    var pts = []
                    for (var k = 0; k < hist.length; k++) {
                        if (hist[k].t >= tStart) pts.push(hist[k])
                    }
                    if (pts.length === 0) continue

                    if (pts.length >= 2) {
                        ctx.strokeStyle = color
                        ctx.lineWidth   = 1.5
                        ctx.lineJoin    = "round"
                        ctx.beginPath()
                        for (var j = 0; j < pts.length; ++j) {
                            var xFrac = (pts[j].t - tStart) / windowDurationMs
                            var x = pad + xFrac * totalW
                            var y = h - pad - (h - 2 * pad) * (pts[j].v * chScale - mn) / range
                            if (j === 0) ctx.moveTo(x, y)
                            else         ctx.lineTo(x, y)
                        }
                        ctx.stroke()
                    }

                    var lastPt = pts[pts.length - 1]
                    var lastXFrac = (lastPt.t - tStart) / windowDurationMs
                    var dotX = pad + lastXFrac * totalW
                    var dotY = h - pad - (h - 2 * pad) * (lastPt.v * chScale - mn) / range
                    ctx.fillStyle = color
                    ctx.beginPath()
                    ctx.arc(dotX, dotY, 1.8, 0, Math.PI * 2)
                    ctx.fill()
                }
            }
        }
    }

    MouseArea {
        anchors.fill: parent
        onClicked: mainWindow.showIndicatorPopup(root, indicatorPopup)
    }

    Component {
        id: indicatorPopup

        Rectangle {
            width:        mainLayout.width  + mainLayout.anchors.margins * 2
            height:       mainLayout.height + mainLayout.anchors.margins * 2
            radius:       ScreenTools.defaultFontPixelHeight / 2
            color:        qgcPal.window
            border.color: qgcPal.text

            ColumnLayout {
                id:              mainLayout
                anchors.margins: ScreenTools.defaultFontPixelWidth * 1.5
                anchors.top:     parent.top
                anchors.left:    parent.left
                spacing:         ScreenTools.defaultFontPixelHeight * 0.5

                QGCLabel {
                    Layout.alignment: Qt.AlignHCenter
                    text:             qsTr("Legend")
                    font.family:      ScreenTools.demiboldFontFamily
                }

                ColumnLayout {
                    spacing: ScreenTools.defaultFontPixelHeight * 0.35

                    Repeater {
                        model: root.channelNames

                        RowLayout {
                            spacing: ScreenTools.defaultFontPixelWidth * 0.75

                            property var  telemetryFact: root._findTelemetryValue(modelData)
                            property bool isValid:       telemetryFact !== null &&
                                                         telemetryFact.hasValue &&
                                                         !telemetryFact.isStale &&
                                                         !telemetryFact.isErroneous

                            Rectangle {
                                width:            ScreenTools.defaultFontPixelHeight * 0.5
                                height:           ScreenTools.defaultFontPixelHeight * 0.5
                                radius:           width / 2
                                color:            root.channelColors[index % root.channelColors.length]
                                opacity:          isValid ? 1.0 : 0.4
                                Layout.alignment: Qt.AlignVCenter
                            }

                            QGCLabel {
                                Layout.preferredWidth: ScreenTools.defaultFontPixelWidth * 16
                                Layout.alignment:      Qt.AlignVCenter
                                text:                  modelData
                            }

                            QGCLabel {
                                Layout.preferredWidth: ScreenTools.defaultFontPixelWidth * 12
                                Layout.alignment:      Qt.AlignVCenter
                                horizontalAlignment:   Text.AlignRight
                                font.family:           ScreenTools.fixedFontFamily
                                text:                  isValid
                                                       ? telemetryFact.value.toFixed(1) + " kbps"
                                                       : "--.- kbps"
                            }
                        }
                    }
                }
            }
        }
    }
}