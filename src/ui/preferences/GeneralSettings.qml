/****************************************************************************
 *
 * (c) 2009-2020 QGROUNDCONTROL PROJECT <http://www.qgroundcontrol.org>
 *
 * QGroundControl is licensed according to the terms in the file
 * COPYING.md in the root of the source code directory.
 *
 ****************************************************************************/


import QtQuick                  2.3
import QtQuick.Controls         1.2
import QtQuick.Controls.Styles  1.4
import QtQuick.Dialogs          1.2
import QtQuick.Layouts          1.2

import QGroundControl                       1.0
import QGroundControl.FactSystem            1.0
import QGroundControl.FactControls          1.0
import QGroundControl.Controls              1.0
import QGroundControl.ScreenTools           1.0
import QGroundControl.MultiVehicleManager   1.0
import QGroundControl.Palette               1.0
import QGroundControl.Controllers           1.0
import QGroundControl.SettingsManager       1.0

Rectangle {
    id:                 _root
    color:              qgcPal.window
    anchors.fill:       parent
    anchors.margins:    ScreenTools.defaultFontPixelWidth

    property Fact _savePath:                            QGroundControl.settingsManager.appSettings.savePath
    property Fact _appFontPointSize:                    QGroundControl.settingsManager.appSettings.appFontPointSize
    property Fact _userBrandImageIndoor:                QGroundControl.settingsManager.brandImageSettings.userBrandImageIndoor
    property Fact _userBrandImageOutdoor:               QGroundControl.settingsManager.brandImageSettings.userBrandImageOutdoor
    property Fact _virtualJoystick:                     QGroundControl.settingsManager.appSettings.virtualJoystick
    property Fact _virtualJoystickAutoCenterThrottle:   QGroundControl.settingsManager.appSettings.virtualJoystickAutoCenterThrottle
    property Fact _asbEnabled:                          QGroundControl.settingsManager.asbSettings.asbEnabled
    property Fact _asbAutotune:                         QGroundControl.settingsManager.asbSettings.asbAutotune
    property Fact _asbPort:                             QGroundControl.settingsManager.asbSettings.asbPort
    property Fact _asbTransportPolicy:                  QGroundControl.settingsManager.asbSettings.asbTransportPolicy

    property real   _labelWidth:                ScreenTools.defaultFontPixelWidth * 20
    property real   _comboFieldWidth:           ScreenTools.defaultFontPixelWidth * 30
    property real   _valueFieldWidth:           ScreenTools.defaultFontPixelWidth * 10
    property string _mapProvider:               QGroundControl.settingsManager.flightMapSettings.mapProvider.value
    property string _mapType:                   QGroundControl.settingsManager.flightMapSettings.mapType.value
    property Fact   _followTarget:              QGroundControl.settingsManager.appSettings.followTarget
    property real   _panelWidth:                _root.width * _internalWidthRatio
    property real   _margins:                   ScreenTools.defaultFontPixelWidth
    property var    _planViewSettings:          QGroundControl.settingsManager.planViewSettings
    property var    _flyViewSettings:           QGroundControl.settingsManager.flyViewSettings
    property var    _asbSettings:               QGroundControl.settingsManager.asbSettings
    property var    _videoSettings:             QGroundControl.settingsManager.videoSettings
    property string _videoSource:               _videoSettings.videoSource.rawValue
    property bool   _isGst:                     QGroundControl.videoManager.isGStreamer
    property bool   _isUDP264:                  _isGst && _videoSource === _videoSettings.udp264VideoSource
    property bool   _isUDP265:                  _isGst && _videoSource === _videoSettings.udp265VideoSource
    property bool   _isRTSP:                    _isGst && _videoSource === _videoSettings.rtspVideoSource
    property bool   _isTCP:                     _isGst && _videoSource === _videoSettings.tcpVideoSource
    property bool   _isMPEGTS:                  _isGst && _videoSource === _videoSettings.mpegtsVideoSource
    property bool   _videoAutoStreamConfig:     QGroundControl.videoManager.autoStreamConfigured
    property bool   _showSaveVideoSettings:     _isGst || _videoAutoStreamConfig
    property bool   _disableAllDataPersistence: QGroundControl.settingsManager.appSettings.disableAllPersistence.rawValue

    property string gpsDisabled: "Disabled"
    property string gpsUdpPort:  "UDP Port"

    readonly property real _internalWidthRatio: 0.8

        QGCFlickable {
            clip:               true
            anchors.fill:       parent
            contentHeight:      outerItem.height
            contentWidth:       outerItem.width

            Item {
                id:     outerItem
                width:  Math.max(_root.width, settingsColumn.width)
                height: settingsColumn.height

                ColumnLayout {
                    id:                         settingsColumn
                    anchors.horizontalCenter:   parent.horizontalCenter

                    QGCLabel {
                        id:         flyViewSectionLabel
                        text:       qsTr("Fly View")
                        visible:    QGroundControl.settingsManager.flyViewSettings.visible
                    }
                    Rectangle {
                        Layout.preferredHeight: flyViewCol.height + (_margins * 2)
                        Layout.preferredWidth:  flyViewCol.width + (_margins * 2)
                        color:                  qgcPal.windowShade
                        visible:                flyViewSectionLabel.visible
                        Layout.fillWidth:       true

                        ColumnLayout {
                            id:                         flyViewCol
                            anchors.margins:            _margins
                            anchors.top:                parent.top
                            anchors.horizontalCenter:   parent.horizontalCenter
                            spacing:                    _margins

                            FactCheckBox {
                                id:             useCheckList
                                text:           qsTr("Use Preflight Checklist")
                                fact:           _useChecklist
                                visible:        _useChecklist.visible && QGroundControl.corePlugin.options.preFlightChecklistUrl.toString().length

                                property Fact _useChecklist: QGroundControl.settingsManager.appSettings.useChecklist
                            }

                            FactCheckBox {
                                text:           qsTr("Enforce Preflight Checklist")
                                fact:           _enforceChecklist
                                enabled:        QGroundControl.settingsManager.appSettings.useChecklist.value
                                visible:        useCheckList.visible && _enforceChecklist.visible && QGroundControl.corePlugin.options.preFlightChecklistUrl.toString().length

                                property Fact _enforceChecklist: QGroundControl.settingsManager.appSettings.enforceChecklist
                            }

                            FactCheckBox {
                                text:       qsTr("Keep Map Centered On Vehicle")
                                fact:       _keepMapCenteredOnVehicle
                                visible:    _keepMapCenteredOnVehicle.visible

                                property Fact _keepMapCenteredOnVehicle: QGroundControl.settingsManager.flyViewSettings.keepMapCenteredOnVehicle
                            }

                            FactCheckBox {
                                text:       qsTr("Show Telemetry Log Replay Status Bar")
                                fact:       _showLogReplayStatusBar
                                visible:    _showLogReplayStatusBar.visible

                                property Fact _showLogReplayStatusBar: QGroundControl.settingsManager.flyViewSettings.showLogReplayStatusBar
                            }

                            RowLayout {
                                spacing: ScreenTools.defaultFontPixelWidth

                                FactCheckBox {
                                    text:       qsTr("Virtual Joystick")
                                    visible:    _virtualJoystick.visible
                                    fact:       _virtualJoystick
                                }

                                FactCheckBox {
                                    text:       qsTr("Auto-Center Throttle")
                                    visible:    _virtualJoystickAutoCenterThrottle.visible
                                    enabled:    _virtualJoystick.rawValue
                                    fact:       _virtualJoystickAutoCenterThrottle
                                }
                            }

                            FactCheckBox {
                                text:       qsTr("Use Vertical Instrument Panel")
                                visible:    _alternateInstrumentPanel.visible
                                fact:       _alternateInstrumentPanel

                                property Fact _alternateInstrumentPanel: QGroundControl.settingsManager.flyViewSettings.alternateInstrumentPanel
                            }

                            FactCheckBox {
                                text:       qsTr("Show additional heading indicators on Compass")
                                visible:    _showAdditionalIndicatorsCompass.visible
                                fact:       _showAdditionalIndicatorsCompass

                                property Fact _showAdditionalIndicatorsCompass: QGroundControl.settingsManager.flyViewSettings.showAdditionalIndicatorsCompass
                            }

                            FactCheckBox {
                                text:       qsTr("Lock Compass Nose-Up")
                                visible:    _lockNoseUpCompass.visible
                                fact:       _lockNoseUpCompass

                                property Fact _lockNoseUpCompass: QGroundControl.settingsManager.flyViewSettings.lockNoseUpCompass
                            }

                            FactCheckBox {
                                id:         showReturnCourseCheckbox
                                text:       qsTr("Show return course on compass")
                                visible:    _showReturnCourseCompass.visible
                                fact:       _showReturnCourseCompass

                                property Fact _showReturnCourseCompass: QGroundControl.settingsManager.flyViewSettings.showReturnCourseOnCompass
                            }

                            FactCheckBox {
                                text:       qsTr("Allow seting return course from compass")
                                visible:    _setReturnCourseCompass.visible
                                fact:       _setReturnCourseCompass
                                enabled:    showReturnCourseCheckbox.checked

                                property Fact _setReturnCourseCompass: QGroundControl.settingsManager.flyViewSettings.setReturnCourseCompass
                            }

                            FactCheckBox {
                                text:       qsTr("Hide additional camera actions in menu")
                                visible:    _hideCameraActions.visible
                                fact:       _hideCameraActions
                                enabled:    showReturnCourseCheckbox.checked

                                property Fact _hideCameraActions: QGroundControl.settingsManager.flyViewSettings.hideCameraActions
                            }

                            FactCheckBox {
                                text:       qsTr("Hide mission related and automatic actions in menu")
                                visible:    _hideAutomaticActions.visible
                                fact:       _hideAutomaticActions
                                enabled:    showReturnCourseCheckbox.checked

                                property Fact _hideAutomaticActions: QGroundControl.settingsManager.flyViewSettings.hideAutomaticActions
                            }

                            FactCheckBox {
                                text:       qsTr("Show photo and video control")
                                visible:    _showPhotoVideoControl.visible
                                fact:       _showPhotoVideoControl

                                property Fact _showPhotoVideoControl: QGroundControl.settingsManager.flyViewSettings.showPhotoVideoControl
                            }

                            FactCheckBox {
                                text:       qsTr("Show simple camera controls (DIGICAM_CONTROL)")
                                visible:    _showDumbCameraControl.visible
                                fact:       _showDumbCameraControl

                                property Fact _showDumbCameraControl: QGroundControl.settingsManager.flyViewSettings.showSimpleCameraControl
                            }

                            FactCheckBox {
                                text:       qsTr("Update home position based on device location. This will affect return to home")
                                fact:       _updateHomePosition
                                visible:    _updateHomePosition.visible
                                property Fact _updateHomePosition: QGroundControl.settingsManager.flyViewSettings.updateHomePosition
                            }

                            FactCheckBox {
                                text:       qsTr("Enable Custom Actions")
                                visible:    _enableCustomActions.visible
                                fact:       _enableCustomActions

                                property Fact _enableCustomActions: QGroundControl.settingsManager.flyViewSettings.enableCustomActions
                            }

                            //-----------------------------------------------------------------
                            //-- CustomAction definition path
                            GridLayout {
                                id: customActions

                                columns:  2
                                visible:  QGroundControl.settingsManager.flyViewSettings.enableCustomActions.rawValue

                                onVisibleChanged: {
                                    if (jsonFile.rawValue === "" && ScreenTools.isMobile) {
                                        jsonFile.rawValue = _defaultFile
                                    }
                                }

                                property Fact   jsonFile:     QGroundControl.settingsManager.flyViewSettings.customActionDefinitions
                                property string _defaultDir:  QGroundControl.settingsManager.appSettings.customActionsSavePath
                                property string _defaultFile: _defaultDir + "/CustomActions.json"

                                QGCLabel {
                                    text: qsTr("Custom Action Definitions")

                                    Layout.columnSpan:  2
                                    Layout.alignment:   Qt.AlignHCenter
                                }

                                QGCTextField {
                                    Layout.fillWidth:   true
                                    readOnly:           true
                                    text:               customActions.jsonFile.rawValue === "" ? qsTr("<not set>") : customActions.jsonFile.rawValue
                                }
                                QGCButton {
                                    visible:    !ScreenTools.isMobile
                                    text:       qsTr("Browse")
                                    onClicked:  customActionPathBrowseDialog.openForLoad()
                                    QGCFileDialog {
                                        id:             customActionPathBrowseDialog
                                        title:          qsTr("Choose the Custom Action Definitions file")
                                        folder:         customActions.jsonFile.rawValue
                                        selectExisting: true
                                        selectFolder:   false
                                        onAcceptedForLoad: customActions.jsonFile.rawValue = file
                                        nameFilters: ["JSON files (*.json)"]
                                    }
                                }
                                // The file loader on Android doesn't work, so we hard code the path to the
                                // JSON file. However, we need a button to force a refresh if the JSON file
                                // is changed.
                                QGCButton {
                                    visible:    ScreenTools.isMobile
                                    text:       qsTr("Reload")
                                    onClicked:  {
                                        customActions.jsonFile.valueChanged(customActions.jsonFile.rawValue)
                                    }
                                }
                            }

                            GridLayout {
                                columns: 2

                                QGCLabel {
                                    text:               qsTr("Guided Command Settings")
                                    Layout.columnSpan:  2
                                    Layout.alignment:   Qt.AlignHCenter
                                }

                                QGCLabel {
                                    text:       qsTr("Minimum Altitude")
                                    visible:    guidedMinAltField.visible
                                }
                                FactTextField {
                                    id:                     guidedMinAltField
                                    Layout.preferredWidth:  _valueFieldWidth
                                    visible:                fact.visible
                                    fact:                   _flyViewSettings.guidedMinimumAltitude
                                }

                                QGCLabel {
                                    text:       qsTr("Maximum Altitude")
                                    visible:    guidedMaxAltField.visible
                                }
                                FactTextField {
                                    id:                     guidedMaxAltField
                                    Layout.preferredWidth:  _valueFieldWidth
                                    visible:                fact.visible
                                    fact:                   _flyViewSettings.guidedMaximumAltitude
                                }

                                QGCLabel {
                                    text:       qsTr("Go To Location Max Distance")
                                    visible:    maxGotoDistanceField.visible
                                }
                                FactTextField {
                                    id:                     maxGotoDistanceField
                                    Layout.preferredWidth:  _valueFieldWidth
                                    visible:                fact.visible
                                    fact:                  _flyViewSettings.maxGoToLocationDistance
                                }
                            }

                            GridLayout {
                                id:         videoGrid
                                columns:    2
                                visible:    _videoSettings.visible

                                QGCLabel {
                                    text:               qsTr("Video Settings")
                                    Layout.columnSpan:  2
                                    Layout.alignment:   Qt.AlignHCenter
                                }

                                QGCLabel {
                                    id:         videoSourceLabel
                                    text:       qsTr("Source")
                                    visible:    !_videoAutoStreamConfig && _videoSettings.videoSource.visible
                                }
                                FactComboBox {
                                    id:                     videoSource
                                    Layout.preferredWidth:  _comboFieldWidth
                                    indexModel:             false
                                    fact:                   _videoSettings.videoSource
                                    visible:                videoSourceLabel.visible
                                }

                                QGCLabel {
                                    id:         udpPortLabel
                                    text:       qsTr("UDP Port")
                                    visible:    !_videoAutoStreamConfig && (_isUDP264 || _isUDP265 || _isMPEGTS) && _videoSettings.udpPort.visible
                                }
                                FactTextField {
                                    id:                     videoUDPPort
                                    Layout.preferredWidth:  _comboFieldWidth
                                    fact:                   _videoSettings.udpPort
                                    visible:                udpPortLabel.visible
                                }

                                QGCLabel {
                                    id:         rtspUrlLabel
                                    text:       qsTr("RTSP URL")
                                    visible:    !_videoAutoStreamConfig && _isRTSP && _videoSettings.rtspUrl.visible
                                }
                                FactTextField {
                                    Layout.preferredWidth:  _comboFieldWidth
                                    fact:                   _videoSettings.rtspUrl
                                    visible:                rtspUrlLabel.visible
                                }

                                QGCLabel {
                                    id:         tcpUrlLabel
                                    text:       qsTr("TCP URL")
                                    visible:    !_videoAutoStreamConfig && _isTCP && _videoSettings.tcpUrl.visible
                                }
                                FactTextField {
                                    Layout.preferredWidth:  _comboFieldWidth
                                    fact:                   _videoSettings.tcpUrl
                                    visible:                tcpUrlLabel.visible
                                }

                                QGCLabel {
                                    text:                   qsTr("Aspect Ratio")
                                    visible:                !_videoAutoStreamConfig && _isGst && _videoSettings.aspectRatio.visible
                                }
                                FactTextField {
                                    Layout.preferredWidth:  _comboFieldWidth
                                    fact:                   _videoSettings.aspectRatio
                                    visible:                !_videoAutoStreamConfig && _isGst && _videoSettings.aspectRatio.visible
                                }

                                QGCLabel {
                                    id:         videoFileFormatLabel
                                    text:       qsTr("Record File Format")
                                    visible:    _showSaveVideoSettings && _videoSettings.recordingFormat.visible
                                }
                                FactComboBox {
                                    Layout.preferredWidth:  _comboFieldWidth
                                    fact:                   _videoSettings.recordingFormat
                                    visible:                videoFileFormatLabel.visible
                                }

                                QGCLabel {
                                    id:         maxSavedVideoStorageLabel
                                    text:       qsTr("Max Storage Usage")
                                    visible:    _showSaveVideoSettings && _videoSettings.maxVideoSize.visible && _videoSettings.enableStorageLimit.value
                                }
                                FactTextField {
                                    Layout.preferredWidth:  _comboFieldWidth
                                    fact:                   _videoSettings.maxVideoSize
                                    visible:                _showSaveVideoSettings && _videoSettings.enableStorageLimit.value && maxSavedVideoStorageLabel.visible
                                }

                                QGCLabel {
                                    id:         videoDecodeLabel
                                    text:       qsTr("Video decode priority")
                                    visible:    forceVideoDecoderComboBox.visible
                                }
                                FactComboBox {
                                    id:                     forceVideoDecoderComboBox
                                    Layout.preferredWidth:  _comboFieldWidth
                                    fact:                   _videoSettings.forceVideoDecoder
                                    visible:                fact.visible
                                    indexModel:             false
                                }

                                Item { width: 1; height: 1}
                                FactCheckBox {
                                    text:       qsTr("Disable When Disarmed")
                                    fact:       _videoSettings.disableWhenDisarmed
                                    visible:    !_videoAutoStreamConfig && _isGst && fact.visible
                                }

                                Item { width: 1; height: 1}
                                FactCheckBox {
                                    text:       qsTr("Low Latency Mode")
                                    fact:       _videoSettings.lowLatencyMode
                                    visible:    !_videoAutoStreamConfig && _isGst && fact.visible
                                }

                                Item { width: 1; height: 1}
                                FactCheckBox {
                                    text:       qsTr("Auto-Delete Saved Recordings")
                                    fact:       _videoSettings.enableStorageLimit
                                    visible:    _showSaveVideoSettings && fact.visible
                                }
                            }
                        }
                    }

                    Item { width: 1; height: _margins; visible: asbSectionLabel.visible }
                    QGCLabel {
                        id: asbSectionLabel
                        text: qsTr("Airlink Stream Bridge")
                        visible: QGroundControl.settingsManager.airlinkCompiled
                    }
                    Rectangle {
                        property bool changedBlock: !QGroundControl.airlinkManager.fullBlock
                        Layout.preferredHeight: asbCol.height + (_margins * 2)
                        Layout.preferredWidth:  asbCol.width + (_margins * 2)
                        color:                  qgcPal.windowShade
                        visible:                asbSectionLabel.visible
                        enabled:                changedBlock
                        Layout.fillWidth:       true

                        ColumnLayout {
                            id:                         asbCol
                            anchors.margins:            _margins
                            anchors.top:                parent.top
                            anchors.horizontalCenter:   parent.horizontalCenter
                            spacing:                    _margins

                            FactCheckBox {
                                id:         asbEnableCheckbox
                                text:       qsTr("Enabled")
                                fact:       _asbEnabled
                                focus: true
                                MouseArea {
                                    anchors.fill: parent
                                    propagateComposedEvents: true

                                    onClicked: {
                                        console.log(`MouseArea pressed. asbPortField.activeFocus is ${asbPortField.activeFocus}`)
                                        asbPortField.focus = false
                                        asbEnableCheckbox.forceActiveFocus()
                                        var newValue = _asbEnabled.value > 0 ? 0 : 1

                                        _asbEnabled.rawValue = newValue
                                        mouse.accepted = true
                                    }
                                }
                            }
                            FactCheckBox {
                                id:                 asbAutotuneCheckbox
                                text:               qsTr("Autotune gstreamer to receive video")
                                fact:               _asbAutotune
                                focus: true
                                MouseArea {
                                    anchors.fill: parent
                                    propagateComposedEvents: true

                                    onClicked: {
                                        console.log(`MouseArea pressed. asbPortField.activeFocus is ${asbPortField.activeFocus}`)
                                        asbPortField.focus = false
                                        asbAutotuneCheckbox.forceActiveFocus()
                                        var newValue = _asbAutotune.value > 0 ? 0 : 1

                                        _asbAutotune.rawValue = newValue
                                        mouse.accepted = true
                                        videoSource.enabled = newValue === 0
                                        videoUDPPort.enabled = newValue === 0
                                    }
                                }

                                onCheckedChanged: {
                                    videoSource.enabled = !checked
                                    videoUDPPort.enabled = !checked
                                }
                            }
                            GridLayout {
                                id:         asbGrid
                                columns:    2
                                // visible:    _asbSettings.visible
                                QGCLabel {
                                    //id:         asbUdpPortLabel
                                    text:       qsTr("UDP port")
                                    //visible:    udpPortLabel.visible
                                }
                                FactTextField {
                                    id:                     asbPortField
                                    Layout.preferredWidth:  _comboFieldWidth
                                    fact:                   _asbPort
                                    focus: true
                                }
                                QGCLabel {
                                    id:         transportPolictyTypeLabel
                                    text:       qsTr("Transport policty type")
                                    visible:    true
                                }
                                FactComboBox {
                                    Layout.preferredWidth:  _comboFieldWidth
                                    fact:                   _asbTransportPolicy
                                    visible:                true
                                }
                            }
                        }
                    }

                    Item { width: 1; height: _margins; visible: signalQualitySectionLabel.visible }
                    QGCLabel {
                        id: signalQualitySectionLabel
                        text: qsTr("Signal Quality Monitor")
                    }
                    Rectangle {
                        Layout.preferredHeight: signalQualityCol.height + (_margins * 2)
                        Layout.preferredWidth:  signalQualityCol.width + (_margins * 2)
                        color:                  qgcPal.windowShade
                        visible:                signalQualitySectionLabel.visible
                        Layout.fillWidth:       true

                        ColumnLayout {
                            id:                         signalQualityCol
                            anchors.margins:            _margins
                            anchors.top:                parent.top
                            anchors.horizontalCenter:   parent.horizontalCenter
                            spacing:                    _margins

                            GridLayout {
                                id:         signalQualityGrid
                                columns:    2
                                QGCLabel {
                                    text:       qsTr("Monitor UDP port")
                                }
                                QGCTextField {
                                    id:                     signalQualityPortField
                                    Layout.preferredWidth:  _comboFieldWidth
                                    text:                   port.toString(); 

                                    property int port: QGroundControl.signalQualityMonitor ? QGroundControl.signalQualityMonitor.port : 0

                                    onEditingFinished: {
                                        if (QGroundControl.signalQualityMonitor) {
                                            QGroundControl.signalQualityMonitor.setPort(parseInt(text));
                                        }
                                    }

                                    Connections {
                                        target:  QGroundControl.signalQualityMonitor ? QGroundControl.signalQualityMonitor : null
                                        onPortChanged: {
                                            signalQualityPortField.text = QGroundControl.signalQualityMonitor.port.toString();
                                        }
                                    }
                                }
                            }
                        }
                    }

                    Item { width: 1; height: _margins; visible: antennaControllerSectionLabel.visible }
                    QGCLabel {
                        id: antennaControllerSectionLabel
                        text: qsTr("Antenna controller settings")
                    }
                    Rectangle {
                        Layout.preferredHeight: antennaControllerCol.height + (_margins * 2)
                        Layout.preferredWidth:  antennaControllerCol.width + (_margins * 2)
                        color:                  qgcPal.windowShade
                        visible:                antennaControllerSectionLabel.visible
                        Layout.fillWidth:       true

                        ColumnLayout {
                            id:                         antennaControllerCol
                            anchors.margins:            _margins
                            anchors.top:                parent.top
                            anchors.horizontalCenter:   parent.horizontalCenter
                            spacing:                    _margins

                            function encryptionStateText(state) {
                                switch (state) {
                                case 0:  return qsTr("Disabled")
                                case 1:  return qsTr("Enabled")
                                default: return qsTr("Unknown")
                                }
                            }

                            function encryptionStateColor(state) {
                                switch (state) {
                                case 1:  return qgcPal.colorGreen
                                case 0:  return qgcPal.text
                                default: return qgcPal.colorOrange
                                }
                            }

                            Component.onCompleted: {
                                if (QGroundControl.antennaController) {
                                    QGroundControl.antennaController.updateEncryptionStatus()
                                }
                            }

                            onVisibleChanged: {
                                if (visible && QGroundControl.antennaController) {
                                    QGroundControl.antennaController.updateEncryptionStatus()
                                }
                            }

                            GridLayout {
                                id:         antennaControllerGrid
                                columns:    2
                                QGCLabel {
                                    text:       qsTr("Address")
                                }
                                QGCTextField {
                                    id:                     antennaControllerAddressField
                                    Layout.preferredWidth:  _comboFieldWidth
                                    text:                   address;

                                    property var address: QGroundControl.antennaController ? QGroundControl.antennaController.address : "192.168.2.2"

                                    onEditingFinished: {
                                        if (QGroundControl.antennaController) {
                                            QGroundControl.antennaController.setAddress(text);
                                        }
                                    }

                                    Connections {
                                        target:  QGroundControl.antennaController ? QGroundControl.antennaController : null
                                        onAddressChanged: {
                                            antennaControllerAddressField.text = QGroundControl.antennaController.address;
                                        }
                                    }
                                }

                                QGCLabel {
                                    text:       qsTr("Port")
                                }
                                QGCTextField {
                                    id:                     antennaControllerPortField
                                    Layout.preferredWidth:  _comboFieldWidth
                                    text:                   QGroundControl.antennaController ? QGroundControl.antennaController.port : "8000"
                                    enabled:                false
                                }

                                QGCLabel {
                                    text:       qsTr("Login")
                                }
                                QGCTextField {
                                    id:                     antennaControllerLoginField
                                    Layout.preferredWidth:  _comboFieldWidth
                                    text:                   login;

                                    property var login: QGroundControl.antennaController ? QGroundControl.antennaController.login : "Operator"

                                    onEditingFinished: {
                                        if (QGroundControl.antennaController) {
                                            QGroundControl.antennaController.setLogin(text);
                                        }
                                    }

                                    Connections {
                                        target:  QGroundControl.antennaController ? QGroundControl.antennaController : null
                                        onLoginChanged: {
                                            antennaControllerLoginField.text = QGroundControl.antennaController.login;
                                        }
                                    }
                                }

                                QGCLabel {
                                    text:       qsTr("Password")
                                }
                                QGCTextField {
                                    id:                     antennaControllerPasswordField
                                    Layout.preferredWidth:  _comboFieldWidth
                                    text:                   password;
                                    echoMode:               TextInput.Password


                                    property var password: QGroundControl.antennaController ? QGroundControl.antennaController.password : ""

                                    onEditingFinished: {
                                        if (QGroundControl.antennaController) {
                                            QGroundControl.antennaController.setPassword(text);
                                        }
                                    }

                                    Connections {
                                        target:  QGroundControl.antennaController ? QGroundControl.antennaController : null
                                        onPasswordChanged: {
                                            antennaControllerPasswordField.text = QGroundControl.antennaController.password;
                                        }
                                    }
                                }

                                QGCButton {
                                    text: "Reset Access"
                                    onClicked: {
                                        if (QGroundControl.antennaController) {
                                            QGroundControl.antennaController.resetAccessSettings();
                                        }
                                    }
                                }
                                Item { width: 1; height: _margins; }

                                Rectangle {
                                    Layout.columnSpan:      2
                                    Layout.fillWidth:       true
                                    Layout.preferredHeight: 1
                                    Layout.topMargin:       ScreenTools.defaultFontPixelHeight * 0.5
                                    Layout.bottomMargin:    ScreenTools.defaultFontPixelHeight * 0.5
                                    color:                  qgcPal.text
                                }

                                QGCLabel {
                                    text:       qsTr("Min Angle")
                                }
                                QGCTextField {
                                    id:                     antennaControllerMinAngleField
                                    Layout.preferredWidth:  _comboFieldWidth
                                    text:                   minAngle;

                                    property var minAngle: QGroundControl.antennaController ? QGroundControl.antennaController.minAngle : "-165"

                                    onEditingFinished: {
                                        if (QGroundControl.antennaController) {
                                            QGroundControl.antennaController.setMinAngle(parseInt(text));
                                        }
                                    }

                                    Connections {
                                        target:  QGroundControl.antennaController ? QGroundControl.antennaController : null
                                        onMinAngleChanged: {
                                            antennaControllerMinAngleField.text = QGroundControl.antennaController.minAngle;
                                        }
                                    }
                                }

                                QGCLabel {
                                    text:       qsTr("Max Angle")
                                }
                                QGCTextField {
                                    id:                     antennaControllerMaxAngleField
                                    Layout.preferredWidth:  _comboFieldWidth
                                    text:                   maxAngle;

                                    property var maxAngle: QGroundControl.antennaController ? QGroundControl.antennaController.maxAngle : "165"

                                    onEditingFinished: {
                                        if (QGroundControl.antennaController) {
                                            QGroundControl.antennaController.setMaxAngle(text);
                                        }
                                    }

                                    Connections {
                                        target:  QGroundControl.antennaController ? QGroundControl.antennaController : null
                                        onMaxAngleChanged: {
                                            antennaControllerMaxAngleField.text = QGroundControl.antennaController.maxAngle;
                                        }
                                    }
                                }

                                QGCButton {
                                    text: "Reset Config"
                                    onClicked: {
                                        if (QGroundControl.antennaController) {
                                            QGroundControl.antennaController.resetConfiguration();
                                        }
                                    }
                                }
                                Item { width: 1; height: _margins; }

                                Rectangle {
                                    Layout.columnSpan:      2
                                    Layout.fillWidth:       true
                                    Layout.preferredHeight: 1
                                    Layout.topMargin:       ScreenTools.defaultFontPixelHeight * 0.5
                                    Layout.bottomMargin:    ScreenTools.defaultFontPixelHeight * 0.5
                                    color:                  qgcPal.text
                                }

                                GridLayout {
                                    columns:    2
                                    Layout.fillWidth: true

                                    QGCLabel {
                                        text: qsTr("RX encryption (GCS):")
                                    }
                                    QGCLabel {
                                        text:  antennaControllerCol.encryptionStateText(QGroundControl.antennaController ? QGroundControl.antennaController.rxEncryptionState : -1)
                                        color: antennaControllerCol.encryptionStateColor(QGroundControl.antennaController ? QGroundControl.antennaController.rxEncryptionState : -1)
                                        font.bold: true
                                    }

                                    QGCLabel {
                                        text: qsTr("TX encryption (Vehicle):")
                                    }
                                    QGCLabel {
                                        text:  antennaControllerCol.encryptionStateText(QGroundControl.antennaController ? QGroundControl.antennaController.txEncryptionState : -1)
                                        color: antennaControllerCol.encryptionStateColor(QGroundControl.antennaController ? QGroundControl.antennaController.txEncryptionState : -1)
                                        font.bold: true
                                    }
                                }

                                QGCButton {
                                    text:             qsTr("Refresh encryption status")
                                    enabled:          QGroundControl.antennaController && !QGroundControl.antennaController.isBusy
                                    onClicked:        QGroundControl.antennaController.updateEncryptionStatus()
                                    Layout.fillWidth: true
                                }


                                QGCLabel {
                                    text: "PIN:"
                                }

                                QGCTextField {
                                    id:                pinField
                                    Layout.columnSpan: 1
                                    Layout.fillWidth:  true
                                    text:              QGroundControl.antennaController.encryptionPin
                                    placeholderText:   qsTr("Random 5-digit code")
                                    inputMethodHints:  Qt.ImhDigitsOnly

                                    onEditingFinished: QGroundControl.antennaController.encryptionPin = text

                                    Connections {
                                        target: QGroundControl.antennaController
                                        function onEncryptionPinChanged() {
                                            if (!pinField.activeFocus) {
                                                pinField.text = QGroundControl.antennaController.encryptionPin
                                            }
                                        }
                                    }
                                }

                                QGCButton {
                                    text:             "Disable Encryption"
                                    enabled:          !QGroundControl.antennaController.isBusy &&
                                                      QGroundControl.antennaController &&
                                                      QGroundControl.antennaController.txEncryptionState === AntennaController.EncryptionState.Enabled &&
                                                      QGroundControl.antennaController.rxEncryptionState === AntennaController.EncryptionState.Enabled
                                    Layout.fillWidth: true
                                    onClicked: {
                                        if (QGroundControl.antennaController) {
                                            QGroundControl.antennaController.disableEncryption();
                                        }
                                    }
                                }

                                QGCButton {
                                    text:             "Enable Encryption"
                                    enabled:          !QGroundControl.antennaController.isBusy &&
                                                      QGroundControl.antennaController &&
                                                      QGroundControl.antennaController.txEncryptionState === AntennaController.EncryptionState.Disabled &&
                                                      QGroundControl.antennaController.rxEncryptionState === AntennaController.EncryptionState.Disabled
                                    Layout.fillWidth: true
                                    onClicked: {
                                        if (QGroundControl.antennaController) {
                                            QGroundControl.antennaController.enableEncryption();
                                        }
                                    }
                                }

                                QGCButton {
                                    text:             "Disable Transmitter Encryption"
                                    enabled:          !QGroundControl.antennaController.isBusy &&
                                                      QGroundControl.antennaController &&
                                                      QGroundControl.antennaController.txEncryptionState === AntennaController.EncryptionState.Enabled
                                    Layout.fillWidth: true
                                    onClicked: {
                                        if (QGroundControl.antennaController) {
                                            QGroundControl.antennaController.disableTxEncryption();
                                        }
                                    }
                                }

                                QGCButton {
                                    text:             "Enable Transmitter Encryption"
                                    enabled:          !QGroundControl.antennaController.isBusy &&
                                                      QGroundControl.antennaController &&
                                                      QGroundControl.antennaController.txEncryptionState === AntennaController.EncryptionState.Disabled
                                    Layout.fillWidth: true
                                    onClicked: {
                                        if (QGroundControl.antennaController) {
                                            QGroundControl.antennaController.enableTxEncryption();
                                        }
                                    }
                                }

                                QGCButton {
                                    text:             "Disable Receiver Encryption"
                                    enabled:          !QGroundControl.antennaController.isBusy &&
                                                      QGroundControl.antennaController &&
                                                      QGroundControl.antennaController.rxEncryptionState === AntennaController.EncryptionState.Enabled
                                    Layout.fillWidth: true
                                    onClicked: {
                                        if (QGroundControl.antennaController) {
                                            QGroundControl.antennaController.disableRxEncryption();
                                        }
                                    }
                                }

                                QGCButton {
                                    text:             "Enable Receiver Encryption"
                                    enabled:          !QGroundControl.antennaController.isBusy &&
                                                      QGroundControl.antennaController &&
                                                      QGroundControl.antennaController.rxEncryptionState === AntennaController.EncryptionState.Disabled
                                    Layout.fillWidth: true
                                    onClicked: {
                                        if (QGroundControl.antennaController) {
                                            QGroundControl.antennaController.enableRxEncryption();
                                        }
                                    }
                                }

                                QGCButton {
                                    Layout.columnSpan: 2
                                    Layout.fillWidth:  true
                                    text: pinHistoryPanel.visible
                                          ? qsTr("▼ PIN history")
                                          : qsTr("▶ PIN history (%1)").arg(
                                                QGroundControl.antennaController
                                                  ? QGroundControl.antennaController.pinHistory.length
                                                  : 0)
                                    onClicked: pinHistoryPanel.visible = !pinHistoryPanel.visible
                                }

                                ColumnLayout {
                                    id:                pinHistoryPanel
                                    Layout.columnSpan: 2
                                    Layout.fillWidth:  true
                                    visible:           false
                                    spacing:           ScreenTools.defaultFontPixelHeight * 0.25

                                    Repeater {
                                        model: QGroundControl.antennaController
                                               ? QGroundControl.antennaController.pinHistory
                                               : []

                                        delegate: RowLayout {
                                            Layout.fillWidth: true
                                            spacing: _margins

                                            QGCLabel {
                                                text: (index + 1) + "."
                                                Layout.preferredWidth: ScreenTools.defaultFontPixelWidth * 3
                                            }
                                            QGCLabel {
                                                text:      modelData.isDisable ? qsTr("disable") : modelData.pin
                                                font.bold: !modelData.isDisable
                                                opacity:   modelData.isDisable ? 0.7 : 1.0
                                                Layout.preferredWidth: ScreenTools.defaultFontPixelWidth * 8
                                            }
                                            QGCLabel {
                                                text: modelData.statusStr
                                                color: {
                                                    var anyFailed = (modelData.txAttempted && !modelData.txOk)
                                                                 || (modelData.rxAttempted && !modelData.rxOk)
                                                    var anyOk     = (modelData.txAttempted &&  modelData.txOk)
                                                                 || (modelData.rxAttempted &&  modelData.rxOk)
                                                    if (!anyFailed && anyOk) return qgcPal.colorGreen
                                                    if (anyOk)               return qgcPal.colorOrange
                                                    return qgcPal.colorRed
                                                }
                                                Layout.preferredWidth: ScreenTools.defaultFontPixelWidth * 18
                                            }
                                            QGCLabel {
                                                text:      modelData.timeStr
                                                opacity:   0.7
                                                Layout.fillWidth: true
                                            }
                                        }
                                    }

                                    QGCLabel {
                                        Layout.fillWidth: true
                                        visible: QGroundControl.antennaController
                                                 && QGroundControl.antennaController.pinHistory.length === 0
                                        text:    qsTr("No PIN history")
                                        opacity: 0.6
                                    }
                                }
                            }
                        }
                    }

                    Item { width: 1; height: _margins; visible: planViewSectionLabel.visible }
                    QGCLabel {
                        id:         planViewSectionLabel
                        text:       qsTr("Plan View")
                        visible:    _planViewSettings.visible
                    }
                    Rectangle {
                        Layout.preferredHeight: planViewCol.height + (_margins * 2)
                        Layout.preferredWidth:  planViewCol.width + (_margins * 2)
                        color:                  qgcPal.windowShade
                        visible:                planViewSectionLabel.visible
                        Layout.fillWidth:       true

                        ColumnLayout {
                            id:                         planViewCol
                            anchors.margins:            _margins
                            anchors.top:                parent.top
                            anchors.horizontalCenter:   parent.horizontalCenter
                            spacing:                    _margins

                            GridLayout {
                                columns:            2
                                columnSpacing:      ScreenTools.defaultFontPixelWidth
                                visible:            QGroundControl.settingsManager.appSettings.defaultMissionItemAltitude.visible

                                QGCLabel { text: qsTr("Default Mission Altitude") }
                                FactTextField {
                                    Layout.preferredWidth:  _valueFieldWidth
                                    fact:                   QGroundControl.settingsManager.appSettings.defaultMissionItemAltitude
                                }

                                QGCLabel { text: qsTr("VTOL TransitionDistance") }
                                FactTextField {
                                    Layout.preferredWidth:  _valueFieldWidth
                                    fact:                   QGroundControl.settingsManager.planViewSettings.vtolTransitionDistance
                                }
                            }

                            FactCheckBox {
                                text:   qsTr("Use MAV_CMD_CONDITION_GATE for pattern generation")
                                fact:   QGroundControl.settingsManager.planViewSettings.useConditionGate
                            }

                            FactCheckBox {
                                text:       qsTr("Missions Do Not Require Takeoff Item")
                                fact:       _planViewSettings.takeoffItemNotRequired
                                visible:    _planViewSettings.takeoffItemNotRequired.visible
                            }
                        }
                    }

                    Item { width: 1; height: _margins; visible: unitsSectionLabel.visible }
                    QGCLabel {
                        id:         unitsSectionLabel
                        text:       qsTr("Units")
                        visible:    QGroundControl.settingsManager.unitsSettings.visible
                    }
                    Rectangle {
                        Layout.preferredHeight: unitsGrid.height + (_margins * 2)
                        Layout.preferredWidth:  unitsGrid.width + (_margins * 2)
                        color:                  qgcPal.windowShade
                        visible:                miscSectionLabel.visible
                        Layout.fillWidth:       true

                        GridLayout {
                            id:                         unitsGrid
                            anchors.topMargin:          _margins
                            anchors.top:                parent.top
                            Layout.fillWidth:           false
                            anchors.horizontalCenter:   parent.horizontalCenter
                            flow:                       GridLayout.TopToBottom
                            rows:                       5

                            Repeater {
                                model: [ qsTr("Horizontal Distance"), qsTr("Vertical Distance"), qsTr("Area"), qsTr("Speed"), qsTr("Temperature") ]
                                QGCLabel { text: modelData }
                            }
                            Repeater {
                                model:  [ QGroundControl.settingsManager.unitsSettings.horizontalDistanceUnits, QGroundControl.settingsManager.unitsSettings.verticalDistanceUnits, QGroundControl.settingsManager.unitsSettings.areaUnits, QGroundControl.settingsManager.unitsSettings.speedUnits, QGroundControl.settingsManager.unitsSettings.temperatureUnits ]
                                FactComboBox {
                                    Layout.preferredWidth:  _comboFieldWidth
                                    fact:                   modelData
                                    indexModel:             false
                                }
                            }
                        }
                    }

                    Item { width: 1; height: _margins; visible: miscSectionLabel.visible }
                    QGCLabel {
                        id:         miscSectionLabel
                        text:       qsTr("Miscellaneous")
                        visible:    QGroundControl.settingsManager.appSettings.visible
                    }
                    Rectangle {
                        Layout.preferredWidth:  Math.max(comboGrid.width, miscCol.width) + (_margins * 2)
                        Layout.preferredHeight: (pathRow.visible ? pathRow.y + pathRow.height : miscColItem.y + miscColItem.height)  + (_margins * 2)
                        Layout.fillWidth:       true
                        color:                  qgcPal.windowShade
                        visible:                miscSectionLabel.visible

                        Item {
                            id:                 comboGridItem
                            anchors.margins:    _margins
                            anchors.top:        parent.top
                            anchors.left:       parent.left
                            anchors.right:      parent.right
                            height:             comboGrid.height

                            GridLayout {
                                id:                         comboGrid
                                anchors.horizontalCenter:   parent.horizontalCenter
                                columns:                    2

                                QGCLabel {
                                    text:           qsTr("Language")
                                    visible: QGroundControl.settingsManager.appSettings.qLocaleLanguage.visible
                                }
                                FactComboBox {
                                    Layout.preferredWidth:  _comboFieldWidth
                                    fact:                   QGroundControl.settingsManager.appSettings.qLocaleLanguage
                                    indexModel:             false
                                    visible:                QGroundControl.settingsManager.appSettings.qLocaleLanguage.visible
                                }

                                QGCLabel {
                                    text:           qsTr("Color Scheme")
                                    visible: QGroundControl.settingsManager.appSettings.indoorPalette.visible
                                }
                                FactComboBox {
                                    Layout.preferredWidth:  _comboFieldWidth
                                    fact:                   QGroundControl.settingsManager.appSettings.indoorPalette
                                    indexModel:             false
                                    visible:                QGroundControl.settingsManager.appSettings.indoorPalette.visible
                                }

                                QGCLabel {
                                    text:       qsTr("Map Provider")
                                    width:      _labelWidth
                                }

                                QGCComboBox {
                                    id:             mapCombo
                                    model:          QGroundControl.mapEngineManager.mapProviderList
                                    Layout.preferredWidth:  _comboFieldWidth
                                    onActivated: {
                                        _mapProvider = textAt(index)
                                        QGroundControl.settingsManager.flightMapSettings.mapProvider.value=textAt(index)
                                        QGroundControl.settingsManager.flightMapSettings.mapType.value=QGroundControl.mapEngineManager.mapTypeList(textAt(index))[0]
                                    }
                                    Component.onCompleted: {
                                        var index = mapCombo.find(_mapProvider)
                                        if(index < 0) index = 0
                                        mapCombo.currentIndex = index
                                    }
                                }
                                QGCLabel {
                                    text:       qsTr("Map Type")
                                    width:      _labelWidth
                                }
                                QGCComboBox {
                                    id:             mapTypeCombo
                                    model:          QGroundControl.mapEngineManager.mapTypeList(_mapProvider)
                                    Layout.preferredWidth:  _comboFieldWidth
                                    onActivated: {
                                        _mapType = textAt(index)
                                        QGroundControl.settingsManager.flightMapSettings.mapType.value=textAt(index)
                                    }
                                    Component.onCompleted: {
                                        var index = mapTypeCombo.find(_mapType)
                                        if(index < 0) index = 0
                                        mapTypeCombo.currentIndex = index
                                    }
                                }

                                QGCLabel {
                                    text:                   qsTr("Stream GCS Position")
                                    visible:                _followTarget.visible
                                }
                                FactComboBox {
                                    Layout.preferredWidth:  _comboFieldWidth
                                    fact:                   _followTarget
                                    indexModel:             false
                                    visible:                _followTarget.visible
                                }
                                QGCLabel {
                                    text:                           qsTr("UI Scaling")
                                    visible:                        _appFontPointSize.visible
                                    Layout.alignment:               Qt.AlignVCenter
                                }
                                Item {
                                    width:                          _comboFieldWidth
                                    height:                         baseFontEdit.height * 1.5
                                    visible:                        _appFontPointSize.visible
                                    Layout.alignment:               Qt.AlignVCenter
                                    Row {
                                        spacing:                    ScreenTools.defaultFontPixelWidth
                                        anchors.verticalCenter:     parent.verticalCenter
                                        QGCButton {
                                            width:                  height
                                            height:                 baseFontEdit.height * 1.5
                                            text:                   "-"
                                            anchors.verticalCenter: parent.verticalCenter
                                            onClicked: {
                                                if (_appFontPointSize.value > _appFontPointSize.min) {
                                                    _appFontPointSize.value = _appFontPointSize.value - 1
                                                }
                                            }
                                        }
                                        QGCLabel {
                                            id:                     baseFontEdit
                                            width:                  ScreenTools.defaultFontPixelWidth * 6
                                            text:                   (QGroundControl.settingsManager.appSettings.appFontPointSize.value / ScreenTools.platformFontPointSize * 100).toFixed(0) + "%"
                                            horizontalAlignment:    Text.AlignHCenter
                                            anchors.verticalCenter: parent.verticalCenter
                                        }
                                        Text {

                                        }

                                        QGCButton {
                                            width:                  height
                                            height:                 baseFontEdit.height * 1.5
                                            text:                   "+"
                                            anchors.verticalCenter: parent.verticalCenter
                                            onClicked: {
                                                if (_appFontPointSize.value < _appFontPointSize.max) {
                                                    _appFontPointSize.value = _appFontPointSize.value + 1
                                                }
                                            }
                                        }
                                    }
                                }
                            }
                        }

                        Item {
                            id:                 miscColItem
                            anchors.margins:    _margins
                            anchors.left:       parent.left
                            anchors.right:      parent.right
                            anchors.top:        comboGridItem.bottom
                            anchors.topMargin:  ScreenTools.defaultFontPixelHeight
                            height:             miscCol.height

                            ColumnLayout {
                                id:                         miscCol
                                anchors.horizontalCenter:   parent.horizontalCenter
                                spacing:                    _margins

                                FactCheckBox {
                                    text:       qsTr("Use Vehicle Pairing")
                                    fact:       _usePairing
                                    visible:    _usePairing.visible && QGroundControl.supportsPairing
                                    property Fact _usePairing: QGroundControl.settingsManager.appSettings.usePairing
                                }

                                FactCheckBox {
                                    text:       qsTr("Mute all audio output")
                                    fact:       _audioMuted
                                    visible:    _audioMuted.visible
                                    property Fact _audioMuted: QGroundControl.settingsManager.appSettings.audioMuted
                                }

                                FactCheckBox {
                                    text:       qsTr("Save application data to SD Card")
                                    fact:       _androidSaveToSDCard
                                    visible:    _androidSaveToSDCard.visible
                                    property Fact _androidSaveToSDCard: QGroundControl.settingsManager.appSettings.androidSaveToSDCard
                                }

                                FactCheckBox {
                                    text:       qsTr("Check for Internet connection")
                                    fact:       _checkInternet
                                    visible:    _checkInternet && _checkInternet.visible
                                    property Fact _checkInternet: QGroundControl.settingsManager.appSettings.checkInternet
                                }

                                QGCCheckBox {
                                    id:         clearCheck
                                    text:       qsTr("Clear all settings on next start")
                                    checked:    false
                                    onClicked: {
                                        checked ? clearDialog.visible = true : QGroundControl.clearDeleteAllSettingsNextBoot()
                                    }
                                    MessageDialog {
                                        id:                 clearDialog
                                        visible:            false
                                        icon:               StandardIcon.Warning
                                        standardButtons:    StandardButton.Yes | StandardButton.No
                                        title:              qsTr("Clear Settings")
                                        text:               qsTr("All saved settings will be reset the next time you start %1. Is this really what you want?").arg(QGroundControl.appName)
                                        onYes: {
                                            QGroundControl.deleteAllSettingsNextBoot()
                                            clearDialog.visible = false
                                        }
                                        onNo: {
                                            clearCheck.checked  = false
                                            clearDialog.visible = false
                                        }
                                    }
                                }

                                // Check box to show/hide Remote ID submenu in App settings
                                FactCheckBox {
                                    text:       qsTr("Enable Remote ID")
                                    fact:       _remoteIDEnable
                                    visible:    _remoteIDEnable.visible
                                    property Fact _remoteIDEnable: QGroundControl.settingsManager.remoteIDSettings.enable
                                }
                            }
                        }

                        RowLayout {
                            id:                 pathRow
                            anchors.margins:    _margins
                            anchors.left:       parent.left
                            anchors.right:      parent.right
                            anchors.top:        miscColItem.bottom
                            visible:            _savePath.visible && !ScreenTools.isMobile

                            QGCLabel { text: qsTr("Application Load/Save Path") }
                            QGCTextField {
                                Layout.fillWidth:   true
                                readOnly:           true
                                text:               _savePath.rawValue === "" ? qsTr("<not set>") : _savePath.value
                            }
                            QGCButton {
                                text:       qsTr("Browse")
                                onClicked:  savePathBrowseDialog.openForLoad()
                                QGCFileDialog {
                                    id:             savePathBrowseDialog
                                    title:          qsTr("Choose the location to save/load files")
                                    folder:         _savePath.rawValue
                                    selectExisting: true
                                    selectFolder:   true
                                    onAcceptedForLoad: _savePath.rawValue = file
                                }
                            }
                        }
                    }

                    Item { width: 1; height: _margins; visible: telemetryLogSectionLabel.visible }
                    QGCLabel {
                        id:         telemetryLogSectionLabel
                        text:       qsTr("Telemetry Logs from Vehicle")
                        visible:    telemetryRect.visible
                    }
                    Rectangle {
                        id:                     telemetryRect
                        Layout.preferredHeight: loggingCol.height + (_margins * 2)
                        Layout.preferredWidth:  loggingCol.width + (_margins * 2)
                        color:                  qgcPal.windowShade
                        Layout.fillWidth:       true
                        visible:                promptSaveLog._telemetrySave.visible || logIfNotArmed._telemetrySaveNotArmed.visible || promptSaveCsv._saveCsvTelemetry.visible
                        ColumnLayout {
                            id:                         loggingCol
                            anchors.margins:            _margins
                            anchors.top:                parent.top
                            anchors.horizontalCenter:   parent.horizontalCenter
                            spacing:                    _margins
                            FactCheckBox {
                                id:         promptSaveLog
                                text:       qsTr("Save log after each flight")
                                fact:       _telemetrySave
                                visible:    _telemetrySave.visible
                                enabled:    !_disableAllDataPersistence
                                property Fact _telemetrySave: QGroundControl.settingsManager.appSettings.telemetrySave
                            }
                            FactCheckBox {
                                id:         logIfNotArmed
                                text:       qsTr("Save logs even if vehicle was not armed")
                                fact:       _telemetrySaveNotArmed
                                visible:    _telemetrySaveNotArmed.visible
                                enabled:    promptSaveLog.checked && !_disableAllDataPersistence
                                property Fact _telemetrySaveNotArmed: QGroundControl.settingsManager.appSettings.telemetrySaveNotArmed
                            }
                            FactCheckBox {
                                id:         promptSaveCsv
                                text:       qsTr("Save CSV log of telemetry data")
                                fact:       _saveCsvTelemetry
                                visible:    _saveCsvTelemetry.visible
                                enabled:    !_disableAllDataPersistence
                                property Fact _saveCsvTelemetry: QGroundControl.settingsManager.appSettings.saveCsvTelemetry
                            }
                        }
                    }

                    Item { width: 1; height: _margins; visible: autoConnectSectionLabel.visible }
                    QGCLabel {
                        id:         autoConnectSectionLabel
                        text:       qsTr("AutoConnect to the following devices")
                        visible:    QGroundControl.settingsManager.autoConnectSettings.visible
                    }
                    Rectangle {
                        Layout.preferredWidth:  autoConnectCol.width + (_margins * 2)
                        Layout.preferredHeight: autoConnectCol.height + (_margins * 2)
                        color:                  qgcPal.windowShade
                        visible:                autoConnectSectionLabel.visible
                        Layout.fillWidth:       true

                        ColumnLayout {
                            id:                 autoConnectCol
                            anchors.margins:    _margins
                            anchors.left:       parent.left
                            anchors.top:        parent.top
                            spacing:            _margins

                            RowLayout {
                                spacing: _margins

                                Repeater {
                                    id:     autoConnectRepeater
                                    model:  [ QGroundControl.settingsManager.autoConnectSettings.autoConnectPixhawk,
                                        QGroundControl.settingsManager.autoConnectSettings.autoConnectSiKRadio,
                                        QGroundControl.settingsManager.autoConnectSettings.autoConnectPX4Flow,
                                        QGroundControl.settingsManager.autoConnectSettings.autoConnectLibrePilot,
                                        QGroundControl.settingsManager.autoConnectSettings.autoConnectUDP,
                                        QGroundControl.settingsManager.autoConnectSettings.autoConnectRTKGPS,
                                        QGroundControl.settingsManager.autoConnectSettings.autoConnectZeroConf,
                                    ]

                                    property var names: [ qsTr("Pixhawk"), qsTr("SiK Radio"), qsTr("PX4 Flow"), qsTr("LibrePilot"), qsTr("UDP"), qsTr("RTK GPS"), qsTr("Zero-Conf") ]

                                    FactCheckBox {
                                        text:       autoConnectRepeater.names[index]
                                        fact:       modelData
                                        visible:    modelData.visible
                                    }
                                }
                            }

                            GridLayout {
                                Layout.fillWidth:   false
                                Layout.alignment:   Qt.AlignHCenter
                                columns:            2
                                visible:            !ScreenTools.isMobile
                                                    && QGroundControl.settingsManager.autoConnectSettings.autoConnectNmeaPort.visible
                                                    && QGroundControl.settingsManager.autoConnectSettings.autoConnectNmeaBaud.visible

                                QGCLabel {
                                    text: qsTr("NMEA GPS Device")
                                }
                                QGCComboBox {
                                    id:                     nmeaPortCombo
                                    Layout.preferredWidth:  _comboFieldWidth

                                    model:  ListModel {
                                    }

                                    onActivated: {
                                        if (index != -1) {
                                            QGroundControl.settingsManager.autoConnectSettings.autoConnectNmeaPort.value = textAt(index);
                                        }
                                    }
                                    Component.onCompleted: {
                                        model.append({text: gpsDisabled})
                                        model.append({text: gpsUdpPort})

                                        for (var i in QGroundControl.linkManager.serialPorts) {
                                            nmeaPortCombo.model.append({text:QGroundControl.linkManager.serialPorts[i]})
                                        }
                                        var index = nmeaPortCombo.find(QGroundControl.settingsManager.autoConnectSettings.autoConnectNmeaPort.valueString);
                                        nmeaPortCombo.currentIndex = index;
                                        if (QGroundControl.linkManager.serialPorts.length === 0) {
                                            nmeaPortCombo.model.append({text: "Serial <none available>"})
                                        }
                                    }
                                }

                                QGCLabel {
                                    visible:          nmeaPortCombo.currentText !== gpsUdpPort && nmeaPortCombo.currentText !== gpsDisabled
                                    text:             qsTr("NMEA GPS Baudrate")
                                }
                                QGCComboBox {
                                    visible:                nmeaPortCombo.currentText !== gpsUdpPort && nmeaPortCombo.currentText !== gpsDisabled
                                    id:                     nmeaBaudCombo
                                    Layout.preferredWidth:  _comboFieldWidth
                                    model:                  [1200, 2400, 4800, 9600, 19200, 38400, 57600, 115200, 230400, 460800, 921600]

                                    onActivated: {
                                        if (index != -1) {
                                            QGroundControl.settingsManager.autoConnectSettings.autoConnectNmeaBaud.value = textAt(index);
                                        }
                                    }
                                    Component.onCompleted: {
                                        var index = nmeaBaudCombo.find(QGroundControl.settingsManager.autoConnectSettings.autoConnectNmeaBaud.valueString);
                                        nmeaBaudCombo.currentIndex = index;
                                    }
                                }

                                QGCLabel {
                                    text:       qsTr("NMEA stream UDP port")
                                    visible:    nmeaPortCombo.currentText === gpsUdpPort
                                }
                                FactTextField {
                                    visible:                nmeaPortCombo.currentText === gpsUdpPort
                                    Layout.preferredWidth:  _valueFieldWidth
                                    fact:                   QGroundControl.settingsManager.autoConnectSettings.nmeaUdpPort
                                }
                            }
                        }
                    }

                    Item { width: 1; height: _margins; visible: rtkSectionLabel.visible }
                    QGCLabel {
                        id:         rtkSectionLabel
                        text:       qsTr("RTK GPS")
                        visible:    QGroundControl.settingsManager.rtkSettings.visible
                    }
                    Rectangle {
                        Layout.preferredHeight: rtkGrid.height + (_margins * 2)
                        Layout.preferredWidth:  rtkGrid.width + (_margins * 2)
                        color:                  qgcPal.windowShade
                        visible:                rtkSectionLabel.visible
                        Layout.fillWidth:       true

                        GridLayout {
                            id:                         rtkGrid
                            anchors.topMargin:          _margins
                            anchors.top:                parent.top
                            Layout.fillWidth:           true
                            anchors.horizontalCenter:   parent.horizontalCenter
                            columns:                    3

                            property var  rtkSettings:      QGroundControl.settingsManager.rtkSettings
                            property bool useFixedPosition: rtkSettings.useFixedBasePosition.rawValue
                            property real firstColWidth:    ScreenTools.defaultFontPixelWidth * 3

                            QGCRadioButton {
                                text:               qsTr("Perform Survey-In")
                                visible:            rtkGrid.rtkSettings.useFixedBasePosition.visible
                                checked:            rtkGrid.rtkSettings.useFixedBasePosition.value === false
                                Layout.columnSpan:  3
                                onClicked:          rtkGrid.rtkSettings.useFixedBasePosition.value = false
                            }

                            Item { width: rtkGrid.firstColWidth; height: 1 }
                            QGCLabel {
                                text:               rtkGrid.rtkSettings.surveyInAccuracyLimit.shortDescription
                                visible:            rtkGrid.rtkSettings.surveyInAccuracyLimit.visible
                                enabled:            !rtkGrid.useFixedPosition
                            }
                            FactTextField {
                                fact:               rtkGrid.rtkSettings.surveyInAccuracyLimit
                                visible:            rtkGrid.rtkSettings.surveyInAccuracyLimit.visible
                                enabled:            !rtkGrid.useFixedPosition
                                Layout.preferredWidth:  _valueFieldWidth
                            }

                            Item { width: rtkGrid.firstColWidth; height: 1 }
                            QGCLabel {
                                text:               rtkGrid.rtkSettings.surveyInMinObservationDuration.shortDescription
                                visible:            rtkGrid.rtkSettings.surveyInMinObservationDuration.visible
                                enabled:            !rtkGrid.useFixedPosition
                            }
                            FactTextField {
                                fact:               rtkGrid.rtkSettings.surveyInMinObservationDuration
                                visible:            rtkGrid.rtkSettings.surveyInMinObservationDuration.visible
                                enabled:            !rtkGrid.useFixedPosition
                                Layout.preferredWidth:  _valueFieldWidth
                            }

                            QGCRadioButton {
                                text:               qsTr("Use Specified Base Position")
                                visible:            rtkGrid.rtkSettings.useFixedBasePosition.visible
                                checked:            rtkGrid.rtkSettings.useFixedBasePosition.value === true
                                onClicked:          rtkGrid.rtkSettings.useFixedBasePosition.value = true
                                Layout.columnSpan:  3
                            }

                            Item { width: rtkGrid.firstColWidth; height: 1 }
                            QGCLabel {
                                text:               rtkGrid.rtkSettings.fixedBasePositionLatitude.shortDescription
                                visible:            rtkGrid.rtkSettings.fixedBasePositionLatitude.visible
                                enabled:            rtkGrid.useFixedPosition
                            }
                            FactTextField {
                                fact:               rtkGrid.rtkSettings.fixedBasePositionLatitude
                                visible:            rtkGrid.rtkSettings.fixedBasePositionLatitude.visible
                                enabled:            rtkGrid.useFixedPosition
                                Layout.fillWidth:   true
                            }

                            Item { width: rtkGrid.firstColWidth; height: 1 }
                            QGCLabel {
                                text:               rtkGrid.rtkSettings.fixedBasePositionLongitude.shortDescription
                                visible:            rtkGrid.rtkSettings.fixedBasePositionLongitude.visible
                                enabled:            rtkGrid.useFixedPosition
                            }
                            FactTextField {
                                fact:               rtkGrid.rtkSettings.fixedBasePositionLongitude
                                visible:            rtkGrid.rtkSettings.fixedBasePositionLongitude.visible
                                enabled:            rtkGrid.useFixedPosition
                                Layout.fillWidth:   true
                            }

                            Item { width: rtkGrid.firstColWidth; height: 1 }
                            QGCLabel {
                                text:           rtkGrid.rtkSettings.fixedBasePositionAltitude.shortDescription
                                visible:        rtkGrid.rtkSettings.fixedBasePositionAltitude.visible
                                enabled:        rtkGrid.useFixedPosition
                            }
                            FactTextField {
                                fact:               rtkGrid.rtkSettings.fixedBasePositionAltitude
                                visible:            rtkGrid.rtkSettings.fixedBasePositionAltitude.visible
                                enabled:            rtkGrid.useFixedPosition
                                Layout.fillWidth:   true
                            }

                            Item { width: rtkGrid.firstColWidth; height: 1 }
                            QGCLabel {
                                text:           rtkGrid.rtkSettings.fixedBasePositionAccuracy.shortDescription
                                visible:        rtkGrid.rtkSettings.fixedBasePositionAccuracy.visible
                                enabled:        rtkGrid.useFixedPosition
                            }
                            FactTextField {
                                fact:               rtkGrid.rtkSettings.fixedBasePositionAccuracy
                                visible:            rtkGrid.rtkSettings.fixedBasePositionAccuracy.visible
                                enabled:            rtkGrid.useFixedPosition
                                Layout.fillWidth:   true
                            }

                            Item { width: rtkGrid.firstColWidth; height: 1 }
                            QGCButton {
                                text:               qsTr("Save Current Base Position")
                                enabled:            QGroundControl.gpsRtk && QGroundControl.gpsRtk.valid.value
                                Layout.columnSpan:  2
                                onClicked: {
                                    rtkGrid.rtkSettings.fixedBasePositionLatitude.rawValue =    QGroundControl.gpsRtk.currentLatitude.rawValue
                                    rtkGrid.rtkSettings.fixedBasePositionLongitude.rawValue =   QGroundControl.gpsRtk.currentLongitude.rawValue
                                    rtkGrid.rtkSettings.fixedBasePositionAltitude.rawValue =    QGroundControl.gpsRtk.currentAltitude.rawValue
                                    rtkGrid.rtkSettings.fixedBasePositionAccuracy.rawValue =    QGroundControl.gpsRtk.currentAccuracy.rawValue
                                }
                            }
                        }
                    }

                    Item { width: 1; height: _margins; visible: adsbSectionLabel.visible }
                    QGCLabel {
                        id:         adsbSectionLabel
                        text:       qsTr("ADSB Server")
                        visible:    QGroundControl.settingsManager.adsbVehicleManagerSettings.visible
                    }
                    Rectangle {
                        Layout.preferredHeight: adsbGrid.y + adsbGrid.height + _margins
                        Layout.preferredWidth:  adsbGrid.width + (_margins * 2)
                        color:                  qgcPal.windowShade
                        visible:                adsbSectionLabel.visible
                        Layout.fillWidth:       true

                        QGCLabel {
                            id:                 warningLabel
                            anchors.margins:    _margins
                            anchors.top:        parent.top
                            anchors.left:       parent.left
                            anchors.right:      parent.right
                            font.pointSize:     ScreenTools.smallFontPointSize
                            wrapMode:           Text.WordWrap
                            text:               qsTr("Note: These setting are not meant for use with an ADSB transponder which is situated on the vehicle.")
                        }

                        GridLayout {
                            id:                         adsbGrid
                            anchors.topMargin:          _margins
                            anchors.top:                warningLabel.bottom
                            Layout.fillWidth:           true
                            anchors.horizontalCenter:   parent.horizontalCenter
                            columns:                    2

                            property var  adsbSettings:    QGroundControl.settingsManager.adsbVehicleManagerSettings

                            FactCheckBox {
                                text:                   adsbGrid.adsbSettings.adsbServerConnectEnabled.shortDescription
                                fact:                   adsbGrid.adsbSettings.adsbServerConnectEnabled
                                visible:                adsbGrid.adsbSettings.adsbServerConnectEnabled.visible
                                Layout.columnSpan:      2
                            }

                            QGCLabel {
                                text:               adsbGrid.adsbSettings.adsbServerHostAddress.shortDescription
                                visible:            adsbGrid.adsbSettings.adsbServerHostAddress.visible
                            }
                            FactTextField {
                                fact:                   adsbGrid.adsbSettings.adsbServerHostAddress
                                visible:                adsbGrid.adsbSettings.adsbServerHostAddress.visible
                                Layout.fillWidth:       true
                            }

                            QGCLabel {
                                text:               adsbGrid.adsbSettings.adsbServerPort.shortDescription
                                visible:            adsbGrid.adsbSettings.adsbServerPort.visible
                            }
                            FactTextField {
                                fact:                   adsbGrid.adsbSettings.adsbServerPort
                                visible:                adsbGrid.adsbSettings.adsbServerPort.visible
                                Layout.preferredWidth:  _valueFieldWidth
                            }
                        }
                    }

                    Item { width: 1; height: _margins; visible: brandImageSectionLabel.visible }
                    QGCLabel {
                        id:         brandImageSectionLabel
                        text:       qsTr("Brand Image")
                        visible:    QGroundControl.settingsManager.brandImageSettings.visible && !ScreenTools.isMobile
                    }
                    Rectangle {
                        Layout.preferredWidth:  brandImageGrid.width + (_margins * 2)
                        Layout.preferredHeight: brandImageGrid.height + (_margins * 2)
                        Layout.fillWidth:       true
                        color:                  qgcPal.windowShade
                        visible:                brandImageSectionLabel.visible

                        GridLayout {
                            id:                 brandImageGrid
                            anchors.margins:    _margins
                            anchors.top:        parent.top
                            anchors.left:       parent.left
                            anchors.right:      parent.right
                            columns:            3

                            QGCLabel {
                                text:           qsTr("Indoor Image")
                                visible:        _userBrandImageIndoor.visible
                            }
                            QGCTextField {
                                readOnly:           true
                                Layout.fillWidth:   true
                                text:               _userBrandImageIndoor.valueString.replace("file:///","")
                            }
                            QGCButton {
                                text:       qsTr("Browse")
                                onClicked:  userBrandImageIndoorBrowseDialog.openForLoad()
                                QGCFileDialog {
                                    id:                 userBrandImageIndoorBrowseDialog
                                    title:              qsTr("Choose custom brand image file")
                                    folder:             _userBrandImageIndoor.rawValue.replace("file:///","")
                                    selectExisting:     true
                                    selectFolder:       false
                                    onAcceptedForLoad:  _userBrandImageIndoor.rawValue = "file:///" + file
                                }
                            }

                            QGCLabel {
                                text:       qsTr("Outdoor Image")
                                visible:    _userBrandImageOutdoor.visible
                            }
                            QGCTextField {
                                readOnly:           true
                                Layout.fillWidth:   true
                                text:                _userBrandImageOutdoor.valueString.replace("file:///","")
                            }
                            QGCButton {
                                text:       qsTr("Browse")
                                onClicked:  userBrandImageOutdoorBrowseDialog.openForLoad()
                                QGCFileDialog {
                                    id:                 userBrandImageOutdoorBrowseDialog
                                    title:              qsTr("Choose custom brand image file")
                                    folder:             _userBrandImageOutdoor.rawValue.replace("file:///","")
                                    selectExisting:     true
                                    selectFolder:       false
                                    onAcceptedForLoad:  _userBrandImageOutdoor.rawValue = "file:///" + file
                                }
                            }
                            QGCButton {
                                text:               qsTr("Reset Default Brand Image")
                                Layout.columnSpan:  3
                                Layout.alignment:   Qt.AlignHCenter
                                onClicked:  {
                                    _userBrandImageIndoor.rawValue = ""
                                    _userBrandImageOutdoor.rawValue = ""
                                }
                            }
                        }
                    }

                    Item { width: 1; height: _margins }
                    QGCLabel {
                        text:               qsTr("%1 Version").arg(QGroundControl.appName)
                        Layout.alignment:   Qt.AlignHCenter
                    }
                    QGCLabel {
                        text:               QGroundControl.qgcVersion
                        Layout.alignment:   Qt.AlignHCenter
                    }
                } // settingsColumn
            }
    }
}
