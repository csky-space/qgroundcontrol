/****************************************************************************
 *
 * (c) 2009-2020 QGROUNDCONTROL PROJECT <http://www.qgroundcontrol.org>
 *
 * QGroundControl is licensed according to the terms in the file
 * COPYING.md in the root of the source code directory.
 *
 ****************************************************************************/

import QtQuick                      2.12
import QtQuick.Controls             2.4
import QtQuick.Dialogs              1.3
import QtQuick.Layouts              1.11

import QGroundControl               1.0
import QGroundControl.Palette       1.0
import QGroundControl.FactSystem    1.0
import QGroundControl.FactControls  1.0
import QGroundControl.Controls      1.0
import QGroundControl.ScreenTools   1.0
import QGroundControl.Controllers   1.0
import QGroundControl.FlightDisplay 1.0
import QGroundControl.FlightMap     1.0
import QGroundControl.Vehicle       1.0

AnalyzePage {
    id:               cameraTesterPage
    pageComponent:    pageComponent
    pageDescription:  qsTr("Test camera controls and video.")
    allowPopout:      true
    Layout.fillWidth: true

    QGCPalette {
        id:              qgcPal
        colorGroupEnabled: true
    }

    Component {
        id: pageComponent

        RowLayout {
            id:           rootLayout
            anchors.fill: parent
            spacing:      ScreenTools.defaultFontPixelWidth

            // ───────────────────────────────────────────────────────────────
            // ЛЕВАЯ КОЛОНКА — Controls
            // ───────────────────────────────────────────────────────────────
            Flickable {
                id:                    settingsFlick
                Layout.fillHeight:     true
                Layout.preferredWidth: Math.max(ScreenTools.defaultFontPixelWidth * 20, rootLayout.width * 0.2)
                Layout.minimumWidth:   ScreenTools.defaultFontPixelWidth * 32
                clip:                  true
                contentWidth:          width
                contentHeight:         controlsColumn.implicitHeight
                boundsBehavior:        Flickable.StopAtBounds

                ScrollBar.vertical: ScrollBar { }

                ColumnLayout {
                    id:      controlsColumn
                    width:   settingsFlick.width
                    spacing: ScreenTools.defaultFontPixelHeight * 0.25
                    enabled: activeVehicle ? true : false

                    readonly property var  activeVehicle:  QGroundControl.multiVehicleManager.activeVehicle
                    readonly property var  gimbalCtrl:     activeVehicle ? activeVehicle.gimbalController : null
                    readonly property var  activeGimbal:   gimbalCtrl   ? gimbalCtrl.activeGimbal     : null
                    readonly property bool multiGimbal:    gimbalCtrl   ? gimbalCtrl.gimbals.count > 1 : false
                    readonly property bool hasGimbal:      activeGimbal !== null

                    ColumnLayout {
                        Layout.fillWidth: true
                        spacing:          ScreenTools.defaultFontPixelHeight * 0.25

                        QGCLabel {
                            text:             qsTr("Active Gimbal")
                            font.bold:        true
                            Layout.fillWidth: true
                            visible:          controlsColumn.multiGimbal
                        }

                        QGCComboBox {
                            id:               gimbalSelector
                            Layout.fillWidth: true
                            visible:          controlsColumn.multiGimbal

                            model: {
                                var list = []
                                if (controlsColumn.gimbalCtrl) {
                                    for (var i = 0; i < controlsColumn.gimbalCtrl.gimbals.count; ++i) {
                                        list.push(qsTr("Gimbal ") + controlsColumn.gimbalCtrl.gimbals.get(i).deviceId.rawValue)
                                    }
                                }
                                return list
                            }

                            currentIndex: {
                                if (!controlsColumn.gimbalCtrl || !controlsColumn.gimbalCtrl.activeGimbal) return -1
                                for (var i = 0; i < controlsColumn.gimbalCtrl.gimbals.count; ++i) {
                                    if (controlsColumn.gimbalCtrl.gimbals.get(i) === controlsColumn.gimbalCtrl.activeGimbal) {
                                        return i
                                    }
                                }
                                return 0
                            }

                            onActivated: {
                                if (controlsColumn.gimbalCtrl && index >= 0 && index < controlsColumn.gimbalCtrl.gimbals.count) {
                                    controlsColumn.gimbalCtrl.activeGimbal = controlsColumn.gimbalCtrl.gimbals.get(index)
                                }
                            }
                        }

                        QGCLabel {
                            text:             qsTr("Telemetry")
                            font.bold:        true
                            Layout.fillWidth: true
                            Layout.topMargin: ScreenTools.defaultFontPixelHeight * 0.5
                        }

                        RowLayout {
                            Layout.fillWidth: true
                            QGCLabel { text: qsTr("Status:"); Layout.preferredWidth: 80 }
                            QGCLabel {
                                text: controlsColumn.activeGimbal
                                      ? (controlsColumn.activeGimbal.retracted
                                            ? qsTr("Retracted")
                                            : (controlsColumn.activeGimbal.yawLock
                                                ? qsTr("Yaw locked")
                                                : qsTr("Yaw follow")))
                                      : "—"
                                color: controlsColumn.activeGimbal && controlsColumn.activeGimbal.retracted
                                       ? "orange"
                                       : "white"
                            }
                        }

                        RowLayout {
                            Layout.fillWidth: true
                            QGCLabel { text: qsTr("Pitch:"); Layout.preferredWidth: 80 }
                            QGCLabel {
                                text: controlsColumn.activeGimbal
                                      ? controlsColumn.activeGimbal.absolutePitch.rawValue.toFixed(1) + "°"
                                      : "—"
                            }
                        }

                        RowLayout {
                            Layout.fillWidth: true
                            QGCLabel { text: qsTr("Yaw:"); Layout.preferredWidth: 80 }
                            QGCLabel {
                                text: controlsColumn.activeGimbal
                                      ? controlsColumn.activeGimbal.absoluteYaw.rawValue.toFixed(1) + "° (abs)"
                                      : "—"
                            }
                        }

                        RowLayout {
                            Layout.fillWidth: true
                            QGCLabel { text: qsTr("Body Yaw:"); Layout.preferredWidth: 80 }
                            QGCLabel {
                                text: controlsColumn.activeGimbal
                                      ? controlsColumn.activeGimbal.bodyYaw.rawValue.toFixed(1) + "°"
                                      : "—"
                            }
                        }
                    }

                    QGCLabel {
                        text:             qsTr("Gimbal Control")
                        font.bold:        true
                        Layout.fillWidth: true
                        enabled:          controlsColumn.hasGimbal
                    }

                    RowLayout {
                        Layout.fillWidth: true
                        enabled:          controlsColumn.hasGimbal
                        QGCButton {
                            text: qsTr("Pitch -165")
                            Layout.fillWidth: true
                            onClicked: {
                                if (controlsColumn.activeGimbal) {
                                    var currentYaw = controlsColumn.activeGimbal.absoluteYaw.rawValue
                                    controlsColumn.gimbalCtrl.sendPitchAbsoluteYaw(-165, currentYaw)
                                }
                            }
                        }
                        QGCButton {
                            text: qsTr("Pitch 0")
                            Layout.fillWidth: true
                            onClicked: {
                                if (controlsColumn.activeGimbal) {
                                    var currentYaw = controlsColumn.activeGimbal.absoluteYaw.rawValue
                                    controlsColumn.gimbalCtrl.sendPitchAbsoluteYaw(0, currentYaw)
                                }
                            }
                        }
                        QGCButton {
                            text: qsTr("Pitch 165")
                            Layout.fillWidth: true
                            onClicked: {
                                if (controlsColumn.activeGimbal) {
                                    var currentYaw = controlsColumn.activeGimbal.absoluteYaw.rawValue
                                    controlsColumn.gimbalCtrl.sendPitchAbsoluteYaw(165, currentYaw)
                                }
                            }
                        }
                    }

                    RowLayout {
                        Layout.fillWidth: true
                        enabled:          controlsColumn.hasGimbal

                        QGCLabel {
                            text:                  qsTr("Pitch")
                            Layout.preferredWidth: 60
                        }

                        QGCSlider {
                            id:                pitchSlider
                            Layout.fillWidth:  true
                            minimumValue:      -165
                            maximumValue:       165
                            stepSize:           1

                            // Управляет синхронизацией value ← телеметрия.
                            // false = пользователь тащит ИЛИ гимбал ещё «догоняет».
                            property bool syncEnabled: true

                            Binding on value {
                                when:  pitchSlider.syncEnabled && controlsColumn.activeGimbal !== null
                                value: controlsColumn.activeGimbal
                                       ? controlsColumn.activeGimbal.absolutePitch.rawValue
                                       : 0
                            }

                            onPressedChanged: {
                                if (pressed) {
                                    syncEnabled = false
                                    pitchHoldTimer.stop()            // <-- отменяем отложенную синхронизацию
                                } else {
                                    if (controlsColumn.activeGimbal) {
                                        controlsColumn.gimbalCtrl.sendPitchAbsoluteYaw(
                                            value,
                                            controlsColumn.activeGimbal.absoluteYaw.rawValue)
                                    }
                                    pitchHoldTimer.restart()
                                }
                            }

                            Timer {
                                id:          pitchHoldTimer
                                interval:    300
                                repeat:      false
                                onTriggered: pitchSlider.syncEnabled = true
                            }

                            // Блокируем только колесо, не мешая нажатию/перетаскиванию
                            MouseArea {
                                anchors.fill: parent
                                onWheel:   wheel.accepted = true
                                onPressed: mouse.accepted  = false
                            }
                        }

                        QGCLabel {
                            text:                  pitchSlider.value.toFixed(0) + "°"
                            Layout.preferredWidth: 40
                            horizontalAlignment:   Text.AlignRight
                        }
                    }

                    RowLayout {
                        Layout.fillWidth: true
                        enabled:          controlsColumn.hasGimbal
                        QGCButton {
                            text: qsTr("Yaw -165")
                            Layout.fillWidth: true
                            onClicked: {
                                if (controlsColumn.activeGimbal) {
                                    var currentPitch = controlsColumn.activeGimbal.absolutePitch.rawValue
                                    controlsColumn.gimbalCtrl.sendPitchAbsoluteYaw(currentPitch, -165)
                                }
                            }
                        }
                        QGCButton {
                            text: qsTr("Yaw 0")
                            Layout.fillWidth: true
                            onClicked: {
                                if (controlsColumn.activeGimbal) {
                                    var currentPitch = controlsColumn.activeGimbal.absolutePitch.rawValue
                                    controlsColumn.gimbalCtrl.sendPitchAbsoluteYaw(currentPitch, 0)
                                }
                            }
                        }
                        QGCButton {
                            text: qsTr("Yaw 165")
                            Layout.fillWidth: true
                            onClicked: {
                                if (controlsColumn.activeGimbal) {
                                    var currentPitch = controlsColumn.activeGimbal.absolutePitch.rawValue
                                    controlsColumn.gimbalCtrl.sendPitchAbsoluteYaw(currentPitch, 165)
                                }
                            }
                        }
                    }

                    RowLayout {
                        Layout.fillWidth: true
                        enabled:          controlsColumn.hasGimbal

                        QGCLabel {
                            text:                  qsTr("Yaw")
                            Layout.preferredWidth: 60
                        }

                        QGCSlider {
                            id:                yawSlider
                            Layout.fillWidth:  true
                            minimumValue:      -165
                            maximumValue:       165
                            stepSize:           1

                            property bool syncEnabled: true

                            Binding on value {
                                when:  yawSlider.syncEnabled && controlsColumn.activeGimbal !== null
                                value: controlsColumn.activeGimbal
                                       ? controlsColumn.activeGimbal.absoluteYaw.rawValue
                                       : 0
                            }

                            onPressedChanged: {
                                if (pressed) {
                                    syncEnabled = false
                                    yawHoldTimer.stop()              // <-- отменяем отложенную синхронизацию
                                } else {
                                    if (controlsColumn.activeGimbal) {
                                        controlsColumn.gimbalCtrl.sendPitchAbsoluteYaw(
                                            controlsColumn.activeGimbal.absolutePitch.rawValue,
                                            value)
                                    }
                                    yawHoldTimer.restart()
                                }
                            }

                            Timer {
                                id:          yawHoldTimer
                                interval:    300
                                repeat:      false
                                onTriggered: yawSlider.syncEnabled = true
                            }

                            MouseArea {
                                anchors.fill: parent
                                onWheel:   wheel.accepted = true
                                onPressed: mouse.accepted  = false
                            }
                        }

                        QGCLabel {
                            text:                  yawSlider.value.toFixed(0) + "°"
                            Layout.preferredWidth: 40
                            horizontalAlignment:   Text.AlignRight
                        }
                    }

                    QGCButton {
                        text:             controlsColumn.activeGimbal
                                          ? (controlsColumn.activeGimbal.yawLock
                                              ? qsTr("Yaw Lock: ON")
                                              : qsTr("Yaw Lock: OFF"))
                                          : qsTr("Yaw Lock: N/A")
                        Layout.fillWidth: true
                        enabled:          controlsColumn.hasGimbal
                        onClicked: {
                            if (controlsColumn.activeGimbal) {
                                controlsColumn.gimbalCtrl.gimbalYawLock(!controlsColumn.activeGimbal.yawLock)
                            }
                        }
                    }

                    QGCButton {
                        enabled:          controlsColumn.hasGimbal
                        text: qsTr("Day/Night")
                        Layout.fillWidth: true
                        onClicked: QGroundControl.videoManager.switchDayNight()
                    }
                    RowLayout {
                        id: zoomControlLayout
                        enabled: controlsColumn.hasGimbal
                        property var cameraManager: controlsColumn.activeVehicle ? controlsColumn.activeVehicle.cameraManager : undefined
                        property var currentCamera: cameraManager ? cameraManager.currentCameraInstance : undefined

                        QGCButton {
                            text:             "Zoom Out"
                            Layout.fillWidth: true
                            enabled:          controlsColumn.hasGimbal

                            onPressed: {
                                if (zoomControlLayout.currentCamera) {
                                    zoomControlLayout.currentCamera.setZoomRate(-0.1)
                                }
                            }
                            onReleased: {
                                if (zoomControlLayout.currentCamera) {
                                    zoomControlLayout.currentCamera.setZoomRate(0.0)
                                }
                            }
                        }
                        QGCButton {
                            text:             "Zoom In"
                            Layout.fillWidth: true
                            enabled:          controlsColumn.hasGimbal

                            onPressed: {
                                if (zoomControlLayout.currentCamera) {
                                    zoomControlLayout.currentCamera.setZoomRate(0.1)
                                }
                            }
                            onReleased: {
                                if (zoomControlLayout.currentCamera) {
                                    zoomControlLayout.currentCamera.setZoomRate(0.0)
                                }
                            }
                        }
                    }
                }
            }

            Rectangle {
                Layout.fillHeight:     true
                Layout.preferredWidth: 1
                color:                 qgcPal.text
            }

            // ───────────────────────────────────────────────────────────────
            // ПРАВАЯ КОЛОНКА — Video
            // ───────────────────────────────────────────────────────────────
            Flickable {
                id:                  statsFlick
                Layout.fillHeight:   true
                Layout.fillWidth:    true
                Layout.minimumWidth: ScreenTools.defaultFontPixelWidth * 40
                clip:                true
                contentWidth:        statsContentColumn.implicitWidth
                contentHeight:       statsContentColumn.implicitHeight
                boundsBehavior:      Flickable.StopAtBounds

                ScrollBar.vertical:   ScrollBar { }
                ScrollBar.horizontal: ScrollBar { policy: ScrollBar.AsNeeded }

                ColumnLayout {
                    id:      statsContentColumn
                    spacing: ScreenTools.defaultFontPixelHeight * 0.25

                    Rectangle {
                        Layout.fillWidth:       true
                        Layout.preferredHeight: statsColumn.implicitHeight + ScreenTools.defaultFontPixelHeight
                        color:                  qgcPal.window
                        radius:                 ScreenTools.defaultFontPixelWidth / 2
                        border.color:           qgcPal.text
                        border.width:           1

                        ColumnLayout {
                            id:               statsColumn
                            anchors.fill:     parent
                            anchors.margins:  ScreenTools.defaultFontPixelWidth / 2
                            spacing:          ScreenTools.defaultFontPixelHeight * 0.25

                            QGCLabel {
                                text:             qsTr("Video Statistics")
                                font.bold:        true
                                Layout.fillWidth: true
                            }

                            RowLayout {
                                Layout.fillWidth: true
                                QGCLabel {
                                    text:                 qsTr("Status:")
                                    Layout.preferredWidth: 100
                                }
                                QGCLabel {
                                    text:  QGroundControl.videoManager.streaming ? qsTr("Active") : qsTr("Inactive")
                                    color: QGroundControl.videoManager.streaming ? "green" : "red"
                                }
                            }

                            RowLayout {
                                Layout.fillWidth: true
                                QGCLabel {
                                    text:                 qsTr("Resolution:")
                                    Layout.preferredWidth: 100
                                }
                                QGCLabel {
                                    text: QGroundControl.videoManager.videoSize.width + " x " +
                                          QGroundControl.videoManager.videoSize.height
                                }
                            }

                            RowLayout {
                                Layout.fillWidth: true
                                QGCLabel {
                                    text:                 qsTr("Aspect Ratio:")
                                    Layout.preferredWidth: 100
                                }
                                QGCLabel {
                                    text: QGroundControl.videoManager.aspectRatio.toFixed(4)
                                }
                            }

                            RowLayout {
                                Layout.fillWidth: true
                                QGCLabel {
                                    text:                 qsTr("Streaming:")
                                    Layout.preferredWidth: 100
                                }
                                QGCLabel {
                                    text: QGroundControl.videoManager.streaming ? qsTr("Yes") : qsTr("No")
                                }
                            }

                            RowLayout {
                                Layout.fillWidth: true
                                QGCLabel {
                                    text:                 qsTr("Decoding:")
                                    Layout.preferredWidth: 100
                                }
                                QGCLabel {
                                    text: QGroundControl.videoManager.decoding ? qsTr("Yes") : qsTr("No")
                                }
                            }

                            RowLayout {
                                Layout.fillWidth: true
                                QGCLabel {
                                    text:                 qsTr("Recording:")
                                    Layout.preferredWidth: 100
                                }
                                QGCLabel {
                                    text: QGroundControl.videoManager.recording ? qsTr("Yes") : qsTr("No")
                                }
                            }
                        }
                    }
                }
            }
        }
    }
}