/****************************************************************************
 *
 * (c) 2009-2020 QGROUNDCONTROL PROJECT <http://www.qgroundcontrol.org>
 *
 * QGroundControl is licensed according to the terms in the file
 * COPYING.md in the root of the source code directory.
 *
 ****************************************************************************/

import QtQuick                  2.11
import QtQuick.Controls         2.4

import QGroundControl                       1.0
import QGroundControl.Controls              1.0
import QGroundControl.ScreenTools           1.0
import QGroundControl.Palette               1.0

Item {
    id:                     _root
    implicitWidth:          selectorBtn.implicitWidth + connectBtn.implicitWidth
    implicitHeight:         _buttonHeight

    readonly property int _buttonHeight: Math.round(ScreenTools.defaultFontPixelHeight * 2)

    property var    _linkManager:   QGroundControl.linkManager
    property var    _configList:    _linkManager ? _linkManager.linkConfigurations : null
    property var    _currentConfig: null
    property var    _rgMenuItems:   []

    readonly property color _baseColor:             "#3a3a3a"
    readonly property color _hoverColor:            "#4a4a4a"
    readonly property color _pressColor:            "#505050"
    readonly property color _disabledColor:         "#333333"
    readonly property color _textColor:             "#ffffff"
    readonly property color _disabledTextColor:     "#777777"
    readonly property color _arrowColor:            "#c8c8c8"
    readonly property color _baseButtonColor:       qgcPal.button
    readonly property color _hoverButtonColor:      qgcPal.buttonHighlight
    readonly property color _pressButtonColor:      Qt.darker(qgcPal.buttonHighlight, 1.15)
    readonly property color _disabledButtonColor:   qgcPal.windowShade
    readonly property color _buttonTextColor:       "#ffffff"
    readonly property color _buttonActiveTextColor: "#000000"

    readonly property bool _currentConnected: {
        if (!_currentConfig || !_currentConfig.link) return false
        return _currentConfig.link.isConnected === true
    }

    readonly property bool showIndicator: {
        if (!_configList) return false
        for (var i = 0; i < _configList.count; i++) {
            if (!_configList.get(i).dynamic) return true
        }
        return false
    }

    QGCPalette {
        id:                 qgcPal
        colorGroupEnabled:  enabled
    }

    function ensureValidSelection() {
        if (!_configList) { _currentConfig = null; return }

        if (_currentConfig) {
            for (var i = 0; i < _configList.count; i++) {
                if (_configList.get(i) === _currentConfig) return
            }
            var autoLinks = _linkManager ? _linkManager.autoConnectLinks : []
            for (var k = 0; k < autoLinks.length; k++) {
                if (autoLinks[k].config === _currentConfig) return
            }
        }

        _currentConfig = null
        for (var j = 0; j < _configList.count; j++) {
            var cfg = _configList.get(j)
            if (!cfg.dynamic) { _currentConfig = cfg; return }
        }
    }

    function rebuildMenu() {
        for (var i = 0; i < _rgMenuItems.length; i++) {
            linkSelectionMenu.removeItem(_rgMenuItems[i])
            _rgMenuItems[i].destroy()
        }
        _rgMenuItems.length = 0
        if (!_configList) return
        var idx = 0
        for (var j = 0; j < _configList.count; j++) {
            var cfg = _configList.get(j)
            if (cfg.dynamic) continue
            var item = linkSelectionMenuItemComponent.createObject(null, {
                "configObject": cfg      
            })
            _rgMenuItems.push(item)
            linkSelectionMenu.insertItem(idx++, item)
        }

        var autoLinks = _linkManager ? _linkManager.autoConnectLinks : []
        if (autoLinks && autoLinks.length > 0) {
            if (idx > 0) {
                var sep = menuSeparatorComponent.createObject(null)
                _rgMenuItems.push(sep)
                linkSelectionMenu.insertItem(idx++, sep)
            }
            for (var k = 0; k < autoLinks.length; k++) {
                var al = autoLinks[k]
                var autoItem = autoConnectMenuItemComponent.createObject(null, {
                    "text":         "● " + al.type + ": " + al.name,
                    "configObject": al.config
                })
                _rgMenuItems.push(autoItem)
                linkSelectionMenu.insertItem(idx++, autoItem)
            }
        }
    }

    function selectConfig(cfg) { _currentConfig = cfg }

    function toggleConnection() {
        if (!_currentConfig) return
        if (_currentConnected) {
            _currentConfig.link.disconnect()
        } else {
            _linkManager.createConnectedLink(_currentConfig)
        }
    }

    Component.onCompleted: { ensureValidSelection(); rebuildMenu() }

    Connections {
        target: _configList
        onCountChanged: { ensureValidSelection(); rebuildMenu() }
    }

    Connections {
        target: _linkManager
        onAutoConnectLinksChanged: {
            ensureValidSelection()
            rebuildMenu()
        }
    }

    TextMetrics {
        id:                 connectBtnMetrics
        font.pointSize:     ScreenTools.mediumFontPointSize
        text:               qsTr("Disconnect")
    }

    Row {
        id:                     contentRow
        anchors.verticalCenter: parent.verticalCenter
        spacing:                0

        Rectangle {
            id:                     selectorBtn
            implicitWidth:          Math.min(selectorLabel.implicitWidth, 200) + 44
            implicitHeight:         _root._buttonHeight
            height:                 _root._buttonHeight
            radius:                 height / 2

            color: selectorMouse.pressed    ? _root._pressColor :
                   selectorMouse.containsMouse ? _root._hoverColor : _root._baseColor

            Rectangle {
                anchors.right:  parent.right
                anchors.top:    parent.top
                anchors.bottom: parent.bottom
                width:          height / 2
                color:          selectorBtn.color
            }

            Row {
                anchors.verticalCenter: parent.verticalCenter
                anchors.left:           parent.left
                anchors.leftMargin:     14
                spacing:                8

                Text {
                    id:                     selectorLabel
                    width:                  Math.min(implicitWidth, 200)
                    anchors.verticalCenter: parent.verticalCenter
                    text:                   _root._currentConfig
                                                ? (_root._currentConnected ? "● " : "○ ") + _root._currentConfig.name
                                                : qsTr("No link selected")
                    color:                  _root._textColor
                    font.pointSize:         ScreenTools.mediumFontPointSize
                    elide:                  Text.ElideRight
                }

                Canvas {
                    id:                     arrowIcon
                    width:                  12
                    height:                 12
                    anchors.verticalCenter: parent.verticalCenter

                    onPaint: {
                        var ctx = getContext("2d")
                        ctx.reset()
                        ctx.strokeStyle = _root._arrowColor
                        ctx.lineWidth   = 1.8
                        ctx.lineCap     = "round"
                        ctx.lineJoin    = "round"
                        ctx.beginPath()
                        ctx.moveTo(3, 4.5)
                        ctx.lineTo(6, 7.5)
                        ctx.lineTo(9, 4.5)
                        ctx.stroke()
                    }
                }
            }

            MouseArea {
                id:             selectorMouse
                anchors.fill:   parent
                hoverEnabled:   true
                cursorShape:    Qt.PointingHandCursor
                onClicked:      linkSelectionMenu.popup()
            }
        }

        Rectangle {
            id:                     connectBtn
            implicitWidth:          connectBtnMetrics.width + 24
            implicitHeight:         _root._buttonHeight
            height:                 _root._buttonHeight
            radius:                 height / 2

            color: !_root._currentConfig              ? _root._disabledButtonColor :
                   connectMouse.pressed              ? _root._pressButtonColor :
                   connectMouse.containsMouse        ? _root._hoverButtonColor : _root._baseButtonColor

            Rectangle {
                anchors.left:   parent.left
                anchors.top:    parent.top
                anchors.bottom: parent.bottom
                width:          height / 2
                color:          connectBtn.color
            }

            Text {
                id:                 connectLabel
                anchors.centerIn:   parent
                text:               _root._currentConnected ? qsTr("Disconnect") : qsTr("Connect")
                color:              !_root._currentConfig ? _root._disabledTextColor :
                                    (connectMouse.pressed || connectMouse.containsMouse) ? _root._buttonActiveTextColor : _root._buttonTextColor
                font.pointSize:     ScreenTools.mediumFontPointSize
            }

            MouseArea {
                id:             connectMouse
                anchors.fill:   parent
                hoverEnabled:   true
                enabled:        _root._currentConfig !== null
                cursorShape:    _root._currentConfig ? Qt.PointingHandCursor : Qt.ArrowCursor
                onClicked:      _root.toggleConnection()
            }
        }
    }

    QGCMenu { id: linkSelectionMenu }

    Component {
        id: linkSelectionMenuItemComponent
        QGCMenuItem {
            property var configObject
            readonly property bool connected: (configObject && configObject.link)
                ? (configObject.link.isConnected === true)
                : false
            text: (connected ? "● " : "○ ") + (configObject ? configObject.name : "")
            onTriggered: _root.selectConfig(configObject)
        }
    }

    Component {
        id: menuSeparatorComponent
        QGCMenuSeparator {}
    }

    Component {
        id: autoConnectMenuItemComponent
        QGCMenuItem {
            property var configObject
            enabled: false
            text: "● " + (configObject ? configObject.name : "")
        }
    }
}