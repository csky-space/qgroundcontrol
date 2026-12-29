import QtQuick          2.11
import QtQuick.Layouts  1.11

import QGroundControl                       1.0
import QGroundControl.Controls              1.0
import QGroundControl.MultiVehicleManager   1.0
import QGroundControl.ScreenTools           1.0
import QGroundControl.Palette               1.0

Item {
    id:             _root
    anchors.top:    parent.top
    anchors.bottom: parent.bottom

    property bool showIndicator: true

    property var  antennaController: QGroundControl.antennaController ? QGroundControl.antennaController : null
    property var  telemetry:         antennaController ? antennaController.telemetry : null
    property var  telemetryValues:   telemetry ? telemetry.telemetryValues : []

    property var  saValue:       _findTelemetry("SA")
    property var  gaValue:       _findTelemetry("GA")
    property var  sbValue:       _findTelemetry("SB")
    property var  gbValue:       _findTelemetry("GB")
    property var  fqValue:       _findTelemetry("FQ")
    property var  rqValue:       _findTelemetry("RQ")
    property var  distanceValue: _findTelemetry("distance")

    property bool hasData: _checkHasAnyData()

    width:   hasData ? indicatorRow.width : 0
    visible: hasData

    function _findTelemetry(name) {
        var list = telemetryValues
        if (!list || list.length === 0) return null
        for (var i = 0; i < list.length; ++i) {
            if (list[i].name === name) return list[i]
        }
        return null
    }

    function _checkHasAnyData() {
        var s  = _root.saValue;       var g  = _root.gaValue
        var s2 = _root.sbValue;       var g2 = _root.gbValue
        var f  = _root.fqValue;       var r  = _root.rqValue
        var d  = _root.distanceValue
        return !!(s  && s.hasValue)  || !!(g  && g.hasValue)  ||
               !!(s2 && s2.hasValue) || !!(g2 && g2.hasValue) ||
               !!(f  && f.hasValue)  || !!(r  && r.hasValue)  ||
               !!(d  && d.hasValue)
    }

    function _colorForValue(v) {
        if (!v || !v.hasValue) return qgcPal.text
        if (v.isErroneous)     return qgcPal.colorRed
        if (v.isStale)         return qgcPal.colorOrange
        return qgcPal.text
    }

    RowLayout {
        id:               indicatorRow
        anchors.centerIn: parent

        // --- Signal A / Gain A ---
        ColumnLayout {
            RowLayout {
                QGCLabel {
                    font.pointSize:        ScreenTools.mediumFontPointSize * 0.8
                    text:                  "SA:"
                    color:                 _root._colorForValue(_root.saValue)
                    Layout.preferredWidth: ScreenTools.defaultFontPixelWidth * 3
                }
                QGCLabel {
                    font.pointSize:        ScreenTools.mediumFontPointSize * 0.8
                    text:                  _root.saValue && _root.saValue.hasValue ? _root.saValue.value.toFixed(1) : "-"
                    color:                 _root._colorForValue(_root.saValue)
                    Layout.preferredWidth: ScreenTools.defaultFontPixelWidth * 5
                }
            }
            RowLayout {
                QGCLabel {
                    font.pointSize:        ScreenTools.mediumFontPointSize * 0.8
                    text:                  "GA:"
                    color:                 _root._colorForValue(_root.gaValue)
                    Layout.preferredWidth: ScreenTools.defaultFontPixelWidth * 3
                }
                QGCLabel {
                    font.pointSize:        ScreenTools.mediumFontPointSize * 0.8
                    text:                  _root.gaValue && _root.gaValue.hasValue ? _root.gaValue.value.toFixed(1) : "-"
                    color:                 _root._colorForValue(_root.gaValue)
                    Layout.preferredWidth: ScreenTools.defaultFontPixelWidth * 5
                }
            }
        }

        // --- Signal B / Gain B ---
        ColumnLayout {
            RowLayout {
                QGCLabel {
                    font.pointSize:        ScreenTools.mediumFontPointSize * 0.8
                    text:                  "SB:"
                    color:                 _root._colorForValue(_root.sbValue)
                    Layout.preferredWidth: ScreenTools.defaultFontPixelWidth * 3
                }
                QGCLabel {
                    font.pointSize:        ScreenTools.mediumFontPointSize * 0.8
                    text:                  _root.sbValue && _root.sbValue.hasValue ? _root.sbValue.value.toFixed(1) : "-"
                    color:                 _root._colorForValue(_root.sbValue)
                    Layout.preferredWidth: ScreenTools.defaultFontPixelWidth * 5
                }
            }
            RowLayout {
                QGCLabel {
                    font.pointSize:        ScreenTools.mediumFontPointSize * 0.8
                    text:                  "GB:"
                    color:                 _root._colorForValue(_root.gbValue)
                    Layout.preferredWidth: ScreenTools.defaultFontPixelWidth * 3
                }
                QGCLabel {
                    font.pointSize:        ScreenTools.mediumFontPointSize * 0.8
                    text:                  _root.gbValue && _root.gbValue.hasValue ? _root.gbValue.value.toFixed(1) : "-"
                    color:                 _root._colorForValue(_root.gbValue)
                    Layout.preferredWidth: ScreenTools.defaultFontPixelWidth * 5
                }
            }
        }

        // --- Forward / Reverse quality ---
        ColumnLayout {
            visible: (_root.fqValue && _root.fqValue.hasValue) ||
                     (_root.rqValue && _root.rqValue.hasValue)

            QGCLabel {
                font.pointSize:        ScreenTools.mediumFontPointSize * 0.8
                color:                 _root._colorForValue(_root.fqValue)
                text:                  qsTr("FQ: %1%").arg(_root.fqValue && _root.fqValue.hasValue ? _root.fqValue.value.toFixed(0) : "-")
                Layout.preferredWidth: ScreenTools.defaultFontPixelHeight * 3
            }
            QGCLabel {
                font.pointSize:        ScreenTools.mediumFontPointSize * 0.8
                color:                 _root._colorForValue(_root.rqValue)
                text:                  qsTr("RQ: %1%").arg(_root.rqValue && _root.rqValue.hasValue ? _root.rqValue.value.toFixed(0) : "-")
                Layout.preferredWidth: ScreenTools.defaultFontPixelHeight * 3
            }
        }

        // --- Distance ---
        RowLayout {
            visible: _root.distanceValue && _root.distanceValue.hasValue
            spacing: 2

            QGCColoredImage {
                source:            "/qmlimages/Home.svg"
                color:             _root._colorForValue(_root.distanceValue)
                width:             ScreenTools.defaultFontPixelHeight * 1.5
                height:            width
                sourceSize.height: height
                fillMode:          Image.PreserveAspectFit
            }
            QGCLabel {
                font.pointSize: ScreenTools.mediumFontPointSize * 0.8
                text:           _root.distanceValue && _root.distanceValue.hasValue
                                ? _root.distanceValue.value.toFixed(0) + "m"
                                : "-"
                color:          _root._colorForValue(_root.distanceValue)
            }
        }
    }

    MouseArea {
        anchors.fill: parent
        onClicked: mainWindow.showIndicatorPopup(_root, indicatorPopup)
    }

    // ---------- Popup ----------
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
                anchors.margins: ScreenTools.defaultFontPixelWidth
                anchors.top:     parent.top
                anchors.right:   parent.right
                spacing:         ScreenTools.defaultFontPixelHeight

                QGCLabel {
                    Layout.alignment: Qt.AlignCenter
                    text:             qsTr("Antenna Telemetry")
                    font.family:      ScreenTools.demiboldFontFamily
                }

                ColumnLayout {
                    spacing: ScreenTools.defaultFontPixelHeight * 0.25

                    Repeater {
                        model: _root.telemetryValues

                        RowLayout {
                            QGCLabel {
                                Layout.preferredWidth: ScreenTools.defaultFontPixelWidth * 20
                                text:                  modelData.name
                            }
                            QGCLabel {
                                Layout.preferredWidth: ScreenTools.defaultFontPixelWidth * 20
                                color:                 _root._colorForValue(modelData)
                                text:                  modelData.hasValue
                                                           ? modelData.value.toFixed(2) +
                                                             (modelData.units ? " " + modelData.units : "")
                                                           : "-"
                            }
                            QGCLabel {
                                Layout.preferredWidth: ScreenTools.defaultFontPixelWidth * 10
                                text:                  modelData.isStale ? qsTr("stale") : ""
                                color:                 qgcPal.colorOrange
                                font.pointSize:        ScreenTools.smallFontPointSize
                            }
                        }
                    }
                }
            }
        }
    }
}