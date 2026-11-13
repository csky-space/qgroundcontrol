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
import QGroundControl.FactSystem    1.0
import QGroundControl.FactControls  1.0
import QGroundControl.Controls      1.0
import QGroundControl.ScreenTools   1.0
import QGroundControl.Controllers   1.0

AnalyzePage {
    id:               dataLossPage
    pageComponent:    pageComponent
    pageDescription:  qsTr("Test mavlink packet loss.")
    allowPopout:      true
    Layout.fillWidth: true

    QGCPalette {
        id:qgcPal;
        colorGroupEnabled: true
    }

    Component {
        id: pageComponent

        RowLayout {
            id:           rootLayout
            anchors.fill: parent
            spacing:      ScreenTools.defaultFontPixelWidth

            // ───────────────────────────────────────────────────────────────
            // ЛЕВАЯ КОЛОНКА — Settings
            // ───────────────────────────────────────────────────────────────
            Flickable {
                id:                    settingsFlick
                Layout.fillHeight:     true
                Layout.preferredWidth: Math.max(ScreenTools.defaultFontPixelWidth * 20, rootLayout.width * 0.2)
                Layout.minimumWidth:   ScreenTools.defaultFontPixelWidth * 32
                clip:                  true
                contentWidth:          width
                contentHeight:         settingsColumn.implicitHeight
                boundsBehavior:        Flickable.StopAtBounds

                ScrollBar.vertical: ScrollBar { }

                ColumnLayout {
                    id:      settingsColumn
                    width:   settingsFlick.width
                    spacing: ScreenTools.defaultFontPixelHeight * 0.25

                    QGCLabel {
                        Layout.fillWidth: true
                        text:             qsTr("Settings")
                        font.bold:        true
                        font.pointSize:   ScreenTools.defaultFontPointSize * 1.15
                    }

                    GridLayout {
                        id:               settingsGrid
                        Layout.fillWidth: true
                        columns:          2
                        columnSpacing:    ScreenTools.defaultFontPixelWidth
                        rowSpacing:       ScreenTools.defaultFontPixelHeight * 0.25

                        QGCLabel {
                            text: qsTr("Transport:")
                            Layout.preferredWidth: 0
                        }
                        QGCComboBox {
                            id:                transportCombo
                            Layout.columnSpan: 1
                            Layout.fillWidth:  true
                            Layout.preferredWidth: 0
                            enabled:           !QGroundControl.dataLossTester.connected

                            model: [
                                qsTr("TCP"),
                                qsTr("UDP")
                            ]

                            Component.onCompleted: {
                                currentIndex = QGroundControl.dataLossTester.transportType
                            }

                            Connections {
                                target: QGroundControl.dataLossTester
                                function onTransportTypeChanged() {
                                    if (transportCombo.currentIndex !== QGroundControl.dataLossTester.transportType) {
                                        transportCombo.currentIndex = QGroundControl.dataLossTester.transportType
                                    }
                                }
                            }

                            onActivated: {
                                QGroundControl.dataLossTester.transportType = currentIndex
                            }
                        }

                        QGCLabel {
                            text: qsTr("Address:")
                            Layout.preferredWidth: 0
                        }
                        QGCTextField {
                            Layout.columnSpan: 1
                            Layout.fillWidth:  true
                            Layout.preferredWidth: 0
                            text:              QGroundControl.dataLossTester.address
                            placeholderText:   "127.0.0.1"
                            enabled:           !QGroundControl.dataLossTester.connected

                            onEditingFinished: QGroundControl.dataLossTester.address = text
                        }

                        QGCLabel {
                            text: qsTr("Port:")
                            Layout.preferredWidth: 0
                        }
                        QGCTextField {
                            Layout.columnSpan: 1
                            Layout.fillWidth:  true
                            Layout.preferredWidth: 0
                            text:              QGroundControl.dataLossTester.port
                            placeholderText:   "9000"
                            enabled:           !QGroundControl.dataLossTester.connected

                            onEditingFinished:  {
                                QGroundControl.dataLossTester.port = parseInt(text);
                            }
                        }

                        QGCLabel {
                            text: qsTr("Packets per test:")
                            Layout.preferredWidth: 0
                        }
                        QGCTextField {
                            Layout.columnSpan: 1
                            Layout.fillWidth:  true
                            Layout.preferredWidth: 0
                            text:              QGroundControl.dataLossTester.packetsPerTest
                            placeholderText:   "10000"
                            enabled:           !QGroundControl.dataLossTester.connected

                            onEditingFinished:  {
                                QGroundControl.dataLossTester.packetsPerTest = parseInt(text);
                            }
                        }

                        QGCLabel {
                            text: qsTr("Send interval (ms):")
                            Layout.preferredWidth: 0
                        }
                        QGCTextField {
                            Layout.columnSpan: 1
                            Layout.fillWidth:  true
                            Layout.preferredWidth: 0
                            text:              QGroundControl.dataLossTester.sendInterval
                            placeholderText:   "20"
                            enabled:           !QGroundControl.dataLossTester.connected

                            onEditingFinished:  {
                                QGroundControl.dataLossTester.sendInterval = parseInt(text);
                            }
                        }

                        QGCCheckBox {
                            Layout.columnSpan: 2
                            text:              qsTr("Low latency mode")
                            checked:           QGroundControl.dataLossTester.isLowLatencyMode === true
                            enabled:           !QGroundControl.dataLossTester.connected

                            onClicked:          {
                                QGroundControl.dataLossTester.isLowLatencyMode = checked
                            }
                        }

                        QGCCheckBox {
                            Layout.columnSpan: 2
                            text:              qsTr("Wait echo response")
                            checked:           QGroundControl.dataLossTester.shouldWait === true
                            enabled:           !QGroundControl.dataLossTester.connected

                            onClicked:          {
                                QGroundControl.dataLossTester.shouldWait = checked
                            }
                        }

                        QGCLabel {
                            text:    qsTr("Wait interval (ms):")
                            Layout.preferredWidth: 0
                            visible: QGroundControl.dataLossTester.shouldWait === true
                        }
                        QGCTextField {
                            Layout.columnSpan:  1
                            Layout.fillWidth:   true
                            Layout.preferredWidth: 0
                            text:               QGroundControl.dataLossTester.waitInterval
                            placeholderText:    "200"
                            enabled:            !QGroundControl.dataLossTester.connected
                            visible:            QGroundControl.dataLossTester.shouldWait === true

                            onEditingFinished:  {
                                QGroundControl.dataLossTester.waitInterval = parseInt(text);
                            }
                        }

                        QGCButton {
                            Layout.columnSpan:  1
                            Layout.fillWidth:   true
                            Layout.preferredWidth: 0
                            text:               qsTr("Start Test")
                            onClicked:          QGroundControl.dataLossTester.startTest()
                            enabled:            !QGroundControl.dataLossTester.connected
                        }

                        QGCButton {
                            Layout.columnSpan:  1
                            Layout.fillWidth:   true
                            Layout.preferredWidth: 0
                            text:               qsTr("Stop Test")
                            onClicked:          QGroundControl.dataLossTester.stopTest()
                            enabled:            QGroundControl.dataLossTester.connected
                        }

                        Rectangle {
                            Layout.columnSpan:      2
                            Layout.fillWidth:       true
                            Layout.preferredHeight: 1
                            Layout.topMargin:       ScreenTools.defaultFontPixelHeight * 0.5
                            Layout.bottomMargin:    ScreenTools.defaultFontPixelHeight * 0.5
                            color:                  qgcPal.text
                        }

                        QGCLabel {
                            Layout.columnSpan:  2
                            text:               qsTr("Messages to test:")
                            font.bold:          true
                        }

                        ColumnLayout {
                            id:                 messagesTable
                            Layout.columnSpan:  2
                            Layout.fillWidth:   true
                            spacing:            0

                            readonly property real rowHeight:   ScreenTools.defaultFontPixelHeight * 1.5
                            readonly property real cellPadding: ScreenTools.defaultFontPixelWidth  * 0.5

                            // ---------------------- Шапка ----------------------
                            Rectangle {
                                Layout.fillWidth:       true
                                Layout.preferredHeight: messagesTable.rowHeight
                                color:                  qgcPal.buttonHighlight
                                border.color:           qgcPal.text
                                border.width:           1

                                RowLayout {
                                    anchors.fill:        parent
                                    anchors.leftMargin:  messagesTable.cellPadding
                                    anchors.rightMargin: messagesTable.cellPadding

                                    QGCCheckBox {
                                        id:      masterCheck
                                        enabled: !QGroundControl.dataLossTester.connected

                                        Component.onCompleted: {
                                            checked = QGroundControl.dataLossTester.allMessagesEnabled
                                        }

                                        Connections {
                                            target: QGroundControl.dataLossTester
                                            function onAllMessagesEnabledChanged() {
                                                masterCheck.checked = QGroundControl.dataLossTester.allMessagesEnabled
                                            }
                                        }

                                        onClicked: {
                                            QGroundControl.dataLossTester.setAllMessagesEnabled(checked)
                                        }
                                    }

                                    QGCLabel {
                                        text:             qsTr("Message")
                                        color:            qgcPal.buttonHighlightText
                                        enabled:          masterCheck.enabled
                                        Layout.alignment: Qt.AlignVCenter

                                        MouseArea {
                                            anchors.fill: parent
                                            onClicked: {
                                                if (masterCheck.enabled) {
                                                    masterCheck.checked = !masterCheck.checked;
                                                    QGroundControl.dataLossTester.setAllMessagesEnabled(masterCheck.checked);
                                                }
                                            }
                                        }
                                    }
                                }
                            }

                            // ---------------------- Строки ----------------------
                            Repeater {
                                model: QGroundControl.dataLossTester.messagesModel

                                delegate: Rectangle {
                                    Layout.fillWidth:       true
                                    Layout.preferredHeight: messagesTable.rowHeight
                                    color:                  (index % 2 === 0) ? qgcPal.window : qgcPal.windowShade
                                    border.color:           qgcPal.text
                                    border.width:           1

                                    RowLayout {
                                        anchors.fill:        parent
                                        anchors.leftMargin:  messagesTable.cellPadding
                                        anchors.rightMargin: messagesTable.cellPadding

                                        QGCCheckBox {
                                            id:                     msgCheck
                                            text:                   modelData.name
                                            enabled:                !QGroundControl.dataLossTester.connected

                                            Component.onCompleted: {
                                                msgCheck.checked = modelData.active
                                            }

                                            Connections {
                                                target: modelData
                                                function onActiveChanged() {
                                                    msgCheck.checked = modelData.active
                                                }
                                            }

                                            onClicked: {
                                                modelData.active = msgCheck.checked
                                            }
                                        }
                                    }
                                }
                            }
                        }

                        Rectangle {
                            Layout.columnSpan:      2
                            Layout.fillWidth:       true
                            Layout.preferredHeight: 1
                            Layout.topMargin:       ScreenTools.defaultFontPixelHeight * 0.5
                            Layout.bottomMargin:    ScreenTools.defaultFontPixelHeight * 0.5
                            color:                  qgcPal.text
                        }

                        QGCLabel {
                            Layout.columnSpan: 2
                            text: qsTr("Message Generation Settings:")
                        }

                        QGCLabel {
                            Layout.columnSpan: 1
                            text: qsTr("Zero fill chance:")
                            Layout.preferredWidth: 0
                        }
                        QGCTextField {
                            Layout.columnSpan: 1
                            Layout.fillWidth:  true
                            Layout.preferredWidth: 0
                            text:              QGroundControl.dataLossTester.zeroFilledPacketChance * 100
                            placeholderText:   "50.0"
                            enabled:           !QGroundControl.dataLossTester.connected

                            onEditingFinished:  {
                                let value = parseFloat(text);
                                if (isNaN(value)) value = 50.0;
                                value = Math.min(Math.max(value, 0.0), 100.0);

                                text = value;
                                QGroundControl.dataLossTester.zeroFilledPacketChance = value / 100;
                            }
                        }

                        QGCLabel {
                            Layout.columnSpan: 1
                            text: qsTr("FTP Payload Size:")
                            Layout.preferredWidth: 0
                        }
                        QGCTextField {
                            Layout.columnSpan: 1
                            Layout.fillWidth:  true
                            Layout.preferredWidth: 0
                            text:              QGroundControl.dataLossTester.ftpPayloadSize
                            placeholderText:   "251"
                            enabled:           !QGroundControl.dataLossTester.connected

                            onEditingFinished:  {
                                let value = parseInt(text);
                                if (isNaN(value)) value = 251;
                                value = Math.floor(Math.min(Math.max(value, 1), 251));

                                text = value;
                                QGroundControl.dataLossTester.ftpPayloadSize = value;
                            }
                        }

                        Rectangle {
                            Layout.columnSpan:      2
                            Layout.fillWidth:       true
                            Layout.preferredHeight: 1
                            Layout.topMargin:       ScreenTools.defaultFontPixelHeight * 0.5
                            Layout.bottomMargin:    ScreenTools.defaultFontPixelHeight * 0.5
                            color:                  qgcPal.text
                        }

                        QGCButton {
                            Layout.columnSpan:  2
                            Layout.fillWidth:   true
                            text:               qsTr("Reset Settings")
                            onClicked:          QGroundControl.dataLossTester.resetSettings()
                            enabled:            !QGroundControl.dataLossTester.connected
                        }
                    }
                }
            }

            // Разделитель между колонками
            Rectangle {
                Layout.fillHeight:      true
                Layout.preferredWidth:  1
                color:                  qgcPal.text
            }

            // ───────────────────────────────────────────────────────────────
            // ПРАВАЯ КОЛОНКА — Statistics
            // ───────────────────────────────────────────────────────────────
            Flickable {
                id:                 statsFlick
                Layout.fillHeight:  true
                Layout.fillWidth:   true
                Layout.minimumWidth: ScreenTools.defaultFontPixelWidth * 40
                clip:               true
                contentWidth:       statsContentColumn.implicitWidth
                contentHeight:      statsContentColumn.implicitHeight
                boundsBehavior:     Flickable.StopAtBounds

                ScrollBar.vertical:   ScrollBar { }
                ScrollBar.horizontal: ScrollBar { policy: ScrollBar.AsNeeded }

                ColumnLayout {
                    id:      statsContentColumn
                    width:   Math.max(statsFlick.width, messageTable.Layout.preferredWidth)
                    spacing: ScreenTools.defaultFontPixelHeight * 0.25

                    // ---------- Test history list ----------
                    ColumnLayout {
                        id:                 historyTable
                        Layout.fillWidth:   true
                        spacing:            0

                        readonly property real colIdx:      ScreenTools.defaultFontPixelWidth *  6
                        readonly property real colDur:      ScreenTools.defaultFontPixelWidth * 10
                        readonly property real colSent:     ScreenTools.defaultFontPixelWidth * 10
                        readonly property real colRecv:     ScreenTools.defaultFontPixelWidth * 10
                        readonly property real colLost:     ScreenTools.defaultFontPixelWidth * 10
                        readonly property real colLossPct:  ScreenTools.defaultFontPixelWidth * 10
                        readonly property real rowHeight:   ScreenTools.defaultFontPixelHeight * 1.5
                        readonly property real cellPadding: ScreenTools.defaultFontPixelWidth  * 0.5

                        QGCLabel {
                            Layout.fillWidth:    true
                            Layout.bottomMargin: ScreenTools.defaultFontPixelHeight * 0.5
                            text:                qsTr("Test history:")
                            font.bold:           true
                        }

                        // Шапка
                        Rectangle {
                            Layout.fillWidth:       true
                            Layout.preferredHeight: historyTable.rowHeight
                            color:                  qgcPal.buttonHighlight
                            border.color:           qgcPal.text
                            border.width:           1

                            RowLayout {
                                anchors.fill:        parent
                                anchors.leftMargin:  historyTable.cellPadding
                                anchors.rightMargin: historyTable.cellPadding
                                spacing:             historyTable.cellPadding

                                QGCLabel { Layout.preferredWidth: historyTable.colIdx;     text: qsTr("#");         font.bold: true; color: qgcPal.buttonHighlightText }
                                QGCLabel { Layout.preferredWidth: historyTable.colDur;     text: qsTr("Duration");  font.bold: true; color: qgcPal.buttonHighlightText; horizontalAlignment: Text.AlignRight }
                                QGCLabel { Layout.preferredWidth: historyTable.colSent;    text: qsTr("Sent");      font.bold: true; color: qgcPal.buttonHighlightText; horizontalAlignment: Text.AlignRight }
                                QGCLabel { Layout.preferredWidth: historyTable.colRecv;    text: qsTr("Received");  font.bold: true; color: qgcPal.buttonHighlightText; horizontalAlignment: Text.AlignRight }
                                QGCLabel { Layout.preferredWidth: historyTable.colLost;    text: qsTr("Seq lost");  font.bold: true; color: qgcPal.buttonHighlightText; horizontalAlignment: Text.AlignRight }
                                QGCLabel { Layout.preferredWidth: historyTable.colLossPct; text: qsTr("Loss %");    font.bold: true; color: qgcPal.buttonHighlightText; horizontalAlignment: Text.AlignRight }
                            }
                        }

                        // Строки истории
                        Repeater {
                            model: QGroundControl.dataLossTester.testHistory

                            delegate: Rectangle {
                                id:     historyRow
                                Layout.fillWidth:       true
                                Layout.preferredHeight: historyTable.rowHeight
                                border.color:           qgcPal.text
                                border.width:           1

                                readonly property bool isActive: modelData === QGroundControl.dataLossTester.activeTest

                                color: isActive
                                       ? qgcPal.buttonHighlight
                                       : ((index % 2 === 0) ? qgcPal.window : qgcPal.windowShade)

                                readonly property color textColor: isActive
                                                                   ? qgcPal.buttonHighlightText
                                                                   : qgcPal.text

                                RowLayout {
                                    anchors.fill:        parent
                                    anchors.leftMargin:  historyTable.cellPadding
                                    anchors.rightMargin: historyTable.cellPadding
                                    spacing:             historyTable.cellPadding

                                    QGCLabel {
                                        Layout.preferredWidth: historyTable.colIdx
                                        text:                  "#" + (index + 1)
                                        color:                 historyRow.textColor
                                        font.bold:             historyRow.isActive
                                    }
                                    QGCLabel {
                                        Layout.preferredWidth: historyTable.colDur
                                        text:                  modelData.elapsedSeconds.toFixed(1) + " s"
                                        color:                 historyRow.textColor
                                        horizontalAlignment:   Text.AlignRight
                                    }
                                    QGCLabel {
                                        Layout.preferredWidth: historyTable.colSent
                                        text:                  modelData.packetsSent
                                        color:                 historyRow.textColor
                                        horizontalAlignment:   Text.AlignRight
                                    }
                                    QGCLabel {
                                        Layout.preferredWidth: historyTable.colRecv
                                        text:                  modelData.packetsReceived
                                        color:                 historyRow.textColor
                                        horizontalAlignment:   Text.AlignRight
                                    }
                                    QGCLabel {
                                        Layout.preferredWidth: historyTable.colLost
                                        text:                  modelData.packetsLostBySequence
                                        color: (modelData.packetsLostBySequence / modelData.packetsSent) >= 0.02
                                                ? qgcPal.colorRed
                                                : modelData.packetsLostBySequence > 0
                                                    ? qgcPal.colorOrange
                                                    : qgcPal.text
                                        horizontalAlignment:   Text.AlignRight
                                    }
                                    QGCLabel {
                                        Layout.preferredWidth: historyTable.colLossPct
                                        text: {
                                            const sent = modelData.packetsSent
                                            if (sent <= 0) return "0.00 %"
                                            return (100.0 * modelData.packetsLostBySequence / sent).toFixed(2) + " %"
                                        }
                                        color: (modelData.packetsLostBySequence / modelData.packetsSent) >= 0.02
                                                ? qgcPal.colorRed
                                                : modelData.packetsLostBySequence > 0
                                                    ? qgcPal.colorOrange
                                                    : qgcPal.text

                                        horizontalAlignment: Text.AlignRight
                                    }
                                }

                                MouseArea {
                                    anchors.fill: parent
                                    // Переключение запрещено во время теста
                                    enabled:      !QGroundControl.dataLossTester.connected
                                    cursorShape:  enabled ? Qt.PointingHandCursor : Qt.ArrowCursor
                                    onClicked:    QGroundControl.dataLossTester.setActiveTest(modelData)
                                }
                            }
                        }

                        RowLayout {
                            Layout.fillWidth: true
                            spacing:          ScreenTools.defaultFontPixelWidth
                            Layout.topMargin:       ScreenTools.defaultFontPixelHeight * 0.5

                            QGCButton {
                                text: qsTr("Save Selected log")
                                enabled: !QGroundControl.dataLossTester.connected
                                         && QGroundControl.dataLossTester.activeTest
                                         && QGroundControl.dataLossTester.activeTest.logEntryCount > 0
                                onClicked: saveLogFileDialog.open()

                                FileDialog {
                                    id: saveLogFileDialog
                                    title: qsTr("Save test log as CSV")
                                    selectExisting: false
                                    nameFilters: [ qsTr("CSV files (*.csv)"), qsTr("All files (*)") ]
                                    folder: QGroundControl.dataLossTester.defaultLogFolder()
                                    onAccepted: {
                                        QGroundControl.dataLossTester.saveActiveLogToFile(fileUrl)
                                    }
                                }
                            }

                            Item {
                                Layout.fillWidth: true
                            }

                            QGCButton {
                                text: qsTr("Delete selected")
                                enabled: !QGroundControl.dataLossTester.connected
                                         && QGroundControl.dataLossTester.testHistory.length > 0
                                onClicked: QGroundControl.dataLossTester.removeTestRecord(
                                               QGroundControl.dataLossTester.activeTest)
                            }

                            QGCButton {
                                text: qsTr("Clear history")
                                enabled: !QGroundControl.dataLossTester.connected
                                         && QGroundControl.dataLossTester.testHistory.length > 0
                                onClicked: QGroundControl.dataLossTester.clearTestHistory()
                            }
                        }

                        Rectangle {
                            Layout.fillWidth:       true
                            Layout.preferredHeight: 1
                            Layout.topMargin:       ScreenTools.defaultFontPixelHeight * 0.5
                            Layout.bottomMargin:    ScreenTools.defaultFontPixelHeight * 0.5
                            color:                  qgcPal.text
                        }
                    }

                    QGCLabel {
                        Layout.fillWidth: true
                        text:             qsTr("Statistics")
                        font.bold:        true
                        font.pointSize:   ScreenTools.defaultFontPointSize * 1.15
                    }

                    function pct(value) {
                        const total = QGroundControl.dataLossTester.activeTest.packetsSent;
                        if (total <= 0) return "0.00";
                        return (100.0 * value / total).toFixed(2);
                    }

                    // ---------- General statistics ----------
                    QGCLabel {
                        Layout.fillWidth:  true
                        text:              qsTr("General statistics:")
                        font.bold:         true
                    }

                    GridLayout {
                        Layout.fillWidth: true
                        columns:          2
                        columnSpacing:    ScreenTools.defaultFontPixelWidth
                        rowSpacing:       ScreenTools.defaultFontPixelHeight * 0.25

                        QGCLabel {
                            text: qsTr("elapsed time:")
                        }
                        QGCLabel {
                            text: QGroundControl.dataLossTester.activeTest.elapsedSeconds.toFixed(2) + " s"
                        }

                        QGCLabel {
                            text: qsTr("lost by sequence:")
                        }
                        QGCLabel {
                            text:   QGroundControl.dataLossTester.activeTest.packetsLostBySequence + "  (" + statsContentColumn.pct(QGroundControl.dataLossTester.activeTest.packetsLostBySequence) + " %)"
                            color:  (QGroundControl.dataLossTester.activeTest.packetsLostBySequence / QGroundControl.dataLossTester.activeTest.packetsSent) >= 0.02
                                        ? qgcPal.colorRed
                                        : QGroundControl.dataLossTester.activeTest.packetsLostBySequence > 0
                                            ? qgcPal.colorOrange
                                            : qgcPal.text
                        }

                        QGCLabel {
                            text: qsTr("wait timeouts:")
                        }
                        QGCLabel {
                            text:  QGroundControl.dataLossTester.activeTest.waitTimeouts + "  (" + statsContentColumn.pct(QGroundControl.dataLossTester.activeTest.waitTimeouts) + " %)"
                            color: QGroundControl.dataLossTester.activeTest.waitTimeouts > 0
                                       ? qgcPal.colorOrange
                                       : qgcPal.text
                        }

                        QGCLabel {
                            text: qsTr("unexpected:")
                        }
                        QGCLabel {
                            text:  QGroundControl.dataLossTester.activeTest.unexpectedTotal + "  (" + statsContentColumn.pct(QGroundControl.dataLossTester.activeTest.unexpectedTotal) + " %)"
                            color: QGroundControl.dataLossTester.activeTest.unexpectedTotal > 0
                                    ? qgcPal.colorOrange
                                    : qgcPal.text
                        }
                    }

                    ColumnLayout {
                        id:                 speedTable
                        Layout.fillWidth:   true
                        spacing:            0

                        readonly property real colDirection:   ScreenTools.defaultFontPixelWidth * 12
                        readonly property real colPackets:     ScreenTools.defaultFontPixelWidth * 16
                        readonly property real colPacketsRate: ScreenTools.defaultFontPixelWidth * 14
                        readonly property real colBytes:       ScreenTools.defaultFontPixelWidth * 16
                        readonly property real colBytesRate:   ScreenTools.defaultFontPixelWidth * 14
                        readonly property real rowHeight:      ScreenTools.defaultFontPixelHeight * 1.5
                        readonly property real cellPadding:    ScreenTools.defaultFontPixelWidth  * 0.5

                        Rectangle {
                            Layout.fillWidth:       true
                            Layout.preferredHeight: speedTable.rowHeight
                            color:                  qgcPal.buttonHighlight
                            border.color:           qgcPal.text
                            border.width:           1

                            RowLayout {
                                anchors.fill:        parent
                                anchors.leftMargin:  speedTable.cellPadding
                                anchors.rightMargin: speedTable.cellPadding
                                spacing:             speedTable.cellPadding

                                QGCLabel {
                                    Layout.preferredWidth: speedTable.colDirection;
                                    text:                  qsTr("Direction");
                                    font.bold:             true;
                                    color:                 qgcPal.buttonHighlightText
                                }
                                QGCLabel {
                                    Layout.preferredWidth: speedTable.colPackets;
                                    text:                  qsTr("Packets");
                                    font.bold:             true;
                                    horizontalAlignment:   Text.AlignRight;
                                    color:                 qgcPal.buttonHighlightText
                                }
                                QGCLabel {
                                    Layout.preferredWidth: speedTable.colPacketsRate;
                                    text:                  qsTr("Packets/s");
                                    font.bold:             true;
                                    horizontalAlignment:   Text.AlignRight;
                                    color:                 qgcPal.buttonHighlightText
                                }
                                QGCLabel {
                                    Layout.preferredWidth: speedTable.colBytes;
                                    text:                  qsTr("Bytes");
                                    font.bold:             true;
                                    horizontalAlignment:   Text.AlignRight;
                                    color:                 qgcPal.buttonHighlightText
                                }
                                QGCLabel {
                                    Layout.preferredWidth: speedTable.colBytesRate;
                                    text:                  qsTr("Bytes/s");
                                    font.bold:             true;
                                    horizontalAlignment:   Text.AlignRight;
                                    color:                 qgcPal.buttonHighlightText
                                }
                            }
                        }

                        Rectangle {
                            Layout.fillWidth:       true
                            Layout.preferredHeight: speedTable.rowHeight
                            color:                  qgcPal.window
                            border.color:           qgcPal.text
                            border.width:           1

                            RowLayout {
                                anchors.fill:        parent
                                anchors.leftMargin:  speedTable.cellPadding
                                anchors.rightMargin: speedTable.cellPadding
                                spacing:             speedTable.cellPadding

                                QGCLabel {
                                    Layout.preferredWidth: speedTable.colDirection;
                                    text:                  qsTr("Sent")
                                }
                                QGCLabel {
                                    Layout.preferredWidth: speedTable.colPackets;
                                    text:                  QGroundControl.dataLossTester.activeTest.packetsSent;
                                    horizontalAlignment:   Text.AlignRight
                                }
                                QGCLabel {
                                    Layout.preferredWidth: speedTable.colPacketsRate;
                                    text:                  QGroundControl.dataLossTester.activeTest.packetsSentPerSec.toFixed(2);
                                    horizontalAlignment:   Text.AlignRight
                                }
                                QGCLabel {
                                    Layout.preferredWidth: speedTable.colBytes;
                                    text:                  QGroundControl.dataLossTester.activeTest.bytesSent;
                                    horizontalAlignment:   Text.AlignRight
                                }
                                QGCLabel {
                                    Layout.preferredWidth: speedTable.colBytesRate;
                                    text:                  QGroundControl.dataLossTester.activeTest.bytesSentPerSec.toFixed(1);
                                    horizontalAlignment:   Text.AlignRight
                                }
                            }
                        }

                        Rectangle {
                            Layout.fillWidth:       true
                            Layout.preferredHeight: speedTable.rowHeight
                            color:                  qgcPal.windowShade
                            border.color:           qgcPal.text
                            border.width:           1

                            RowLayout {
                                anchors.fill:        parent
                                anchors.leftMargin:  speedTable.cellPadding
                                anchors.rightMargin: speedTable.cellPadding
                                spacing:             speedTable.cellPadding

                                QGCLabel {
                                    Layout.preferredWidth: speedTable.colDirection
                                    text:                  qsTr("Received")
                                }
                                QGCLabel {
                                    Layout.preferredWidth: speedTable.colPackets
                                    text:                  QGroundControl.dataLossTester.activeTest.packetsReceived
                                    horizontalAlignment:   Text.AlignRight
                                }
                                QGCLabel {
                                    Layout.preferredWidth: speedTable.colPacketsRate;
                                    text:                  QGroundControl.dataLossTester.activeTest.packetsReceivedPerSec.toFixed(2);
                                    horizontalAlignment:   Text.AlignRight
                                }
                                QGCLabel {
                                    Layout.preferredWidth: speedTable.colBytes;
                                    text:                  QGroundControl.dataLossTester.activeTest.bytesReceived;
                                    horizontalAlignment:   Text.AlignRight
                                }
                                QGCLabel {
                                    Layout.preferredWidth: speedTable.colBytesRate;
                                    text:                  QGroundControl.dataLossTester.activeTest.bytesReceivedPerSec.toFixed(1);
                                    horizontalAlignment:   Text.AlignRight
                                }
                            }
                        }
                    }

                    Rectangle {
                        Layout.fillWidth:       true
                        Layout.preferredHeight: 1
                        Layout.topMargin:       ScreenTools.defaultFontPixelHeight * 0.5
                        Layout.bottomMargin:    ScreenTools.defaultFontPixelHeight * 0.5
                        color:                  qgcPal.text
                    }

                    QGCLabel {
                        Layout.fillWidth:  true
                        text:              qsTr("Per-message statistics:")
                        font.bold:         true
                    }

                    // ---------- Таблица per-message ----------
                    ColumnLayout {
                        id:                     messageTable
                        Layout.fillWidth:       true
                        Layout.preferredWidth:  950
                        spacing:                0

                        readonly property real colMessage:     ScreenTools.defaultFontPixelWidth * 24
                        readonly property real colSent:        ScreenTools.defaultFontPixelWidth *  7
                        readonly property real colReceived:    ScreenTools.defaultFontPixelWidth *  8
                        readonly property real colUnexpected:  ScreenTools.defaultFontPixelWidth * 10
                        readonly property real colHashErrors:  ScreenTools.defaultFontPixelWidth * 10
                        readonly property real colSeqLost:     ScreenTools.defaultFontPixelWidth *  8
                        readonly property real coltimeouts:    ScreenTools.defaultFontPixelWidth * 10
                        readonly property real colRtt:         ScreenTools.defaultFontPixelWidth *  8
                        readonly property real colAvg:         ScreenTools.defaultFontPixelWidth *  6
                        readonly property real colMin:         ScreenTools.defaultFontPixelWidth *  6
                        readonly property real colP50:         ScreenTools.defaultFontPixelWidth *  6
                        readonly property real colP95:         ScreenTools.defaultFontPixelWidth *  6
                        readonly property real colP99:         ScreenTools.defaultFontPixelWidth *  6
                        readonly property real colMax:         ScreenTools.defaultFontPixelWidth *  6
                        readonly property real rowHeight:      ScreenTools.defaultFontPixelHeight * 1.7
                        readonly property real cellPadding:    ScreenTools.defaultFontPixelWidth  * 0.5

                        // Шапка
                        Rectangle {
                            Layout.fillWidth:       true
                            Layout.preferredHeight: messageTable.rowHeight
                            color:                  qgcPal.buttonHighlight
                            border.color:           qgcPal.text
                            border.width:           1

                            RowLayout {
                                anchors.fill:        parent
                                anchors.leftMargin:  messageTable.cellPadding
                                anchors.rightMargin: messageTable.cellPadding
                                spacing:             messageTable.cellPadding

                                QGCLabel {
                                    Layout.preferredWidth: messageTable.colMessage;
                                    text:                  qsTr("Message");
                                    font.bold:             true;
                                    color:                 qgcPal.buttonHighlightText
                                }
                                QGCLabel {
                                    Layout.preferredWidth: messageTable.colSent;
                                    text:                  qsTr("Sent");
                                    font.bold:             true;
                                    horizontalAlignment:   Text.AlignRight;
                                    color:                 qgcPal.buttonHighlightText
                                }
                                QGCLabel {
                                    Layout.preferredWidth: messageTable.colReceived;
                                    text:                  qsTr("Received");
                                    font.bold:             true;
                                    horizontalAlignment:   Text.AlignRight;
                                    color:                 qgcPal.buttonHighlightText
                                }
                                QGCLabel {
                                    Layout.preferredWidth: messageTable.colUnexpected;
                                    text:                  qsTr("Unexpected");
                                    font.bold:             true;
                                    horizontalAlignment:   Text.AlignRight;
                                    color:                 qgcPal.buttonHighlightText
                                }
                                QGCLabel {
                                    Layout.preferredWidth: messageTable.colHashErrors;
                                    text:                  qsTr("Hash Errors");
                                    font.bold:             true;
                                    horizontalAlignment:   Text.AlignRight;
                                    color:                 qgcPal.buttonHighlightText
                                }
                                QGCLabel {
                                    Layout.preferredWidth: messageTable.colSeqLost;
                                    text:                  qsTr("Seq lost");
                                    font.bold:             true;
                                    horizontalAlignment:   Text.AlignRight;
                                    color:                 qgcPal.buttonHighlightText
                                }
                                QGCLabel {
                                    Layout.preferredWidth: messageTable.coltimeouts;
                                    text:                  qsTr("Timeouts");
                                    font.bold:             true;
                                    horizontalAlignment:   Text.AlignRight;
                                    color:                 qgcPal.buttonHighlightText
                                }
                                QGCLabel {
                                    Layout.preferredWidth: messageTable.colRtt;
                                    text:                  qsTr("RTT ms:");
                                    font.bold:             true;
                                    horizontalAlignment:   Text.AlignRight;
                                    color:                 qgcPal.buttonHighlightText
                                }
                                QGCLabel {
                                    Layout.preferredWidth: messageTable.colAvg;
                                    text:                  qsTr("Avg");
                                    font.bold:             true;
                                    horizontalAlignment:   Text.AlignRight;
                                    color:                 qgcPal.buttonHighlightText
                                }
                                QGCLabel {
                                    Layout.preferredWidth: messageTable.colMin;
                                    text:                  qsTr("Min");
                                    font.bold:             true;
                                    horizontalAlignment:   Text.AlignRight;
                                    color:                 qgcPal.buttonHighlightText
                                }
                                QGCLabel {
                                    Layout.preferredWidth: messageTable.colMax;
                                    text:                  qsTr("Max");
                                    font.bold:             true;
                                    horizontalAlignment:   Text.AlignRight;
                                    color:                 qgcPal.buttonHighlightText
                                }
                                QGCLabel {
                                    Layout.preferredWidth: messageTable.colP50;
                                    text:                  qsTr("P50");
                                    font.bold:             true;
                                    horizontalAlignment:   Text.AlignRight;
                                    color:                 qgcPal.buttonHighlightText
                                }
                                QGCLabel {
                                    Layout.preferredWidth: messageTable.colP95;
                                    text:                  qsTr("P95");
                                    font.bold:             true;
                                    horizontalAlignment:   Text.AlignRight;
                                    color:                 qgcPal.buttonHighlightText
                                }
                                QGCLabel {
                                    Layout.preferredWidth: messageTable.colP99;
                                    text:                  qsTr("P99");
                                    font.bold:             true;
                                    horizontalAlignment:   Text.AlignRight;
                                    color:                 qgcPal.buttonHighlightText
                                }
                            }
                        }

                        // Строки
                        Repeater {
                            model: QGroundControl.dataLossTester.activeTest.messagesStats

                            delegate: Rectangle {
                                Layout.fillWidth:       true
                                Layout.preferredHeight: messageTable.rowHeight
                                color:                  (index % 2 === 0) ? qgcPal.window : qgcPal.windowShade
                                border.color:           qgcPal.text
                                border.width:           1

                                RowLayout {
                                    anchors.fill:        parent
                                    anchors.leftMargin:  messageTable.cellPadding
                                    anchors.rightMargin: messageTable.cellPadding
                                    spacing:             messageTable.cellPadding

                                    QGCLabel {
                                        Layout.preferredWidth: messageTable.colMessage
                                        text:                  modelData.name
                                        elide:                 Text.ElideRight
                                        color:                 (modelData.seqLost + modelData.timeouts) > 0 ? qgcPal.colorOrange : qgcPal.text
                                    }
                                    QGCLabel {
                                        Layout.preferredWidth: messageTable.colSent;
                                        text:                  modelData.sent;
                                        horizontalAlignment:   Text.AlignRight
                                    }
                                    QGCLabel {
                                        Layout.preferredWidth: messageTable.colReceived
                                        text:                  modelData.received
                                        horizontalAlignment:   Text.AlignRight
                                    }
                                    QGCLabel {
                                        Layout.preferredWidth: messageTable.colUnexpected
                                        text:                  modelData.unexpected
                                        horizontalAlignment:   Text.AlignRight
                                        color:                 modelData.unexpected > 0 ? qgcPal.colorOrange : qgcPal.text
                                    }
                                    QGCLabel {
                                        Layout.preferredWidth: messageTable.colHashErrors
                                        text:                  modelData.hashMismatch
                                        horizontalAlignment:   Text.AlignRight
                                    }
                                    QGCLabel {
                                        Layout.preferredWidth: messageTable.colSeqLost
                                        text:                  modelData.seqLost
                                        horizontalAlignment:   Text.AlignRight
                                        color:                 modelData.seqLost > 0 ? qgcPal.colorOrange : qgcPal.text
                                    }
                                    QGCLabel {
                                        Layout.preferredWidth: messageTable.coltimeouts
                                        text:                  modelData.timeouts
                                        horizontalAlignment:   Text.AlignRight
                                        color:                 modelData.timeouts > 0 ? qgcPal.colorOrange : qgcPal.text
                                    }
                                    QGCLabel {
                                        Layout.preferredWidth: messageTable.colRtt
                                        text:                  ""
                                        horizontalAlignment:   Text.AlignRight
                                    }
                                    QGCLabel {
                                        Layout.preferredWidth: messageTable.colAvg
                                        text:                  modelData.rttAvgMs > 0 ? modelData.rttAvgMs.toFixed(2) : "-"
                                        horizontalAlignment:   Text.AlignRight
                                    }
                                    QGCLabel {
                                        Layout.preferredWidth: messageTable.colMin
                                        text:                  modelData.received > 0 ? modelData.rttMinMs.toFixed(1) : "-"
                                        horizontalAlignment:   Text.AlignRight
                                    }
                                    QGCLabel {
                                        Layout.preferredWidth: messageTable.colMax
                                        text:                  modelData.received > 0 ? modelData.rttMaxMs.toFixed(1) : "-"
                                        horizontalAlignment:   Text.AlignRight
                                        color:                 modelData.rttMaxMs > modelData.rttP99Ms * 2 ? qgcPal.colorOrange : qgcPal.text
                                    }
                                    QGCLabel {
                                        Layout.preferredWidth: messageTable.colP50
                                        text:                  modelData.received > 0 ? modelData.rttP50Ms.toFixed(1) : "-"
                                        horizontalAlignment:   Text.AlignRight
                                    }
                                    QGCLabel {
                                        Layout.preferredWidth: messageTable.colP95
                                        text:                  modelData.received > 0 ? modelData.rttP95Ms.toFixed(1) : "-"
                                        horizontalAlignment:   Text.AlignRight
                                    }
                                    QGCLabel {
                                        Layout.preferredWidth: messageTable.colP99
                                        text:                  modelData.received > 0 ? modelData.rttP99Ms.toFixed(1) : "-"
                                        horizontalAlignment:   Text.AlignRight
                                        color:                 modelData.rttP99Ms > modelData.rttP50Ms * 2 ? qgcPal.colorOrange : qgcPal.text
                                    }
                                }
                            }
                        }

                        // Итоговая строка
                        Rectangle {
                            Layout.fillWidth:       true
                            Layout.preferredHeight: messageTable.rowHeight
                            color:                  qgcPal.windowShade
                            border.color:           qgcPal.text
                            border.width:           1

                            RowLayout {
                                anchors.fill:        parent
                                anchors.leftMargin:  messageTable.cellPadding
                                anchors.rightMargin: messageTable.cellPadding
                                spacing:             messageTable.cellPadding

                                QGCLabel {
                                    Layout.preferredWidth: messageTable.colMessage;
                                    text:                  qsTr("Total");
                                    font.bold:             true
                                }
                                QGCLabel {
                                    Layout.preferredWidth: messageTable.colSent;
                                    text:                  QGroundControl.dataLossTester.activeTest.packetsSent;
                                    horizontalAlignment:   Text.AlignRight;
                                    font.bold:             true
                                }
                                QGCLabel {
                                    Layout.preferredWidth: messageTable.colReceived;
                                    text:                  QGroundControl.dataLossTester.activeTest.packetsReceived;
                                    horizontalAlignment:   Text.AlignRight;
                                    font.bold:             true
                                }
                                QGCLabel {
                                    Layout.preferredWidth: messageTable.colUnexpected
                                    text:                  QGroundControl.dataLossTester.activeTest.unexpectedTotal
                                    horizontalAlignment:   Text.AlignRight
                                    font.bold:             true
                                    color:                 QGroundControl.dataLossTester.activeTest.unexpectedTotal > 0 ? qgcPal.colorOrange : qgcPal.text
                                }
                                QGCLabel {
                                    Layout.preferredWidth: messageTable.colHashErrors
                                    text:                  QGroundControl.dataLossTester.activeTest.hashMismatchTotal
                                    horizontalAlignment:   Text.AlignRight
                                    font.bold:             true
                                }
                                QGCLabel {
                                    Layout.preferredWidth: messageTable.colSeqLost
                                    text:                  QGroundControl.dataLossTester.activeTest.packetsLostBySequence
                                    horizontalAlignment:   Text.AlignRight
                                    font.bold:             true
                                    color:                 QGroundControl.dataLossTester.activeTest.packetsLostBySequence > 0 ? qgcPal.colorOrange : qgcPal.text
                                }
                                QGCLabel {
                                    Layout.preferredWidth: messageTable.coltimeouts
                                    text:                  QGroundControl.dataLossTester.activeTest.waitTimeouts
                                    horizontalAlignment:   Text.AlignRight
                                    font.bold:             true
                                    color:                 QGroundControl.dataLossTester.activeTest.waitTimeouts > 0 ? qgcPal.colorOrange : qgcPal.text
                                }
                                QGCLabel {
                                    Layout.preferredWidth: messageTable.colRtt;
                                    text:                  "";
                                    font.bold:             true
                                }
                                QGCLabel {
                                    Layout.preferredWidth: messageTable.colAvg;
                                    text:                  "";
                                    font.bold:             true
                                }
                                QGCLabel {
                                    Layout.preferredWidth: messageTable.colMin;
                                    text:                  "";
                                    font.bold:             true
                                }
                                QGCLabel {
                                    Layout.preferredWidth: messageTable.colMax;
                                    text:                  "";
                                    font.bold:             true
                                }
                                QGCLabel {
                                    Layout.preferredWidth: messageTable.colP50;
                                    text:                  "";
                                    font.bold:             true
                                }
                                QGCLabel {
                                    Layout.preferredWidth: messageTable.colP95;
                                    text:                  "";
                                    font.bold:             true
                                }
                                QGCLabel {
                                    Layout.preferredWidth: messageTable.colP99;
                                    text:                  "";
                                    font.bold:             true
                                }
                            }
                        }
                    }
                }
            }
        }
    }
}
