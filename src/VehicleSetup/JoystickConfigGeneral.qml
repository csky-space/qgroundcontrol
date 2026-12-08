/****************************************************************************
 *
 * (c) 2009-2020 QGROUNDCONTROL PROJECT <http://www.qgroundcontrol.org>
 *
 * QGroundControl is licensed according to the terms in the file
 * COPYING.md in the root of the source code directory.
 *
 ****************************************************************************/

import QtQuick                      2.11
import QtQuick.Controls             2.4
import QtQuick.Dialogs              1.3
import QtQuick.Layouts              1.11

import QGroundControl               1.0
import QGroundControl.Palette       1.0
import QGroundControl.Controls      1.0
import QGroundControl.ScreenTools   1.0
import QGroundControl.Controllers   1.0
import QGroundControl.FactSystem    1.0
import QGroundControl.FactControls  1.0

Item {
    visible: true
    width:  mainCol.width  + (ScreenTools.defaultFontPixelWidth  * 2)
    height: mainCol.height + (ScreenTools.defaultFontPixelHeight * 2)

    readonly property real axisMonitorWidth: ScreenTools.defaultFontPixelWidth * 32

    property bool _buttonsOnly:         _activeJoystick.axisCount == 0
    property bool _requiresCalibration: !_activeJoystick.calibrated && !_buttonsOnly

    Column {
        id:                 mainCol
        anchors.centerIn:   parent
        spacing:            ScreenTools.defaultFontPixelHeight
        GridLayout {
            columns:            2
            columnSpacing:      ScreenTools.defaultFontPixelWidth
            rowSpacing:         ScreenTools.defaultFontPixelHeight
            width:              axisRect.width * 2 + ScreenTools.defaultFontPixelWidth
            //---------------------------------------------------------------------
            //-- Enable Joystick
            QGCLabel {
                text:               _requiresCalibration ? qsTr("Enable not allowed (Calibrate First)") : qsTr("Enable joystick input")
                Layout.alignment:   Qt.AlignVCenter
                Layout.minimumWidth: ScreenTools.defaultFontPixelWidth * 42
                Layout.fillWidth:   true
            }
            QGCCheckBox {
                id:             enabledSwitch
                enabled:        true
                onClicked:      {
                    globals.activeVehicle.joystickEnabled = checked
                    globals.activeVehicle.saveJoystickSettings()
                }
                Component.onCompleted: {
                    checked = globals.activeVehicle.joystickEnabled
                }
                Connections {
                    target: globals.activeVehicle
                    onJoystickEnabledChanged: {
                        enabledSwitch.checked = globals.activeVehicle.joystickEnabled
                    }
                }
                Connections {
                    target: joystickManager
                    onActiveJoystickChanged: {
                        if(_activeJoystick) {
                            enabledSwitch.checked = Qt.binding(function() { return _activeJoystick.calibrated && globals.activeVehicle.joystickEnabled })
                        }
                    }
                }
            }
            //---------------------------------------------------------------------
            //-- Joystick Selector
            QGCLabel {
                text:               qsTr("Active joystick:")
                Layout.alignment:   Qt.AlignVCenter
            }
            QGCComboBox {
                id:                 joystickCombo
                width:              ScreenTools.defaultFontPixelWidth * 40
                Layout.alignment:   Qt.AlignVCenter
                model:              joystickManager.joystickNames
                onActivated:        joystickManager.activeJoystickName = textAt(index)
                Component.onCompleted: {
                    var index = joystickCombo.find(joystickManager.activeJoystickName)
                    if (index === -1) {
                        console.warn(qsTr("Active joystick name not in combo"), joystickManager.activeJoystickName)
                    } else {
                        joystickCombo.currentIndex = index
                    }
                }
                Connections {
                    target: joystickManager
                    onAvailableJoysticksChanged: {
                        var index = joystickCombo.find(joystickManager.activeJoystickName)
                        if (index >= 0) {
                            joystickCombo.currentIndex = index
                        }
                    }
                }
            }
            //---------------------------------------------------------------------
            //-- RC Mode
            QGCLabel {
                text:               qsTr("RC Mode:")
                Layout.alignment:   Qt.AlignVCenter
                visible:            !_buttonsOnly
            }
            Row {
                spacing:            ScreenTools.defaultFontPixelWidth
                visible:            !_buttonsOnly
                QGCRadioButton {
                    text:       "1"
                    checked:    controller.transmitterMode === 1
                    enabled:    !controller.calibrating
                    onClicked:  controller.transmitterMode = 1
                    anchors.verticalCenter: parent.verticalCenter
                }
                QGCRadioButton {
                    text:       "2"
                    checked:    controller.transmitterMode === 2
                    enabled:    !controller.calibrating
                    onClicked:  controller.transmitterMode = 2
                    anchors.verticalCenter: parent.verticalCenter
                }
                QGCRadioButton {
                    text:       "3"
                    checked:    controller.transmitterMode === 3
                    enabled:    !controller.calibrating
                    onClicked:  controller.transmitterMode = 3
                    anchors.verticalCenter: parent.verticalCenter
                }
                QGCRadioButton {
                    text:       "4"
                    checked:    controller.transmitterMode === 4
                    enabled:    !controller.calibrating
                    onClicked:  controller.transmitterMode = 4
                    anchors.verticalCenter: parent.verticalCenter
                }
            }
        }
        Row {
            spacing:                ScreenTools.defaultFontPixelWidth
            //---------------------------------------------------------------------
            //-- Axis Monitors
            Rectangle {
                id:                 axisRect
                color:              Qt.rgba(0,0,0,0)
                border.color:       qgcPal.text
                border.width:       1
                radius:             ScreenTools.defaultFontPixelWidth * 0.5
                width:              axisGrid.width  + (ScreenTools.defaultFontPixelWidth  * 2)
                height:             axisGrid.height + (ScreenTools.defaultFontPixelHeight * 2)
                visible:            !_buttonsOnly
                GridLayout {
                    id:                 axisGrid
                    columns:            2
                    columnSpacing:      ScreenTools.defaultFontPixelWidth
                    rowSpacing:         ScreenTools.defaultFontPixelHeight
                    anchors.centerIn:   parent
                    QGCLabel {
                        text:               globals.activeVehicle.sub ? qsTr("Lateral") : qsTr("Roll")
                        Layout.minimumWidth: ScreenTools.defaultFontPixelWidth * 12
                    }
                    AxisMonitor {
                        id:                 rollAxis
                        height:             ScreenTools.defaultFontPixelHeight
                        width:              axisMonitorWidth
                        mapped:             controller.rollAxisMapped
                        reversed:           controller.rollAxisReversed
                    }

                    QGCLabel {
                        id:                 pitchLabel
                        width:              _attitudeLabelWidth
                        text:               globals.activeVehicle.sub ? qsTr("Forward") : qsTr("Pitch")
                    }
                    AxisMonitor {
                        id:                 pitchAxis
                        height:             ScreenTools.defaultFontPixelHeight
                        width:              axisMonitorWidth
                        mapped:             controller.pitchAxisMapped
                        reversed:           controller.pitchAxisReversed
                    }

                    QGCLabel {
                        id:                 yawLabel
                        width:              _attitudeLabelWidth
                        text:               qsTr("Yaw")
                    }
                    AxisMonitor {
                        id:                 yawAxis
                        height:             ScreenTools.defaultFontPixelHeight
                        width:              axisMonitorWidth
                        mapped:             controller.yawAxisMapped
                        reversed:           controller.yawAxisReversed
                    }

                    QGCLabel {
                        id:                 throttleLabel
                        width:              _attitudeLabelWidth
                        text:               qsTr("Throttle")
                    }
                    AxisMonitor {
                        id:                 throttleAxis
                        height:             ScreenTools.defaultFontPixelHeight
                        width:              axisMonitorWidth
                        mapped:             controller.throttleAxisMapped
                        reversed:           controller.throttleAxisReversed
                    }

                    Connections {
                        target:             _activeJoystick
                        onAxisValues: (roll, pitch, yaw, throttle) => {
                            rollAxis.axisValue      = roll  * 32768.0
                            pitchAxis.axisValue     = pitch * 32768.0
                            yawAxis.axisValue       = yaw   * 32768.0
                            throttleAxis.axisValue  = _activeJoystick.negativeThrust ? throttle * -32768.0 : (-2 * throttle + 1) * 32768.0
                        }
                    }
                }
            }
            Rectangle {
                color:              Qt.rgba(0,0,0,0)
                border.color:       qgcPal.text
                border.width:       1
                radius:             ScreenTools.defaultFontPixelWidth * 0.5
                width:              axisRect.width
                height:             axisRect.height
                Flow {
                    width:              ScreenTools.defaultFontPixelWidth * 30
                    spacing:            -1
                    anchors.centerIn:   parent
                    Connections {
                        target:     _activeJoystick
                        onRawButtonPressedChanged: {
                            if (buttonMonitorRepeater.itemAt(index)) {
                                buttonMonitorRepeater.itemAt(index).pressed = pressed
                            }
                        }
                    }
                    Repeater {
                        id:         buttonMonitorRepeater
                        model:      _activeJoystick ? _activeJoystick.totalButtonCount : []
                        Rectangle {
                            width:          ScreenTools.defaultFontPixelHeight * 1.5
                            height:         width
                            border.width:   1
                            border.color:   qgcPal.text
                            color:          pressed ? qgcPal.buttonHighlight : qgcPal.windowShade
                            property bool pressed
                            QGCLabel {
                                anchors.fill:           parent
                                color:                  pressed ? qgcPal.buttonHighlightText : qgcPal.buttonText
                                horizontalAlignment:    Text.AlignHCenter
                                verticalAlignment:      Text.AlignVCenter
                                text:                   modelData
                            }
                        }
                    }
                }
            }
        }
        Row {
            Rectangle {
                color:              Qt.rgba(0,0,0,0)
                border.color:       qgcPal.text
                border.width:       1
                radius:             ScreenTools.defaultFontPixelWidth * 0.5
                width:              Math.max(axisRect.width * 2.0 + ScreenTools.defaultFontPixelWidth, mappingsList.implicitWidth + ScreenTools.defaultFontPixelWidth * 2)
                height:             childrenRect.height

                Connections {
                    target: controller
                    onRcMappingValueChanged: (axis, value) => {
                        if (axisMappingRepeater.itemAt(axis)) {
                            axisMappingRepeater.itemAt(axis).axis.axisValue = value
                        }
                    }
                }
                Column {
                    id:                      mappingsList
                    spacing:                 ScreenTools.defaultFontPixelHeight * 0.5
                    padding:                 8

                    Repeater {
                        id:             axisMappingRepeater
                        model:          _activeJoystick ? _activeJoystick.rcMappingsCount : 0
                        width:          parent.width

                        Row {
                            spacing:    5
                            anchors.horizontalCenter: parent.horizontalCenter

                            // Need this to get to loader from Connections above
                            property Item axis: theAxis
                            required property int index

                            QGCLabel {
                                id:                     mappingLabel
                                text:                   index + 1
                                anchors.verticalCenter: parent.verticalCenter
                                width:                  ScreenTools.defaultFontPixelWidth * 2.5
                            }
                            QGCComboBox {
                                id:                         mappingCombo
                                width:                      ScreenTools.defaultFontPixelWidth * 20
                                model:                      _activeJoystick ? _activeJoystick.rcMappingOptions : []
                                currentIndex:               _activeJoystick ? _activeJoystick.rcMappingIndexes[index] : index
                                anchors.verticalCenter:     parent.verticalCenter

                                onActivated: () => {
                                    if (_activeJoystick) {
                                        let indexes = _activeJoystick.rcMappingIndexes;
                                        indexes[index] = currentIndex;
                                        _activeJoystick.setRCMappingIndexes(indexes);
                                    }
                                    currentIndex = Qt.binding(() => _activeJoystick ? _activeJoystick.rcMappingIndexes[index] : index)
                                }
                            }
                            AxisMonitor {
                                id:                     theAxis
                                anchors.verticalCenter: parent.verticalCenter
                                height:                 ScreenTools.defaultFontPixelHeight
                                width:                  ScreenTools.defaultFontPixelWidth * 16
                                narrowIndicator:        true
                                mapped:                 true
                                reversed:               false
                            }
                            QGCCheckBox {
                                id:                         mappingInverseCheck
                                text:                       qsTr("Inverse")
                                anchors.verticalCenter:     parent.verticalCenter
                                checked:                    _activeJoystick ? _activeJoystick.rcMappingInverses[index] : false;

                                onClicked: {
                                    if (_activeJoystick) {
                                        let inverses = _activeJoystick.rcMappingInverses;
                                        inverses[index] = checked;
                                        _activeJoystick.setRCMappingInverses(inverses);
                                    }
                                    checked = Qt.binding(() => _activeJoystick ? _activeJoystick.rcMappingInverses[index] : false)
                                }
                            }
                            QGCCheckBox {
                                id:                         mappingCheckCheck
                                text:                       qsTr("ON Check")
                                anchors.verticalCenter:     parent.verticalCenter
                                checked:                    _activeJoystick ? _activeJoystick.rcMappingChecks[index] : false

                                onClicked: {
                                    if (_activeJoystick) {
                                        let checks = _activeJoystick.rcMappingChecks;
                                        checks[index] = checked;
                                        _activeJoystick.rcMappingChecks = checks;
                                    }
                                    checked = Qt.binding(() => _activeJoystick ? _activeJoystick.rcMappingChecks[index] : false)
                                }
                            }
                            Row {
                                spacing:                    5
                                enabled:                    _activeJoystick ? _activeJoystick.rcMappingChecks[index] : false
                                opacity:                    _activeJoystick ? (_activeJoystick.rcMappingChecks[index] ? 1 : 0) : 0
                                anchors.verticalCenter:     parent.verticalCenter

                                QGCLabel {
                                    text:                   qsTr("Min:")
                                    anchors.verticalCenter: parent.verticalCenter
                                }
                                QGCTextField {
                                    id:                     mappingCheckMinField
                                    width:                  ScreenTools.defaultFontPixelWidth * 8
                                    text:                   _activeJoystick ? _activeJoystick.rcMappingCheckMins[index] : 1000
                                    inputMethodHints:       Qt.ImhFormattedNumbersOnly
                                    anchors.verticalCenter: parent.verticalCenter

                                    onEditingFinished: {
                                        if (_activeJoystick) {
                                            let mins = _activeJoystick.rcMappingCheckMins;
                                            mins[index] = parseInt(text);
                                            _activeJoystick.rcMappingCheckMins = mins;
                                        }
                                        text = Qt.binding(() => _activeJoystick ? _activeJoystick.rcMappingCheckMins[index] : 1000)
                                    }
                                }
                                QGCLabel {
                                    text:                   qsTr("Max:")
                                    anchors.verticalCenter: parent.verticalCenter
                                }
                                QGCTextField {
                                    id:                     mappingCheckMaxField
                                    width:                  ScreenTools.defaultFontPixelWidth * 8
                                    text:                   _activeJoystick ? _activeJoystick.rcMappingCheckMaxs[index] : 2000
                                    inputMethodHints:       Qt.ImhFormattedNumbersOnly
                                    anchors.verticalCenter: parent.verticalCenter

                                    onEditingFinished: {
                                        if (_activeJoystick) {
                                            let maxs = _activeJoystick.rcMappingCheckMaxs;
                                            maxs[index] = parseInt(text);
                                            _activeJoystick.rcMappingCheckMaxs = maxs;
                                        }
                                        text = Qt.binding(() => _activeJoystick ? _activeJoystick.rcMappingCheckMaxs[index] : 2000)
                                    }
                                }
                            }
                        }
                    }
                }
            }
        }
        Row {
            spacing: ScreenTools.defaultFontPixelWidth

            QGCButton {
                id:         resetMappingsButton
                text:       qsTr("Reset Mappings")
                width:      ScreenTools.defaultFontPixelWidth * 15
                onClicked:  {
                    if (_activeJoystick) {
                        _activeJoystick.resetMappings();
                    }
                }
            }
            QGCButton {
                id:         resetChecksButton
                text:       qsTr("Reset Checks")
                width:      ScreenTools.defaultFontPixelWidth * 15
                onClicked:  {
                    if (_activeJoystick) {
                        _activeJoystick.resetChecks();
                    }
                }
            }
        }
    }
}


