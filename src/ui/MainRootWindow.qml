/****************************************************************************
 *
 * (c) 2009-2020 QGROUNDCONTROL PROJECT <http://www.qgroundcontrol.org>
 *
 * QGroundControl is licensed according to the terms in the file
 * COPYING.md in the root of the source code directory.
 *
 ****************************************************************************/

import QtQuick          2.11
import QtQuick.Controls 2.4
import QtQuick.Dialogs  1.3
import QtQuick.Layouts  1.11
import QtQuick.Window   2.11

import QGroundControl               1.0
import QGroundControl.Palette       1.0
import QGroundControl.Controls      1.0
import QGroundControl.ScreenTools   1.0
import QGroundControl.FlightDisplay 1.0
import QGroundControl.FlightMap     1.0

/// @brief Native QML top level window
/// All properties defined here are visible to all QML pages.
ApplicationWindow {
    id:             mainWindow
    minimumWidth:   ScreenTools.isMobile ? Screen.width  : Math.min(ScreenTools.defaultFontPixelWidth * 100, Screen.width)
    minimumHeight:  ScreenTools.isMobile ? Screen.height : Math.min(ScreenTools.defaultFontPixelWidth * 50, Screen.height)
    visible:        true

    Component.onCompleted: {
        //-- Full screen on mobile or tiny screens
        if (ScreenTools.isMobile || Screen.height / ScreenTools.realPixelDensity < 120) {
            mainWindow.showFullScreen()
        } else {
            width   = ScreenTools.isMobile ? Screen.width  : Math.min(250 * Screen.pixelDensity, Screen.width)
            height  = ScreenTools.isMobile ? Screen.height : Math.min(150 * Screen.pixelDensity, Screen.height)
        }

        // Start the sequence of first run prompt(s)
        firstRunPromptManager.nextPrompt()
    }

    QtObject {
        id: firstRunPromptManager

        property var currentDialog:     null
        property var rgPromptIds:       QGroundControl.corePlugin.firstRunPromptsToShow()
        property int nextPromptIdIndex: 0

        function clearNextPromptSignal() {
            if (currentDialog) {
                currentDialog.closed.disconnect(nextPrompt)
            }
        }

        function nextPrompt() {
            if (nextPromptIdIndex < rgPromptIds.length) {
                var component = Qt.createComponent(QGroundControl.corePlugin.firstRunPromptResource(rgPromptIds[nextPromptIdIndex]));
                currentDialog = component.createObject(mainWindow)
                currentDialog.closed.connect(nextPrompt)
                currentDialog.open()
                nextPromptIdIndex++
            } else {
                currentDialog = null
                showPreFlightChecklistIfNeeded()
            }
        }
    }

    property var                _rgPreventViewSwitch:       [ false ]

    readonly property real      _topBottomMargins:          ScreenTools.defaultFontPixelHeight * 0.5

    //-------------------------------------------------------------------------
    //-- Global Scope Variables

    QtObject {
        id: globals

        readonly property var       activeVehicle:                  QGroundControl.multiVehicleManager.activeVehicle
        readonly property real      defaultTextHeight:              ScreenTools.defaultFontPixelHeight
        readonly property real      defaultTextWidth:               ScreenTools.defaultFontPixelWidth
        readonly property var       planMasterControllerFlyView:    flightView.planController
        readonly property var       guidedControllerFlyView:        flightView.guidedController

        property var                planMasterControllerPlanView:   null
        property var                currentPlanMissionItem:         planMasterControllerPlanView ? planMasterControllerPlanView.missionController.currentPlanViewItem : null

        // Property to manage RemoteID quick acces to settings page
        property bool               commingFromRIDIndicator:        false
    }

    /// Default color palette used throughout the UI
    QGCPalette { id: qgcPal; colorGroupEnabled: true }

    //-------------------------------------------------------------------------
    //-- Actions

    signal armVehicleRequest
    signal forceArmVehicleRequest
    signal disarmVehicleRequest
    signal vtolTransitionToFwdFlightRequest
    signal vtolTransitionToMRFlightRequest
    signal showPreFlightChecklistIfNeeded

    //-------------------------------------------------------------------------
    //-- Global Scope Functions

    /// Prevent view switching
    function pushPreventViewSwitch() {
        _rgPreventViewSwitch.push(true)
    }

    /// Allow view switching
    function popPreventViewSwitch() {
        if (_rgPreventViewSwitch.length == 1) {
            console.warn("mainWindow.popPreventViewSwitch called when nothing pushed")
            return
        }
        _rgPreventViewSwitch.pop()
    }

    /// @return true: View switches are not currently allowed
    function preventViewSwitch() {
        return _rgPreventViewSwitch[_rgPreventViewSwitch.length - 1]
    }

    function viewSwitch(currentToolbar) {
        toolDrawer.visible      = false
        toolDrawer.toolSource   = ""
        flightView.visible      = false
        planView.visible        = false
        toolbar.currentToolbar  = currentToolbar
    }

    function showFlyView() {
        if (!flightView.visible) {
            mainWindow.showPreFlightChecklistIfNeeded()
        }
        viewSwitch(toolbar.flyViewToolbar)
        flightView.visible = true
    }

    function showPlanView() {
        viewSwitch(toolbar.planViewToolbar)
        planView.visible = true
    }

    function showTool(toolTitle, toolSource, toolIcon) {
        toolDrawer.backIcon     = flightView.visible ? "/qmlimages/PaperPlane.svg" : "/qmlimages/Plan.svg"
        toolDrawer.toolTitle    = toolTitle
        toolDrawer.toolSource   = toolSource
        toolDrawer.toolIcon     = toolIcon
        toolDrawer.visible      = true
    }

    function showAnalyzeTool() {
        showTool(qsTr("Analyze Tools"), "AnalyzeView.qml", "/qmlimages/Analyze.svg")
    }

    function showSetupTool() {
        showTool(qsTr("Vehicle Setup"), "SetupView.qml", "/qmlimages/Gears.svg")
    }

    function showSettingsTool() {
        showTool(qsTr("Application Settings"), "AppSettings.qml", "/res/QGCLogoWhite")
    }

    //-------------------------------------------------------------------------
    //-- Global simple message dialog

    function showMessageDialog(dialogTitle, dialogText, buttons = StandardButton.Ok, acceptFunction = null) {
        simpleMessageDialogComponent.createObject(mainWindow, { title: dialogTitle, text: dialogText, buttons: buttons, acceptFunction: acceptFunction }).open()
    }

    // This variant is only meant to be called by QGCApplication
    function _showMessageDialog(dialogTitle, dialogText) {
        showMessageDialog(dialogTitle, dialogText)
    }

    Component {
        id: simpleMessageDialogComponent

        QGCSimpleMessageDialog {
        }
    }

    /// Saves main window position and size
    MainWindowSavedState {
        window: mainWindow
    }

    property bool _forceClose: false

    function finishCloseProcess() {
        console.log("stopping watch")
        QGroundControl.airlinkManager.stopWatchdog()
        QGroundControl.airlinkManager.terminateASB()
        QGroundControl.airlinkManager.setPortToInitial()
        console.log("watch stopped")
        _forceClose = true
        // For some reason on the Qml side Qt doesn't automatically disconnect a signal when an object is destroyed.
        // So we have to do it ourselves otherwise the signal flows through on app shutdown to an object which no longer exists.
        firstRunPromptManager.clearNextPromptSignal()
        QGroundControl.linkManager.shutdown()
        QGroundControl.videoManager.stopVideo();
        mainWindow.close()
    }

    // On attempting an application close we check for:
    //  Unsaved missions - then
    //  Pending parameter writes - then
    //  Active connections

    property string closeDialogTitle: qsTr("Close %1").arg(QGroundControl.appName)

    function checkForUnsavedMission() {
        if (globals.planMasterControllerPlanView && globals.planMasterControllerPlanView.dirty) {
            showMessageDialog(closeDialogTitle,
                              qsTr("You have a mission edit in progress which has not been saved/sent. If you close you will lose changes. Are you sure you want to close?"),
                              StandardButton.Yes | StandardButton.No,
                              function() { checkForPendingParameterWrites() })
        } else {
            checkForPendingParameterWrites()
        }
    }

    function checkForPendingParameterWrites() {
        for (var index=0; index<QGroundControl.multiVehicleManager.vehicles.count; index++) {
            if (QGroundControl.multiVehicleManager.vehicles.get(index).parameterManager.pendingWrites) {
                mainWindow.showMessageDialog(closeDialogTitle,
                    qsTr("You have pending parameter updates to a vehicle. If you close you will lose changes. Are you sure you want to close?"),
                    StandardButton.Yes | StandardButton.No,
                    function() { checkForActiveConnections() })
                return
            }
        }
        checkForActiveConnections()
    }

    function checkForActiveConnections() {
        if (QGroundControl.multiVehicleManager.activeVehicle) {
            mainWindow.showMessageDialog(closeDialogTitle,
                qsTr("There are still active connections to vehicles. Are you sure you want to exit?"),
                StandardButton.Yes | StandardButton.No,
                function() { finishCloseProcess() })
        } else {
            finishCloseProcess()
        }
    }

    onClosing: {
        if (!_forceClose) {
            close.accepted = false
            checkForUnsavedMission()
        }
    }

    //-------------------------------------------------------------------------
    /// Main, full window background (Fly View)
    background: Item {
        id:             rootBackground
        anchors.fill:   parent
    }

    //-------------------------------------------------------------------------
    /// Toolbar
    header: MainToolBar {
        id:         toolbar
        height:     ScreenTools.toolbarHeight
        visible:    !(QGroundControl.videoManager.fullScreen && flightView.visible)
    }

    footer: LogReplayStatusBar {
        visible: QGroundControl.settingsManager.flyViewSettings.showLogReplayStatusBar.rawValue
    }

    function showToolSelectDialog() {
        if (!mainWindow.preventViewSwitch()) {
            toolSelectDialogComponent.createObject(mainWindow).open()
        }
    }

    Component {
        id: toolSelectDialogComponent

        QGCPopupDialog {
            id:         toolSelectDialog
            title:      qsTr("Select Tool")
            buttons:    StandardButton.Close

            property real _toolButtonHeight:    ScreenTools.defaultFontPixelHeight * 3
            property real _margins:             ScreenTools.defaultFontPixelWidth

            ColumnLayout {
                width:  innerLayout.width + (toolSelectDialog._margins * 2)
                height: innerLayout.height + (toolSelectDialog._margins * 2)

                ColumnLayout {
                    id:             innerLayout
                    Layout.margins: toolSelectDialog._margins
                    spacing:        ScreenTools.defaultFontPixelWidth

                    SubMenuButton {
                        id:                 setupButton
                        height:             toolSelectDialog._toolButtonHeight
                        Layout.fillWidth:   true
                        text:               qsTr("Vehicle Setup")
                        imageColor:         qgcPal.text
                        imageResource:      "/qmlimages/Gears.svg"
                        onClicked: {
                            if (!mainWindow.preventViewSwitch()) {
                                toolSelectDialog.close()
                                mainWindow.showSetupTool()
                            }
                        }
                    }

                    SubMenuButton {
                        id:                 analyzeButton
                        height:             toolSelectDialog._toolButtonHeight
                        Layout.fillWidth:   true
                        text:               qsTr("Analyze Tools")
                        imageResource:      "/qmlimages/Analyze.svg"
                        imageColor:         qgcPal.text
                        visible:            QGroundControl.corePlugin.showAdvancedUI
                        onClicked: {
                            if (!mainWindow.preventViewSwitch()) {
                                toolSelectDialog.close()
                                mainWindow.showAnalyzeTool()
                            }
                        }
                    }

                    SubMenuButton {
                        id:                 settingsButton
                        height:             toolSelectDialog._toolButtonHeight
                        Layout.fillWidth:   true
                        text:               qsTr("Application Settings")
                        imageResource:      "/res/QGCLogoFull"
                        imageColor:         "transparent"
                        visible:            !QGroundControl.corePlugin.options.combineSettingsAndSetup
                        onClicked: {
                            if (!mainWindow.preventViewSwitch()) {
                                toolSelectDialog.close()
                                mainWindow.showSettingsTool()
                            }
                        }
                    }

                    ColumnLayout {
                        width:                  innerLayout.width
                        spacing:                0
                        Layout.alignment:       Qt.AlignHCenter

                        QGCLabel {
                            id:                     versionLabel
                            text:                   qsTr("%1 Version").arg(QGroundControl.appName)
                            font.pointSize:         ScreenTools.smallFontPointSize
                            wrapMode:               QGCLabel.WordWrap
                            Layout.maximumWidth:    parent.width
                            Layout.alignment:       Qt.AlignHCenter
                        }

                        QGCLabel {
                            text:                   QGroundControl.qgcVersion
                            font.pointSize:         ScreenTools.smallFontPointSize
                            wrapMode:               QGCLabel.WrapAnywhere
                            Layout.maximumWidth:    parent.width
                            Layout.alignment:       Qt.AlignHCenter

                            QGCMouseArea {
                                id:                 easterEggMouseArea
                                anchors.topMargin:  -versionLabel.height
                                anchors.fill:       parent

                                onClicked: {
                                    if (mouse.modifiers & Qt.ControlModifier) {
                                        QGroundControl.corePlugin.showTouchAreas = !QGroundControl.corePlugin.showTouchAreas
                                        showTouchAreasNotification.open()
                                    } else if (ScreenTools.isMobile || mouse.modifiers & Qt.ShiftModifier) {
                                        if(!QGroundControl.corePlugin.showAdvancedUI) {
                                            advancedModeOnConfirmation.open()
                                        } else {
                                            advancedModeOffConfirmation.open()
                                        }
                                    }
                                }

                                // This allows you to change this on mobile
                                onPressAndHold: {
                                    QGroundControl.corePlugin.showTouchAreas = !QGroundControl.corePlugin.showTouchAreas
                                    showTouchAreasNotification.open()
                                }

                                MessageDialog {
                                    id:                 showTouchAreasNotification
                                    title:              qsTr("Debug Touch Areas")
                                    text:               qsTr("Touch Area display toggled")
                                    standardButtons:    StandardButton.Ok
                                }

                                MessageDialog {
                                    id:                 advancedModeOnConfirmation
                                    title:              qsTr("Advanced Mode")
                                    text:               QGroundControl.corePlugin.showAdvancedUIMessage
                                    standardButtons:    StandardButton.Yes | StandardButton.No
                                    onYes: {
                                        QGroundControl.corePlugin.showAdvancedUI = true
                                        advancedModeOnConfirmation.close()
                                    }
                                }

                                MessageDialog {
                                    id:                 advancedModeOffConfirmation
                                    title:              qsTr("Advanced Mode")
                                    text:               qsTr("Turn off Advanced Mode?")
                                    standardButtons:    StandardButton.Yes | StandardButton.No
                                    onYes: {
                                        QGroundControl.corePlugin.showAdvancedUI = false
                                        advancedModeOffConfirmation.close()
                                    }
                                }
                            }
                        }
                    }
                }
            }
        }
    }


    FlyView {
        id:             flightView
        anchors.fill:   parent
    }

    PlanView {
        id:             planView
        anchors.fill:   parent
        visible:        false
    }

    Drawer {
        id:             toolDrawer
        width:          mainWindow.width
        height:         mainWindow.height
        edge:           Qt.LeftEdge
        dragMargin:     0
        closePolicy:    Drawer.NoAutoClose
        interactive:    false
        visible:        false

        property alias backIcon:    backIcon.source
        property alias toolTitle:   toolbarDrawerText.text
        property alias toolSource:  toolDrawerLoader.source
        property alias toolIcon:    toolIcon.source

        // Unload the loader only after closed, otherwise we will see a "blank" loader in the meantime
        onClosed: {
            toolDrawer.toolSource = ""
        }
        
        Rectangle {
            id:             toolDrawerToolbar
            anchors.left:   parent.left
            anchors.right:  parent.right
            anchors.top:    parent.top
            height:         ScreenTools.toolbarHeight
            color:          qgcPal.toolbarBackground

            RowLayout {
                anchors.leftMargin: ScreenTools.defaultFontPixelWidth
                anchors.left:       parent.left
                anchors.top:        parent.top
                anchors.bottom:     parent.bottom
                spacing:            ScreenTools.defaultFontPixelWidth

                QGCColoredImage {
                    id:                     backIcon
                    width:                  ScreenTools.defaultFontPixelHeight * 2
                    height:                 ScreenTools.defaultFontPixelHeight * 2
                    fillMode:               Image.PreserveAspectFit
                    mipmap:                 true
                    color:                  qgcPal.text
                }

                QGCLabel {
                    id:     backTextLabel
                    text:   qsTr("Back")
                }

                QGCLabel {
                    font.pointSize: ScreenTools.largeFontPointSize
                    text:           "<"
                }

                QGCColoredImage {
                    id:                     toolIcon
                    width:                  ScreenTools.defaultFontPixelHeight * 2
                    height:                 ScreenTools.defaultFontPixelHeight * 2
                    fillMode:               Image.PreserveAspectFit
                    mipmap:                 true
                    color:                  qgcPal.text
                }

                QGCLabel {
                    id:             toolbarDrawerText
                    font.pointSize: ScreenTools.largeFontPointSize
                }
            }

            QGCMouseArea {
                anchors.top:        parent.top
                anchors.bottom:     parent.bottom
                x:                  parent.mapFromItem(backIcon, backIcon.x, backIcon.y).x
                width:              (backTextLabel.x + backTextLabel.width) - backIcon.x
                onClicked: {
                    toolDrawer.visible      = false
                }
            }
        }

        Loader {
            id:             toolDrawerLoader
            anchors.left:   parent.left
            anchors.right:  parent.right
            anchors.top:    toolDrawerToolbar.bottom
            anchors.bottom: parent.bottom

            Connections {
                target:                 toolDrawerLoader.item
                ignoreUnknownSignals:   true
                onPopout:               toolDrawer.visible = false
            }
        }
    }

    //-------------------------------------------------------------------------
    //-- Critical Vehicle Message Popup

    function showCriticalVehicleMessage(message) {
        indicatorPopup.close()
        if (criticalVehicleMessagePopup.visible || QGroundControl.videoManager.fullScreen) {
            // We received additional wanring message while an older warning message was still displayed.
            // When the user close the older one drop the message indicator tool so they can see the rest of them.
            criticalVehicleMessagePopup.dropMessageIndicatorOnClose = true
        } else {
            criticalVehicleMessagePopup.criticalVehicleMessage      = message
            criticalVehicleMessagePopup.dropMessageIndicatorOnClose = false
            criticalVehicleMessagePopup.open()
        }
    }

    Popup {
        id:                 criticalVehicleMessagePopup
        y:                  ScreenTools.defaultFontPixelHeight
        x:                  Math.round((mainWindow.width - width) * 0.5)
        width:              mainWindow.width  * 0.55
        height:             criticalVehicleMessageText.contentHeight + ScreenTools.defaultFontPixelHeight * 2
        modal:              false
        focus:              true
        closePolicy:        Popup.CloseOnEscape

        property alias  criticalVehicleMessage:        criticalVehicleMessageText.text
        property bool   dropMessageIndicatorOnClose:   false

        background: Rectangle {
            anchors.fill:   parent
            color:          qgcPal.alertBackground
            radius:         ScreenTools.defaultFontPixelHeight * 0.5
            border.color:   qgcPal.alertBorder
            border.width:   2

            Rectangle {
                anchors.horizontalCenter:   parent.horizontalCenter
                anchors.top:                parent.top
                anchors.topMargin:          -(height / 2)
                color:                      qgcPal.alertBackground
                radius:                     ScreenTools.defaultFontPixelHeight * 0.25
                border.color:               qgcPal.alertBorder
                border.width:               1
                width:                      vehicleWarningLabel.contentWidth + _margins
                height:                     vehicleWarningLabel.contentHeight + _margins

                property real _margins: ScreenTools.defaultFontPixelHeight * 0.25

                QGCLabel {
                    id:                 vehicleWarningLabel
                    anchors.centerIn:   parent
                    text:               qsTr("Vehicle Error")
                    font.pointSize:     ScreenTools.smallFontPointSize
                    color:              qgcPal.alertText
                }
            }

            Rectangle {
                id:                         additionalErrorsIndicator
                anchors.horizontalCenter:   parent.horizontalCenter
                anchors.bottom:             parent.bottom
                anchors.bottomMargin:       -(height / 2)
                color:                      qgcPal.alertBackground
                radius:                     ScreenTools.defaultFontPixelHeight * 0.25
                border.color:               qgcPal.alertBorder
                border.width:               1
                width:                      additionalErrorsLabel.contentWidth + _margins
                height:                     additionalErrorsLabel.contentHeight + _margins
                visible:                    criticalVehicleMessagePopup.dropMessageIndicatorOnClose

                property real _margins: ScreenTools.defaultFontPixelHeight * 0.25

                QGCLabel {
                    id:                 additionalErrorsLabel
                    anchors.centerIn:   parent
                    text:               qsTr("Additional errors received")
                    font.pointSize:     ScreenTools.smallFontPointSize
                    color:              qgcPal.alertText
                }
            }
        }

        QGCLabel {
            id:                 criticalVehicleMessageText
            width:              criticalVehicleMessagePopup.width - ScreenTools.defaultFontPixelHeight
            anchors.centerIn:   parent
            wrapMode:           Text.WordWrap
            color:              qgcPal.alertText
            textFormat:         TextEdit.RichText
        }

        MouseArea {
            anchors.fill: parent
            onClicked: {
                criticalVehicleMessagePopup.close()
                if (criticalVehicleMessagePopup.dropMessageIndicatorOnClose) {
                    criticalVehicleMessagePopup.dropMessageIndicatorOnClose = false;
                    QGroundControl.multiVehicleManager.activeVehicle.resetErrorLevelMessages();
                    toolbar.dropMessageIndicatorTool();
                }
            }
        }
    }

    //-------------------------------------------------------------------------
    //-- Indicator Popups

    function showIndicatorPopup(item, dropItem, dim = true) {
        indicatorPopup.currentIndicator = dropItem
        indicatorPopup.currentItem = item
        indicatorPopup.dim = dim
        indicatorPopup.open()
    }

    function hideIndicatorPopup() {
        indicatorPopup.close()
        indicatorPopup.currentItem = null
        indicatorPopup.currentIndicator = null
    }

    Popup {
        id:             indicatorPopup
        padding:        ScreenTools.defaultFontPixelWidth * 0.75
        modal:          true
        focus:          true
        dim:            false
        closePolicy:    Popup.CloseOnEscape | Popup.CloseOnPressOutside
        property var    currentItem:        null
        property var    currentIndicator:   null
        background: Rectangle {
            width:  loader.width
            height: loader.height
            color:  Qt.rgba(0,0,0,0)
        }
        Loader {
            id:             loader
            onLoaded: {
                var centerX = mainWindow.contentItem.mapFromItem(indicatorPopup.currentItem, 0, 0).x - (loader.width * 0.5)
                if((centerX + indicatorPopup.width) > (mainWindow.width - ScreenTools.defaultFontPixelWidth)) {
                    centerX = mainWindow.width - indicatorPopup.width - ScreenTools.defaultFontPixelWidth
                }
                indicatorPopup.x = centerX
            }
        }
        onOpened: {
            loader.sourceComponent = indicatorPopup.currentIndicator
        }
        onClosed: {
            loader.sourceComponent = null
            indicatorPopup.currentIndicator = null
        }
    }

    // We have to create the popup windows for the Analyze pages here so that the creation context is rooted
    // to mainWindow. Otherwise if they are rooted to the AnalyzeView itself they will die when the analyze viewSwitch
    // closes.

    function createWindowedPage(title, source) {
        var windowedPage = windowedAnalyzePage.createObject(mainWindow)
        windowedPage.title = title
        windowedPage.source = source
    }

    Component {
        id: windowedAnalyzePage

        Window {
            width:      ScreenTools.defaultFontPixelWidth  * 100
            height:     ScreenTools.defaultFontPixelHeight * 40
            visible:    true

            property alias source: loader.source

            Rectangle {
                color:          QGroundControl.globalPalette.window
                anchors.fill:   parent

                Loader {
                    id:             loader
                    anchors.fill:   parent
                    onLoaded:       item.popped = true
                }
            }

            onClosing: {
                visible = false
                source = ""
            }
        }
    }

    //-------------------------------------------------------------------------
    //-- Central failsafe warning
    //-------------------------------------------------------------------------

    Popup {
        id:                 failsafeWarningPopup
        parent:             Overlay.overlay
        anchors.centerIn:   Overlay.overlay
        width:              Math.min(mainWindow.width * 0.6, ScreenTools.defaultFontPixelWidth * 50)
        padding:            ScreenTools.defaultFontPixelWidth * 1.5
        modal:              false
        focus:              false
        dim:                false
        closePolicy:        Popup.NoAutoClose   // закрывается только по Dismiss

        property string warningText: ""

        background: Rectangle {
            color:          Qt.rgba(0.80, 0.10, 0.10, 0.85)   // красный, слегка полупрозрачный
            border.color:   "white"
            border.width:   1
            radius:         ScreenTools.defaultFontPixelHeight * 0.5
        }

        contentItem: Column {
            id:                 warningColumn
            width:              failsafeWarningPopup.width
                                - failsafeWarningPopup.leftPadding
                                - failsafeWarningPopup.rightPadding
            spacing:            ScreenTools.defaultFontPixelHeight * 0.5

            QGCLabel {
                width:              parent.width
                text:               qsTr("Vehicle Failsafe")
                font.pointSize:     ScreenTools.defaultFontPointSize
                font.bold:          true
                color:              "white"
                horizontalAlignment: Text.AlignHCenter
                wrapMode:           Text.WordWrap
            }

            QGCLabel {
                width:              parent.width
                text:               failsafeWarningPopup.warningText
                font.pointSize:     ScreenTools.smallFontPointSize
                wrapMode:           Text.WordWrap
                color:              "white"
                horizontalAlignment: Text.AlignHCenter
            }

            QGCButton {
                anchors.horizontalCenter: parent.horizontalCenter
                text:               qsTr("Dismiss")
                onClicked:          failsafeWarningPopup.close()
            }
        }

        function showFailsafeWarning(text) {
            failsafeWarningPopup.warningText = text && text.length ? text : qsTr("Vehicle is in failsafe mode")
            if (!failsafeWarningPopup.visible) {
                failsafeWarningPopup.open()
            }
        }

        Connections {
            target: QGroundControl.multiVehicleManager
            function onActiveVehicleChanged() {
                if (failsafeWarningPopup.visible
                        && (!QGroundControl.multiVehicleManager.activeVehicle
                            || !QGroundControl.multiVehicleManager.activeVehicle.failsafe)) {
                    failsafeWarningPopup.close()
                }
            }
        }
    }

    Connections {
        target: QGroundControl.multiVehicleManager.activeVehicle
        ignoreUnknownSignals: true

        function onTextMessageReceived(uasid, componentid, severity, text, description) {
            const isFailsafe = text.toLowerCase().indexOf("failsafe") !== -1;

            if (isFailsafe) {
                const isCleared = text.toLowerCase().indexOf("cleared") !== -1;
                if (isCleared) {
                    showSuccessNotification(qsTr("Failsafe Cleared"), text);
                } else {
                    showErrorNotification(qsTr("Failsafe"), text);
                    failsafeWarningPopup.showFailsafeWarning(text)
                }
                return;
            }

            if (severity > 4) {
                return;
            } else if (severity === 4) {
                showWarningNotification(qsTr("ArduPilot"), text);
            } else {
                showErrorNotification(qsTr("ArduPilot"), text);
            }
        }

        function onSystemStatusChanged() {
            const v = QGroundControl.multiVehicleManager.activeVehicle
            if (!v) {
                return;
            }
            if (v.systemStatus === 5) {
                failsafeWarningPopup.showFailsafeWarning(qsTr("System Status Critical: Vehicle may have entered failsafe mode"));
            }
            else if (v.systemStatus === 6) {
                failsafeWarningPopup.showFailsafeWarning(qsTr("System Status Emergency: Vehicle may have entered failsafe mode"));
            } else {
                failsafeWarningPopup.close();
            }
        }
    }

    //-------------------------------------------------------------------------
    //-- Notification system
    //-------------------------------------------------------------------------

    property int           _notificationIdCounter: 0
    readonly property int  _notificationMaxVisible: 5
    readonly property real _notificationButtonSize:  ScreenTools.defaultFontPixelWidth * 6
    readonly property real _notificationEdgeMargin:  ScreenTools.defaultFontPixelWidth
    ListModel { id: notificationModel }

    readonly property int _notificationHistoryMax: 1000
    property       int    _notificationUnreadCount: 0
    property       bool   _notificationHistoryOpen: false
    ListModel { id: notificationHistoryModel }

    Timer {
        id: notificationExpiryTimer
        interval: 100
        repeat:   true
        running:  notificationModel.count > 0
        onTriggered: _pruneExpiredNotifications()
    }

    function _indexOf(nid) {
        for (let i = 0; i < notificationModel.count; i++)
            if (notificationModel.get(i).nid === nid) return i
        return -1
    }

    function _pruneExpiredNotifications() {
        const now = Date.now()
        for (let i = notificationModel.count - 1; i >= 0; i--) {
            const n = notificationModel.get(i)
            if (n.hoverStartedAt === 0 && n.expiresAt > 0 && now >= n.expiresAt)
                notificationModel.remove(i)
        }
    }

    function showNotification(title, text, severity, timeout) {
        const sev = severity || "info"
        const to  = (timeout === undefined) ? 5000 : timeout

        while (notificationModel.count >= _notificationMaxVisible)
            notificationModel.remove(0)

        notificationModel.append({
            "nid":            _notificationIdCounter++,
            "title":          title || "",
            "text":           text  || "",
            "severity":       sev,
            "timeout":        to,
            "expiresAt":      to > 0 ? Date.now() + to : 0,
            "hoverDepth":     0,
            "hoverStartedAt": 0
        })

        notificationHistoryModel.insert(0, {
                "title":     title || "",
                "text":      text  || "",
                "severity":  sev,
                "timestamp": Date.now()
            })
        while (notificationHistoryModel.count > _notificationHistoryMax)
            notificationHistoryModel.remove(notificationHistoryModel.count - 1)

        _notificationUnreadCount++
    }

    function pauseNotification(nid) {
        const i = _indexOf(nid); if (i < 0) return
        const depth = notificationModel.get(i).hoverDepth + 1
        notificationModel.setProperty(i, "hoverDepth", depth)
        if (depth === 1)
            notificationModel.setProperty(i, "hoverStartedAt", Date.now())
    }

    function resumeNotification(nid) {
        const i = _indexOf(nid); if (i < 0) return
        const n = notificationModel.get(i)
        const depth = Math.max(0, n.hoverDepth - 1)
        notificationModel.setProperty(i, "hoverDepth", depth)
        if (depth === 0 && n.hoverStartedAt > 0) {
            if (n.expiresAt > 0)
                notificationModel.setProperty(i, "expiresAt",
                    n.expiresAt + (Date.now() - n.hoverStartedAt))
            notificationModel.setProperty(i, "hoverStartedAt", 0)
        }
    }

    function dismissNotification(nid) {
        const i = _indexOf(nid)
        if (i >= 0) notificationModel.remove(i)
    }

    function clearNotifications() {
        notificationModel.clear()
    }

    function showInfoNotification(title, text)    { showNotification(title ? title : qsTr("Info"),    text, "info")    }
    function showSuccessNotification(title, text) { showNotification(title ? title : qsTr("Success"), text, "success") }
    function showWarningNotification(title, text) { showNotification(title ? title : qsTr("Warning"), text, "warning") }
    function showErrorNotification(title, text)   { showNotification(title ? title : qsTr("Error"),   text, "error")   }

    function toggleHistoryPanel() {
        _notificationHistoryOpen = !_notificationHistoryOpen
        if (_notificationHistoryOpen)
            _notificationUnreadCount = 0
    }

    function clearNotificationHistory() {
        notificationHistoryModel.clear()
        _notificationUnreadCount = 0
    }

    function _formatHistoryTime(ts) {
        return Qt.formatTime(new Date(ts), "hh:mm:ss")
    }

    Window {
        id: notificationButtonWindow
        flags: Qt.Tool | Qt.FramelessWindowHint | Qt.WindowDoesNotAcceptFocus
        color:  "transparent"
        width:  _notificationButtonSize
        height: _notificationButtonSize
        x: mainWindow.x + mainWindow.width  - width  - _notificationEdgeMargin
        y: mainWindow.y + mainWindow.height - height - _notificationEdgeMargin

        function _shouldBeVisible() {
            return mainWindow.visibility !== Window.Minimized
                && mainWindow.visibility !== Window.Hidden
        }

        function _remap() {
            if (!_shouldBeVisible()) {
                visible = false
                return
            }
            visible = false
            Qt.callLater(function() {
                if (!_shouldBeVisible()) return
                visible = true
                raise()
            })
        }

        Component.onCompleted: _remap()

        Connections {
            target: mainWindow
            function onVisibilityChanged() { notificationButtonWindow._remap() }
            function onXChanged()           { notificationButtonWindow._remap() }
            function onYChanged()           { notificationButtonWindow._remap() }
        }

        Rectangle {
            id: historyButton
            anchors.fill: parent
            radius: 8
            color:  historyButtonMouse.containsMouse ? qgcPal.button : qgcPal.window
            border.color: qgcPal.windowShade
            border.width: 1

            QGCColoredImage {
                source:             "/InstrumentValueIcons/notifications-outline.svg"
                color:              qgcPal.text
                width:              ScreenTools.defaultFontPixelHeight * 1.75
                height:             ScreenTools.defaultFontPixelHeight * 1.25
                sourceSize.height:  height
                fillMode:           Image.PreserveAspectFit
                anchors.centerIn:   parent
            }

            Rectangle {
                visible: _notificationUnreadCount > 0
                anchors.right: parent.right
                anchors.top: parent.top
                anchors.rightMargin: ScreenTools.defaultFontPixelWidth * 0.3
                anchors.topMargin: ScreenTools.defaultFontPixelWidth * 0.3
                width:  Math.max(ScreenTools.defaultFontPixelWidth * 1.6, unreadBadgeLabel.implicitWidth + ScreenTools.defaultFontPixelWidth * 0.5)
                height: ScreenTools.defaultFontPixelWidth * 1.6
                radius: height / 2
                color:  qgcPal.colorRed

                QGCLabel {
                    id: unreadBadgeLabel
                    anchors.centerIn: parent
                    text: _notificationUnreadCount > 99 ? "99+" : _notificationUnreadCount
                    color: "white"
                    font.pointSize: ScreenTools.defaultFontPointSize * 0.7
                    font.bold: true
                }
            }

            MouseArea {
                id: historyButtonMouse
                anchors.fill: parent
                hoverEnabled: true
                cursorShape: Qt.PointingHandCursor
                onClicked: toggleHistoryPanel()
            }
        }
    }

    Window {
        id: notificationHistoryOverlay
        flags: Qt.Tool | Qt.FramelessWindowHint | Qt.WindowStaysOnTopHint
        color: "transparent"
        visible: _notificationHistoryOpen
                 && mainWindow.visibility !== Window.Minimized
                 && mainWindow.visibility !== Window.Hidden

        x: mainWindow.x; y: mainWindow.y
        width:  mainWindow.width
        height: mainWindow.height

        MouseArea {
            anchors.fill: parent
            onClicked: _notificationHistoryOpen = false
        }

        onVisibleChanged: {
            if (visible)
                Qt.callLater(historyList.positionViewAtBeginning)
        }

        Rectangle {
            id: historyPanel
            anchors.right:  parent.right
            anchors.bottom: parent.bottom
            anchors.rightMargin:  _notificationEdgeMargin
            anchors.bottomMargin: _notificationButtonSize + _notificationEdgeMargin * 2
            width:  Math.min(ScreenTools.defaultFontPixelWidth  * 80, parent.width  * 0.6)
            height: Math.min(ScreenTools.defaultFontPixelHeight * 45, parent.height * 0.7)
            color:  qgcPal.window
            radius: ScreenTools.defaultFontPixelHeight * 0.3
            border.color: qgcPal.windowShade
            border.width: 1

            MouseArea { anchors.fill: parent; onClicked: {} }

            ColumnLayout {
                anchors.fill: parent
                anchors.margins: ScreenTools.defaultFontPixelWidth * 0.8
                spacing: ScreenTools.defaultFontPixelHeight * 0.4

                RowLayout {
                    Layout.fillWidth: true
                    spacing: ScreenTools.defaultFontPixelWidth * 0.8

                    QGCLabel {
                        Layout.fillWidth: true
                        text: qsTr("Notification History")
                        font.bold: true
                        font.pointSize: ScreenTools.defaultFontPointSize * 1.1
                        color: qgcPal.text
                    }

                    QGCLabel {
                        text: "\u2715"
                        color: qgcPal.text
                        opacity: closeHistoryMouse.containsMouse ? 1.0 : 0.55

                        MouseArea {
                            id: closeHistoryMouse
                            anchors.fill: parent
                            anchors.margins: -ScreenTools.defaultFontPixelWidth * 0.5
                            hoverEnabled: true
                            cursorShape: Qt.PointingHandCursor
                            onClicked: _notificationHistoryOpen = false
                        }
                    }
                }

                Rectangle { Layout.fillWidth: true; height: 1; color: qgcPal.windowShade }

                Item {
                    Layout.fillWidth: true
                    Layout.fillHeight: true

                    ListView {
                        id: historyList
                        anchors.fill: parent
                        visible: notificationHistoryModel.count > 0
                        clip: true
                        spacing: ScreenTools.defaultFontPixelHeight * 0.3
                        model: notificationHistoryModel

                        ScrollBar.vertical: ScrollBar { }

                        delegate: Rectangle {
                            width: historyList.width
                            height: historyItemLayout.implicitHeight
                                    + ScreenTools.defaultFontPixelHeight * 0.5
                            color:  qgcPal.windowShade
                            radius: ScreenTools.defaultFontPixelHeight * 0.2

                            Rectangle {
                                anchors.left:   parent.left
                                anchors.top:    parent.top
                                anchors.bottom: parent.bottom
                                width: ScreenTools.defaultFontPixelWidth * 0.4
                                color: {
                                    switch (model.severity) {
                                    case "success": return qgcPal.colorGreen
                                    case "warning": return qgcPal.colorOrange
                                    case "error":   return qgcPal.colorRed
                                    default:        return qgcPal.colorBlue
                                    }
                                }
                            }

                            ColumnLayout {
                                id: historyItemLayout
                                anchors.left:  parent.left
                                anchors.right: parent.right
                                anchors.top:   parent.top
                                anchors.leftMargin:  ScreenTools.defaultFontPixelWidth  * 1.2
                                anchors.rightMargin: ScreenTools.defaultFontPixelWidth  * 0.6
                                anchors.topMargin:   ScreenTools.defaultFontPixelHeight * 0.25
                                spacing: ScreenTools.defaultFontPixelHeight * 0.15

                                RowLayout {
                                    Layout.fillWidth: true
                                    spacing: ScreenTools.defaultFontPixelWidth * 0.5

                                    QGCLabel {
                                        Layout.fillWidth: true
                                        text: model.title
                                        font.bold: true
                                        color: qgcPal.text
                                        elide: Text.ElideRight
                                    }

                                    QGCLabel {
                                        text: _formatHistoryTime(model.timestamp)
                                        color: qgcPal.text
                                        opacity: 0.5
                                        font.pointSize: ScreenTools.defaultFontPointSize * 0.85
                                    }
                                }

                                QGCLabel {
                                    Layout.fillWidth: true
                                    text: model.text
                                    wrapMode: Text.WordWrap
                                    color: qgcPal.text
                                    opacity: 0.85
                                }
                            }
                        }
                    }

                    QGCLabel {
                        anchors.fill: parent
                        visible: notificationHistoryModel.count === 0
                        text: qsTr("No notifications yet")
                        horizontalAlignment: Text.AlignHCenter
                        verticalAlignment: Text.AlignVCenter
                        color: qgcPal.text
                        opacity: 0.6
                    }
                }

                Rectangle { Layout.fillWidth: true; height: 1; color: qgcPal.windowShade }

                RowLayout {
                    Layout.fillWidth: true
                    spacing: ScreenTools.defaultFontPixelWidth * 0.5

                    Rectangle {
                        id: clearFooterBtn

                        readonly property bool _canClear: notificationHistoryModel.count > 0

                        Layout.preferredWidth:  clearFooterLabel.implicitWidth  + ScreenTools.defaultFontPixelWidth  * 3
                        Layout.preferredHeight: clearFooterLabel.implicitHeight + ScreenTools.defaultFontPixelHeight * 0.6
                        radius: ScreenTools.defaultFontPixelHeight * 0.2
                        color:  clearFooterMouse.containsMouse && _canClear
                                ? qgcPal.buttonHighlight : qgcPal.button
                        border.color: qgcPal.windowShade
                        border.width: 1
                        opacity: _canClear ? 1.0 : 0.4

                        QGCLabel {
                            id: clearFooterLabel
                            anchors.centerIn: parent
                            text: qsTr("Clear History")
                            color: qgcPal.buttonText
                        }

                        MouseArea {
                            id: clearFooterMouse
                            anchors.fill: parent
                            hoverEnabled: true
                            enabled: clearFooterBtn._canClear
                            cursorShape: enabled ? Qt.PointingHandCursor : Qt.ArrowCursor
                            onClicked: clearNotificationHistory()
                        }
                    }

                    Item { Layout.fillWidth: true }

                    Rectangle {
                        id: scrollTopBtn

                        readonly property bool _canScroll:
                            historyList.contentHeight > historyList.height
                            && !historyList.atYBeginning

                        Layout.preferredWidth:  scrollTopLabel.implicitWidth  + ScreenTools.defaultFontPixelWidth  * 2
                        Layout.preferredHeight: scrollTopLabel.implicitHeight + ScreenTools.defaultFontPixelHeight * 0.6
                        radius: ScreenTools.defaultFontPixelHeight * 0.2
                        color: (_canScroll && scrollTopMouse.containsMouse)
                               ? qgcPal.buttonHighlight : qgcPal.button
                        border.color: qgcPal.windowShade
                        border.width: 1
                        opacity: _canScroll ? 1.0 : 0.4

                        QGCLabel {
                            id: scrollTopLabel
                            anchors.centerIn: parent
                            text: qsTr("To Newest")
                            color: qgcPal.buttonText
                        }

                        MouseArea {
                            id: scrollTopMouse
                            anchors.fill: parent
                            hoverEnabled: true
                            cursorShape: scrollTopBtn._canScroll
                                         ? Qt.PointingHandCursor : Qt.ArrowCursor
                            onClicked: {
                                if (!scrollTopBtn._canScroll) return
                                historyList.positionViewAtBeginning()
                            }
                        }
                    }

                    Rectangle {
                        id: scrollBottomBtn

                        readonly property bool _canScroll:
                            historyList.contentHeight > historyList.height
                            && !historyList.atYEnd

                        Layout.preferredWidth:  scrollBottomLabel.implicitWidth  + ScreenTools.defaultFontPixelWidth  * 2
                        Layout.preferredHeight: scrollBottomLabel.implicitHeight + ScreenTools.defaultFontPixelHeight * 0.6
                        radius: ScreenTools.defaultFontPixelHeight * 0.2
                        color: (_canScroll && scrollBottomMouse.containsMouse)
                               ? qgcPal.buttonHighlight : qgcPal.button
                        border.color: qgcPal.windowShade
                        border.width: 1
                        opacity: _canScroll ? 1.0 : 0.4


                        QGCLabel {
                            id: scrollBottomLabel
                            anchors.centerIn: parent
                            text: qsTr("To Oldest")
                            color: qgcPal.buttonText
                        }

                        MouseArea {
                            id: scrollBottomMouse
                            anchors.fill: parent
                            hoverEnabled: true
                            cursorShape: scrollBottomBtn._canScroll
                                         ? Qt.PointingHandCursor : Qt.ArrowCursor
                            onClicked: {
                                if (!scrollBottomBtn._canScroll) return
                                historyList.positionViewAtEnd()
                            }
                        }
                    }
                }
            }
        }
    }

    Window {
        id: notificationWindow
        flags: Qt.Tool | Qt.FramelessWindowHint | Qt.WindowDoesNotAcceptFocus
        color: "transparent"

        Binding {
            target: notificationWindow
            property: "visible"
            value: notificationModel.count > 0
                   && !_notificationHistoryOpen
                   && mainWindow.visibility !== Window.Minimized
                   && mainWindow.visibility !== Window.Hidden
        }

        onVisibleChanged: {
            if (visible)
                raise()
        }

        x: mainWindow.x + mainWindow.width - width - _notificationEdgeMargin
        y: mainWindow.y + mainWindow.height - _notificationButtonSize - _notificationEdgeMargin * 2 - height
        width:  Math.min(ScreenTools.defaultFontPixelWidth * 60, mainWindow.width * 0.45)
        height: Math.max(ScreenTools.defaultFontPixelHeight * 2, Math.min(notificationList.contentHeight, mainWindow.height * 0.6))

        ListView {
            id:           notificationList
            anchors.fill: parent
            spacing:      ScreenTools.defaultFontPixelHeight * 0.5
            clip:         true
            interactive:  false
            model:        notificationModel

            add: Transition {
                NumberAnimation { property: "opacity"; from: 0; to: 1; duration: 180 }
                NumberAnimation { property: "x"; from: -40; to: 0; duration: 220; easing.type: Easing.OutCubic }
            }
            remove: Transition {
                NumberAnimation { property: "opacity"; to: 0; duration: 160 }
                NumberAnimation { property: "x"; to: -40; duration: 160 }
            }
            displaced: Transition {
                NumberAnimation { properties: "y"; duration: 180; easing.type: Easing.OutCubic }
            }

            delegate: Rectangle {
                id: notificationCard
                width:  notificationList.width
                height: notificationLayout.implicitHeight
                        + ScreenTools.defaultFontPixelHeight * 0.5
                color:  qgcPal.window
                radius: ScreenTools.defaultFontPixelHeight * 0.3
                border.color: qgcPal.windowShade
                border.width: 1

                // Severity stripe — unchanged
                Rectangle {
                    anchors.left:   parent.left
                    anchors.top:    parent.top
                    anchors.bottom: parent.bottom
                    width: ScreenTools.defaultFontPixelWidth * 0.6
                    color: {
                        switch (model.severity) {
                        case "success": return qgcPal.colorGreen
                        case "warning": return qgcPal.colorOrange
                        case "error":   return qgcPal.colorRed
                        default:        return qgcPal.colorBlue
                        }
                    }
                }

                RowLayout {
                    id: notificationLayout
                    anchors.left:        parent.left
                    anchors.right:       parent.right
                    anchors.top:         parent.top
                    anchors.leftMargin:  ScreenTools.defaultFontPixelWidth * 1.5
                    anchors.rightMargin: ScreenTools.defaultFontPixelWidth * 0.75
                    anchors.topMargin:   ScreenTools.defaultFontPixelHeight * 0.25
                    spacing:             ScreenTools.defaultFontPixelWidth

                    ColumnLayout {
                        Layout.fillWidth: true                 // <-- was missing
                        spacing: ScreenTools.defaultFontPixelWidth * 0.5

                        RowLayout {
                            Layout.fillWidth: true             // <-- was missing
                            spacing: ScreenTools.defaultFontPixelWidth

                            QGCLabel {
                                Layout.fillWidth: true
                                Layout.alignment: Qt.AlignVCenter
                                text: model.title
                                wrapMode: Text.WordWrap
                                font.bold: true
                                color: qgcPal.text
                            }

                            QGCLabel {
                                Layout.alignment: Qt.AlignTop | Qt.AlignRight
                                text: "\u2715"
                                color: qgcPal.text
                                opacity: closeMouse.containsMouse ? 1.0 : 0.55
                                font.pointSize: ScreenTools.defaultFontPointSize * 0.9

                                MouseArea {
                                    id: closeMouse
                                    anchors.fill: parent
                                    hoverEnabled: true
                                    cursorShape: Qt.PointingHandCursor
                                    onClicked: mainWindow.dismissNotification(model.nid)
                                }
                            }
                        }

                        Rectangle {
                            Layout.fillWidth: true
                            height: 1
                            color: "#ffffff"
                        }

                        QGCLabel {
                            Layout.fillWidth: true
                            Layout.alignment: Qt.AlignVCenter
                            text: model.text
                            wrapMode: Text.WordWrap
                            color: qgcPal.text
                        }
                    }
                }
            }
        }
    }

    Item {
        Popup {
            id: confirmPopup
            parent: Overlay.overlay
            anchors.centerIn: parent
            modal: true
            focus: true
            closePolicy: Popup.NoAutoClose

            property string dialogTitle: ""
            property string dialogMessage: ""

            background: Rectangle {
                color: qgcPal.window
                border.color: qgcPal.windowShade
                border.width: 1
                radius: ScreenTools.defaultFontPixelWidth * 0.5
            }

            contentItem: ColumnLayout {
                spacing: ScreenTools.defaultFontPixelHeight

                QGCLabel {
                    text: confirmPopup.dialogTitle
                    font.pointSize: ScreenTools.mediumFontPointSize
                    font.bold: true
                }

                QGCLabel {
                    Layout.fillWidth: true
                    Layout.maximumWidth: ScreenTools.defaultFontPixelWidth * 90
                    text: confirmPopup.dialogMessage
                    wrapMode: Text.WordWrap
                }

                RowLayout {
                    Layout.alignment: Qt.AlignRight
                    spacing: ScreenTools.defaultFontPixelWidth

                    QGCButton {
                        text: qsTr("No")
                        onClicked: {
                            confirmPopup.close()
                            QGroundControl.dialogController.onConfirmationRejected()
                        }
                    }

                    QGCButton {
                        text: qsTr("Yes")
                        primary: true
                        onClicked: {
                            confirmPopup.close()
                            QGroundControl.dialogController.onConfirmationAccepted()
                        }
                    }
                }
            }
        }

        Connections {
            target: QGroundControl.dialogController
            function onShowConfirmationPopup(title, message) {
                confirmPopup.dialogTitle = title
                confirmPopup.dialogMessage = message
                confirmPopup.open()
            }
        }
    }
}