import QtQuick                      2.11
import QtQuick.Controls             2.4
import QtQuick.Layouts              1.11

import QGroundControl               1.0
import QGroundControl.Palette       1.0
import QGroundControl.Controls      1.0
import QGroundControl.ScreenTools   1.0
import QGroundControl.Controllers   1.0
import QGroundControl.FactSystem    1.0
import QGroundControl.FactControls  1.0

ColumnLayout {
    visible: rcMappingManager ? true : false
    spacing: ScreenTools.defaultFontPixelHeight * 0.5

    property var  activeJoystick: QGroundControl.joystickManager.activeJoystick
    property var  rcMappingManager: activeJoystick ? activeJoystick.rcMappingManager : null
    property var  activeProfile: rcMappingManager ? rcMappingManager.activeProfile : null
    property bool readOnly: !activeProfile || activeProfile.builtIn

    // =========================================================================
    // Profile management bar
    // =========================================================================

    RowLayout {
        spacing: ScreenTools.defaultFontPixelWidth

        QGCLabel {
            text: qsTr("Profile:")
        }

        QGCComboBox {
            id:                    profileSelector
            Layout.preferredWidth: ScreenTools.defaultFontPixelWidth * 50
            model:                 rcMappingManager ? rcMappingManager.profiles : []
            textRole:              "name"
            currentIndex: {
                if (!rcMappingManager || !rcMappingManager.activeProfile) return -1;
                var activeName = rcMappingManager.activeProfile.name;
                var profiles   = rcMappingManager.profiles;
                for (var i = 0; i < profiles.length; i++) {
                    if (profiles[i].name === activeName) return i;
                }
                return -1;
            }
            onActivated: {
                if (rcMappingManager) {
                    var profiles = rcMappingManager.profiles;
                    if (index >= 0 && index < profiles.length) {
                        rcMappingManager.setActiveProfile(profiles[index].name);
                    }
                }
            }
        }

        QGCButton {
            text:    qsTr("Copy")
            enabled: activeProfile !== null
            onClicked: copyProfileDialog.open()
        }

        QGCButton {
            text:    qsTr("Delete")
            enabled: activeProfile !== null && !activeProfile.builtIn
            onClicked: deleteProfileDialog.open()
        }

        QGCLabel {
            text:   qsTr("(read-only)")
            visible: readOnly
            opacity: 0.7
        }
    }

    // =========================================================================
    // Advanced mode toggle
    // =========================================================================

    QGCCheckBox {
        id:      advancedModeCheck
        text:    qsTr("Advanced Mode")
        checked: rcMappingManager.isAdvancedMode

        onClicked: {
            rcMappingManager.setAdvancedMode(checked);
        }

        Connections {
            target: rcMappingManager
            onIsAdvancedModeChanged: {
                advancedModeCheck.checked = rcMappingManager.isAdvancedMode;
            }
        }
    }

    Loader {
        sourceComponent: rcMappingManager.isAdvancedMode ? advancedSettings : baseSettings
    }

    // =========================================================================
    // Base settings
    // =========================================================================

    Component {
        id: baseSettings

        ColumnLayout {
            Repeater {
                model: activeProfile ? activeProfile.mappersModel : 0
                width: parent.width

                Rectangle {
                    required property int index

                    color:          Qt.rgba(0, 0, 0, 0)
                    border.color:   Qt.rgba(1, 1, 1, 1)
                    border.width:   1
                    radius:         ScreenTools.defaultFontPixelWidth * 0.5
                    implicitHeight: baseMappingRow.implicitHeight + 12
                    implicitWidth:  baseMappingRow.implicitWidth + 12

                    property var modelData: activeProfile ? activeProfile.mappersModel[index] : null

                    RowLayout {
                        id:           baseMappingRow
                        spacing:      5
                        anchors.fill: parent
                        anchors.margins: 6

                        property int  sourceIndex:    activeProfile ? activeProfile.sourceIndexes[index] : 0
                        property int  optionIndex:    activeProfile ? activeProfile.optionIndexes[index] : -1
                        property bool calibrating:    activeProfile ? activeProfile.calibrationSeconds[index] > 0 : false
                        property bool isUnset:        sourceIndex <= 0
                        property bool isValidSource:  rcMappingManager && rcMappingManager.sourcesList[sourceIndex] !== undefined
                        property bool isValidOption:  isValidSource && rcMappingManager.optionsList[sourceIndex][optionIndex] !== undefined
                        property bool isValid:        !isUnset && isValidSource && isValidOption
                        property bool editable:       !readOnly && !calibrating

                        QGCLabel {
                            text:                  (index + 1).toString()
                            Layout.preferredWidth: 16
                            Layout.alignment:      Qt.AlignVCenter
                        }

                        QGCComboBox {
                            width:                 ScreenTools.defaultFontPixelWidth * 26
                            model:                 rcMappingManager ? rcMappingManager.sourcesList : []
                            currentIndex:          baseMappingRow.sourceIndex
                            sizeToContents:        true
                            Layout.preferredWidth: 140
                            enabled:               !baseMappingRow.calibrating && !readOnly

                            onActivated: (newIndex) => {
                                if (activeProfile) activeProfile.setSourceIndex(index, newIndex);
                            }
                        }

                        QGCComboBox {
                            width:                 ScreenTools.defaultFontPixelWidth * 26
                            model:                 rcMappingManager && baseMappingRow.isValidSource
                                                    ? rcMappingManager.optionsList[baseMappingRow.sourceIndex] : []
                            currentIndex:          baseMappingRow.optionIndex
                            sizeToContents:        true
                            Layout.preferredWidth: 140
                            enabled:               !baseMappingRow.isUnset && !baseMappingRow.calibrating && !readOnly

                            onActivated: (newIndex) => {
                                if (activeProfile) activeProfile.setOptionIndex(index, newIndex);
                            }
                        }

                        Rectangle {
                            height:           28
                            width:            200
                            color:            modelData.isValueMapped ? "#333333" : "#404020"
                            Layout.alignment: Qt.AlignVCenter
                            radius:           4

                            Rectangle {
                                color:          modelData.isValueMapped ? "#20af20" : "#c0c020"
                                anchors.left:   parent.left
                                anchors.top:    parent.top
                                anchors.bottom: parent.bottom
                                width:          modelData.normalizedValue * parent.width
                                radius:         4
                            }

                            QGCLabel {
                                text:             modelData.mappedValue.toFixed(1)
                                anchors.centerIn: parent
                            }
                        }

                        QGCCheckBox {
                            id:      baseMappingInverseCheck
                            text:    qsTr("Inverse")
                            checked: modelData.isReversed
                            enabled: baseMappingRow.isValid && baseMappingRow.editable

                            onClicked: {
                                if (activeProfile) activeProfile.setIsReversed(index, checked);
                            }

                            Connections {
                                target: modelData
                                onIsReversedChanged: {
                                    baseMappingInverseCheck.checked = modelData.isReversed;
                                }
                            }
                        }

                        QGCButton {
                            text:    qsTr("Reset")
                            width:   ScreenTools.defaultFontPixelWidth * 15
                            enabled: !readOnly

                            onClicked: {
                                if (activeProfile) activeProfile.resetMapping(index);
                            }
                        }

                        QGCCheckBox {
                            id:      baseMappingCheckCheck
                            text:    qsTr("ON Check")
                            checked: activeProfile ? activeProfile.checks[index] : false
                            enabled: baseMappingRow.isValid && baseMappingRow.editable
                            Layout.alignment: Qt.AlignVCenter

                            onClicked: {
                                if (activeProfile) activeProfile.setCheck(index, checked);
                            }

                            Connections {
                                target: activeProfile
                                onChecksChanged: {
                                    baseMappingCheckCheck.checked =
                                        activeProfile ? activeProfile.checks[index] : false;
                                }
                            }
                        }

                        QGCLabel {
                            text:             qsTr("Min:")
                            visible:          activeProfile ? activeProfile.checks[index] : false
                            Layout.alignment: Qt.AlignVCenter
                        }

                        QGCTextField {
                            id:                    baseCheckMinField
                            text:                  activeProfile ? activeProfile.checkMins[index] : 1000
                            visible:               activeProfile ? activeProfile.checks[index] : false
                            inputMethodHints:      Qt.ImhFormattedNumbersOnly
                            Layout.preferredWidth: ScreenTools.defaultFontPixelWidth * 8
                            Layout.alignment:      Qt.AlignVCenter
                            enabled:               baseMappingRow.editable

                            onEditingFinished: {
                                let value = parseFloat(text);
                                if (activeProfile)
                                    activeProfile.setCheckMin(index, isNaN(value) ? 1000 : value);
                            }

                            Connections {
                                target: activeProfile
                                onCheckMinsChanged: {
                                    baseCheckMinField.text =
                                        activeProfile ? activeProfile.checkMins[index] : 1000;
                                }
                            }
                        }

                        QGCLabel {
                            text:             qsTr("Max:")
                            visible:          activeProfile ? activeProfile.checks[index] : false
                            Layout.alignment: Qt.AlignVCenter
                        }

                        QGCTextField {
                            id:                    baseCheckMaxField
                            text:                  activeProfile ? activeProfile.checkMaxs[index] : 2000
                            visible:               activeProfile ? activeProfile.checks[index] : false
                            inputMethodHints:      Qt.ImhFormattedNumbersOnly
                            Layout.preferredWidth: ScreenTools.defaultFontPixelWidth * 8
                            Layout.alignment:      Qt.AlignVCenter
                            enabled:               baseMappingRow.editable

                            onEditingFinished: {
                                let value = parseFloat(text);
                                if (activeProfile)
                                    activeProfile.setCheckMax(index, isNaN(value) ? 2000 : value);
                            }

                            Connections {
                                target: activeProfile
                                onCheckMaxsChanged: {
                                    baseCheckMaxField.text =
                                        activeProfile ? activeProfile.checkMaxs[index] : 2000;
                                }
                            }
                        }
                    }
                }
            }
        }
    }

    // =========================================================================
    // Advanced settings
    // =========================================================================

    Component {
        id: advancedSettings

        ColumnLayout {
            Repeater {
                model: activeProfile ? activeProfile.mappersModel : 0
                width: parent.width

                Rectangle {
                    required property int index

                    color:          Qt.rgba(0, 0, 0, 0)
                    border.color:   Qt.rgba(1, 1, 1, 1)
                    border.width:   1
                    radius:         ScreenTools.defaultFontPixelWidth * 0.5
                    implicitHeight: advancedMappingRow.implicitHeight + 12
                    implicitWidth:  advancedMappingRow.implicitWidth + 12

                    property var modelData: activeProfile ? activeProfile.mappersModel[index] : null

                    RowLayout {
                        id:           advancedMappingRow
                        spacing:      5
                        anchors.fill: parent
                        anchors.margins: 6

                        property int  sourceIndex:   activeProfile ? activeProfile.sourceIndexes[index] : 0
                        property int  optionIndex:   activeProfile ? activeProfile.optionIndexes[index] : -1
                        property bool calibrating:   activeProfile ? activeProfile.calibrationSeconds[index] > 0 : false
                        property bool isUnset:       sourceIndex <= 0
                        property bool isValidSource: rcMappingManager && rcMappingManager.sourcesList[sourceIndex] !== undefined
                        property bool isValidOption: isValidSource && rcMappingManager.optionsList[sourceIndex][optionIndex] !== undefined
                        property bool isValid:       !isUnset && isValidSource && isValidOption
                        property bool editable:      !readOnly && !calibrating

                        QGCLabel {
                            text:                  (index + 1).toString()
                            Layout.preferredWidth: 16
                            Layout.alignment:      Qt.AlignVCenter
                        }

                        ColumnLayout {
                            Layout.alignment: Qt.AlignVCenter

                            QGCComboBox {
                                width:                 ScreenTools.defaultFontPixelWidth * 26
                                model:                 rcMappingManager ? rcMappingManager.sourcesList : []
                                currentIndex:          advancedMappingRow.sourceIndex
                                sizeToContents:        true
                                Layout.preferredWidth: 140
                                enabled:               !advancedMappingRow.calibrating && !readOnly

                                onActivated: (newIndex) => {
                                    if (activeProfile) activeProfile.setSourceIndex(index, newIndex);
                                }
                            }

                            QGCComboBox {
                                width:                 ScreenTools.defaultFontPixelWidth * 26
                                model:                 rcMappingManager && advancedMappingRow.isValidSource
                                                        ? rcMappingManager.optionsList[advancedMappingRow.sourceIndex] : []
                                currentIndex:          advancedMappingRow.optionIndex
                                sizeToContents:        true
                                Layout.preferredWidth: 140
                                enabled:               !advancedMappingRow.isUnset && !advancedMappingRow.calibrating && !readOnly

                                onActivated: (newIndex) => {
                                    if (activeProfile) activeProfile.setOptionIndex(index, newIndex);
                                }
                            }
                        }

                        ColumnLayout {
                            RowLayout {
                                QGCTextField {
                                    text:    modelData.inMin
                                    enabled: advancedMappingRow.isValid && advancedMappingRow.editable

                                    onEditingFinished: {
                                        let value = parseFloat(text);
                                        if (activeProfile)
                                            activeProfile.setInMin(index, isNaN(value) ? 0.0 : value);
                                    }
                                }

                                Rectangle {
                                    height:           28
                                    width:            200
                                    color:            modelData.isValueMapped ? "#333333" : "#404020"
                                    Layout.alignment: Qt.AlignVCenter
                                    radius:           4

                                    Rectangle {
                                        color:          modelData.isValueMapped ? "#20af20" : "#c0c020"
                                        anchors.left:   parent.left
                                        anchors.top:    parent.top
                                        anchors.bottom: parent.bottom
                                        width:          (modelData.isReversed
                                                         ? 1.0 - modelData.normalizedValue
                                                         : modelData.normalizedValue) * parent.width
                                        radius:         4
                                    }

                                    QGCLabel {
                                        text:             modelData.rawValue.toString()
                                        anchors.centerIn: parent
                                    }
                                }

                                QGCTextField {
                                    text:    modelData.inMax
                                    enabled: advancedMappingRow.isValid && advancedMappingRow.editable

                                    onEditingFinished: {
                                        let value = parseFloat(text);
                                        if (activeProfile)
                                            activeProfile.setInMax(index, isNaN(value) ? 0.0 : value);
                                    }
                                }
                            }

                            RowLayout {
                                QGCTextField {
                                    text:    modelData.outMin
                                    enabled: advancedMappingRow.isValid && advancedMappingRow.editable

                                    onEditingFinished: {
                                        let value = parseFloat(text);
                                        if (activeProfile)
                                            activeProfile.setOutMin(index, isNaN(value) ? 0.0 : value);
                                    }
                                }

                                Rectangle {
                                    height:           28
                                    width:            200
                                    color:            modelData.isValueMapped ? "#333333" : "#404020"
                                    Layout.alignment: Qt.AlignVCenter
                                    radius:           4

                                    Rectangle {
                                        color:          modelData.isValueMapped ? "#20af20" : "#c0c020"
                                        anchors.left:   parent.left
                                        anchors.top:    parent.top
                                        anchors.bottom: parent.bottom
                                        width:          modelData.normalizedValue * parent.width
                                        radius:         4
                                    }

                                    QGCLabel {
                                        text:             modelData.mappedValue.toFixed(1)
                                        anchors.centerIn: parent
                                    }
                                }

                                QGCTextField {
                                    text:    modelData.outMax
                                    enabled: advancedMappingRow.isValid && advancedMappingRow.editable

                                    onEditingFinished: {
                                        let value = parseFloat(text);
                                        if (activeProfile)
                                            activeProfile.setOutMax(index, isNaN(value) ? 0.0 : value);
                                    }
                                }
                            }
                        }

                        ColumnLayout {
                            QGCCheckBox {
                                id:      mappingInverseCheck
                                text:    qsTr("Inverse")
                                checked: modelData.isReversed
                                enabled: advancedMappingRow.isValid && advancedMappingRow.editable

                                onClicked: {
                                    if (activeProfile) activeProfile.setIsReversed(index, checked);
                                }

                                Connections {
                                    target: modelData
                                    onIsReversedChanged: {
                                        mappingInverseCheck.checked = modelData.isReversed;
                                    }
                                }
                            }

                            QGCCheckBox {
                                id:      mappingClampCheck
                                text:    qsTr("Clamp")
                                checked: modelData.IsClamping
                                enabled: advancedMappingRow.isValid && advancedMappingRow.editable

                                onClicked: {
                                    if (activeProfile) activeProfile.setIsClamping(index, checked);
                                }

                                Connections {
                                    target: modelData
                                    onIsClampingChanged: {
                                        mappingClampCheck.checked = modelData.IsClamping;
                                    }
                                }
                            }
                        }

                        QGCButton {
                            text:                  advancedMappingRow.calibrating
                                                   ? qsTr("Stop Calibration (%1s)").arg(activeProfile ? activeProfile.calibrationSeconds[index] : 0)
                                                   : qsTr("Calibrate")
                            Layout.preferredWidth: 140
                            enabled:               advancedMappingRow.isValid && !readOnly

                            onClicked: {
                                if (!activeProfile) return;
                                if (advancedMappingRow.calibrating)
                                    activeProfile.stopCalibratingMapping(index);
                                else
                                    activeProfile.calibrateMapping(index);
                            }
                        }

                        QGCButton {
                            text:    qsTr("Reset")
                            width:   ScreenTools.defaultFontPixelWidth * 15
                            enabled: !readOnly

                            onClicked: {
                                if (activeProfile) activeProfile.resetMapping(index);
                            }
                        }

                        ColumnLayout {
                            Layout.alignment: Qt.AlignVCenter
                            spacing:          2

                            QGCCheckBox {
                                id:      mappingCheckCheck
                                text:    qsTr("ON Check")
                                checked: activeProfile ? activeProfile.checks[index] : false
                                enabled: advancedMappingRow.isValid && advancedMappingRow.editable

                                onClicked: {
                                    if (activeProfile) activeProfile.setCheck(index, checked);
                                }

                                Connections {
                                    target: activeProfile
                                    onChecksChanged: {
                                        mappingCheckCheck.checked =
                                            activeProfile ? activeProfile.checks[index] : false;
                                    }
                                }
                            }

                            RowLayout {
                                spacing:          5
                                visible:          activeProfile ? activeProfile.checks[index] : false
                                Layout.alignment: Qt.AlignVCenter

                                QGCLabel {
                                    text:             qsTr("Min:")
                                    Layout.alignment: Qt.AlignVCenter
                                }

                                QGCTextField {
                                    id:                    advCheckMinField
                                    text:                  activeProfile ? activeProfile.checkMins[index] : 1000
                                    inputMethodHints:      Qt.ImhFormattedNumbersOnly
                                    Layout.preferredWidth: ScreenTools.defaultFontPixelWidth * 8
                                    Layout.alignment:      Qt.AlignVCenter
                                    enabled:               advancedMappingRow.editable

                                    onEditingFinished: {
                                        let value = parseFloat(text);
                                        if (activeProfile)
                                            activeProfile.setCheckMin(index, isNaN(value) ? 1000 : value);
                                    }

                                    Connections {
                                        target: activeProfile
                                        onCheckMinsChanged: {
                                            advCheckMinField.text =
                                                activeProfile ? activeProfile.checkMins[index] : 1000;
                                        }
                                    }
                                }
                            }

                            RowLayout {
                                spacing:          5
                                visible:          activeProfile ? activeProfile.checks[index] : false
                                Layout.alignment: Qt.AlignVCenter

                                QGCLabel {
                                    text:             qsTr("Max:")
                                    Layout.alignment: Qt.AlignVCenter
                                }

                                QGCTextField {
                                    id:                    advCheckMaxField
                                    text:                  activeProfile ? activeProfile.checkMaxs[index] : 2000
                                    inputMethodHints:      Qt.ImhFormattedNumbersOnly
                                    Layout.preferredWidth: ScreenTools.defaultFontPixelWidth * 8
                                    Layout.alignment:      Qt.AlignVCenter
                                    enabled:               advancedMappingRow.editable

                                    onEditingFinished: {
                                        let value = parseFloat(text);
                                        if (activeProfile)
                                            activeProfile.setCheckMax(index, isNaN(value) ? 2000 : value);
                                    }

                                    Connections {
                                        target: activeProfile
                                        onCheckMaxsChanged: {
                                            advCheckMaxField.text =
                                                activeProfile ? activeProfile.checkMaxs[index] : 2000;
                                        }
                                    }
                                }
                            }
                        }
                    }
                }
            }
        }
    }

    // =========================================================================
    // Global reset buttons
    // =========================================================================

    RowLayout {
        QGCButton {
            text:    qsTr("Reset Mappings")
            width:   ScreenTools.defaultFontPixelWidth * 15
            enabled: !readOnly
            onClicked: {
                if (activeProfile) activeProfile.resetMappingsToDefault();
            }
        }

        QGCButton {
            text:    qsTr("Reset Checks")
            width:   ScreenTools.defaultFontPixelWidth * 15
            enabled: !readOnly
            onClicked: {
                if (activeProfile) activeProfile.resetChecksToDefault();
            }
        }
    }

    // =========================================================================
    // Dialogs
    // =========================================================================

    Dialog {
        id:       copyProfileDialog
        modal:    true
        width:    ScreenTools.defaultFontPixelWidth * 50
        padding:  ScreenTools.defaultFontPixelWidth

        background: Rectangle {
            color:        QGroundControl.palette.window
            border.color: QGroundControl.palette.windowBorder
            border.width: 1
        }

        header: Rectangle {
            color:          QGroundControl.palette.windowShade
            implicitHeight: copyProfileTitle.implicitHeight
                            + ScreenTools.defaultFontPixelHeight * 0.75

            QGCLabel {
                id:     copyProfileTitle
                text:   qsTr("Copy Profile")
                anchors.centerIn: parent
                font.bold: true
                color:  QGroundControl.palette.text
            }
        }

        contentItem: ColumnLayout {
            spacing: ScreenTools.defaultFontPixelHeight * 0.5

            QGCLabel {
                text:             qsTr("Copy '%1' as:").arg(activeProfile ? activeProfile.name : "")
                Layout.fillWidth: true
                color:            QGroundControl.palette.text
            }

            QGCTextField {
                id:                    newProfileNameField
                Layout.fillWidth:      true
                Layout.preferredWidth: 0          // разрешаем сжатие ниже implicitWidth
                placeholderText:       qsTr("New profile name")
            }
        }

        footer: Rectangle {
            color:          QGroundControl.palette.window
            implicitHeight: copyProfileButtonRow.implicitHeight
                            + ScreenTools.defaultFontPixelHeight * 0.75

            RowLayout {
                id:            copyProfileButtonRow
                anchors.centerIn: parent
                spacing:       ScreenTools.defaultFontPixelWidth

                QGCButton {
                    text:    qsTr("Cancel")
                    onClicked: copyProfileDialog.close()
                }

                QGCButton {
                    text:    qsTr("OK")
                    onClicked: {
                        var newName = newProfileNameField.text.trim();
                        if (newName !== "" && rcMappingManager) {
                            if (rcMappingManager.copyProfile(newName)) {
                                rcMappingManager.setActiveProfile(newName);
                            } else {
                                console.warn("copyProfile failed for name:", newName);
                            }
                        }
                        copyProfileDialog.close();
                    }
                }
            }
        }

        onAboutToShow: {
            newProfileNameField.text = "";
        }
    }

    Dialog {
        id:       deleteProfileDialog
        modal:    true
        width:    ScreenTools.defaultFontPixelWidth * 50
        padding:  ScreenTools.defaultFontPixelWidth

        background: Rectangle {
            color:        QGroundControl.palette.window
            border.color: QGroundControl.palette.windowBorder
            border.width: 1
        }

        header: Rectangle {
            color:          QGroundControl.palette.windowShade
            implicitHeight: deleteProfileTitle.implicitHeight
                            + ScreenTools.defaultFontPixelHeight * 0.75

            QGCLabel {
                id:     deleteProfileTitle
                text:   qsTr("Delete Profile")
                anchors.centerIn: parent
                font.bold: true
                color:  QGroundControl.palette.text
            }
        }

        contentItem: ColumnLayout {
            spacing: ScreenTools.defaultFontPixelHeight * 0.5

            QGCLabel {
                text:             qsTr("Delete profile '%1'?").arg(activeProfile ? activeProfile.name : "")
                Layout.fillWidth: true
                color:            QGroundControl.palette.text
            }
        }

        footer: Rectangle {
            color:          QGroundControl.palette.window
            implicitHeight: deleteProfileButtonRow.implicitHeight
                            + ScreenTools.defaultFontPixelHeight * 0.75

            RowLayout {
                id:            deleteProfileButtonRow
                anchors.centerIn: parent
                spacing:       ScreenTools.defaultFontPixelWidth

                QGCButton {
                    text:    qsTr("Cancel")
                    onClicked: deleteProfileDialog.close()
                }

                QGCButton {
                    text:    qsTr("OK")
                    onClicked: {
                        if (activeProfile && rcMappingManager)
                            rcMappingManager.deleteProfile(activeProfile.name);
                        deleteProfileDialog.close();
                    }
                }
            }
        }
    }
}
