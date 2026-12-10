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

    // Состояние выбранного линка. Управляется C++ (LinkManager::linkStatus):
    //  0=Disconnected 1=Connecting 2=Connected 3=Lost
    property int    _currentStatus: 0
    property bool   _currentBlocked: false

    readonly property bool _isDisconnected: _currentStatus === 0
    readonly property bool _isConnecting:   _currentStatus === 1
    readonly property bool _isConnected:    _currentStatus === 2
    readonly property bool _isLost:         _currentStatus === 3

    readonly property string _buttonText:
        _isDisconnected ? qsTr("Connect") :
        _isConnecting   ? qsTr("Cancel")  :
                          qsTr("Disconnect")

    readonly property string _statusSymbol:
        _currentBlocked ? "🔒" :
        _isDisconnected ? "○"  :
        _isConnecting   ? "◌"  :
        _isConnected    ? "●"  :
                          "◐"

    readonly property color _baseColor:             "#3a3a3a"
    readonly property color _hoverColor:            "#4a4a4a"
    readonly property color _pressColor:            "#505050"
    readonly property color _textColor:             "#ffffff"
    readonly property color _disabledTextColor:     "#777777"
    readonly property color _arrowColor:            "#c8c8c8"
    readonly property color _baseButtonColor:       qgcPal.button
    readonly property color _hoverButtonColor:      qgcPal.buttonHighlight
    readonly property color _pressButtonColor:      Qt.darker(qgcPal.buttonHighlight, 1.15)
    readonly property color _disabledButtonColor:   qgcPal.windowShade
    readonly property color _lostButtonColor:       "#c87000"
    readonly property color _blockedButtonColor:    "#7a3030"
    readonly property color _buttonTextColor:       "#ffffff"
    readonly property color _buttonActiveTextColor: "#000000"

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

    // --- Единственная функция обновления состояния ---
    function _refreshState() {
        if (!_currentConfig || !_linkManager) {
            _currentStatus  = 0
            _currentBlocked = false
            return
        }
        // Защита: если C++-сторона не собрана/не слинкована, не бросаем
        // исключение наружу — иначе рушится весь ensureValidSelection()
        // и не вызывается rebuildMenu().
        try {
            _currentStatus = _linkManager.linkStatus(_currentConfig)
        } catch (e) {
            console.warn("linkStatus failed:", e)
            _currentStatus = 0
        }
        try {
            _currentBlocked = _linkManager.isAutoConnectBlocked(_currentConfig)
        } catch (e) {
            console.warn("isAutoConnectBlocked failed:", e)
            _currentBlocked = false
        }
    }

    function _findAutoConfig(cfg) {
        var list = _linkManager ? _linkManager.autoConnectConfigs() : []
        for (var i = 0; i < list.length; i++) {
            if (list[i].config === cfg) return list[i]
        }
        return null
    }

    function ensureValidSelection() {
        if (!_configList) {
            _currentConfig = null
            _refreshState()
            return
        }
        if (_currentConfig) {
            for (var i = 0; i < _configList.count; i++) {
                if (_configList.get(i) === _currentConfig) {
                    _refreshState()
                    return
                }
            }
            if (_findAutoConfig(_currentConfig) !== null) {
                _refreshState()
                return
            }
        }
        // Fallback: первый не-dynamic
        _currentConfig = null
        for (var j = 0; j < _configList.count; j++) {
            var cfg = _configList.get(j)
            if (!cfg.dynamic) { _currentConfig = cfg; break }
        }
        _refreshState()
    }

    function rebuildMenu() {
        for (var i = 0; i < _rgMenuItems.length; i++) {
            linkSelectionMenu.removeItem(_rgMenuItems[i])
            _rgMenuItems[i].destroy()
        }
        _rgMenuItems.length = 0
        if (!_configList) return

        var idx = 0

        // 1. Пользовательские конфиги
        for (var j = 0; j < _configList.count; j++) {
            var cfg = _configList.get(j)
            if (cfg.dynamic) continue
            var item = linkSelectionMenuItemComponent.createObject(null, {
                "configObject": cfg,
                "linkStatus":   _linkManager.linkStatus(cfg)
            })
            _rgMenuItems.push(item)
            linkSelectionMenu.insertItem(idx++, item)
        }

        // 2. Auto-connect конфиги (dynamic) — включая заблокированные
        var autoConfigs = _linkManager ? _linkManager.autoConnectConfigs() : []
        if (autoConfigs && autoConfigs.length > 0) {
            if (idx > 0) {
                var sep = menuSeparatorComponent.createObject(null)
                _rgMenuItems.push(sep)
                linkSelectionMenu.insertItem(idx++, sep)
            }
            for (var k = 0; k < autoConfigs.length; k++) {
                var ac = autoConfigs[k]
                var autoItem = autoConnectMenuItemComponent.createObject(null, {
                    "configObject": ac.config,
                    "linkStatus":   ac.status,
                    "blocked":      ac.blocked
                })
                _rgMenuItems.push(autoItem)
                linkSelectionMenu.insertItem(idx++, autoItem)
            }
        }
    }

    function selectConfig(cfg) {
        _currentConfig = cfg
        _refreshState()
    }

    function toggleConnection() {
        if (!_currentConfig) return
        if (_isDisconnected) {
            if (_currentBlocked) _linkManager.unblockAutoConnectLink(_currentConfig)
            _linkManager.createConnectedLink(_currentConfig)
        } else {
            _linkManager.disconnectLink(_currentConfig)
        }
        _refreshState()
        rebuildMenu()
    }

    Component.onCompleted: {
        ensureValidSelection()
        _refreshState()
        rebuildMenu()
    }

    Connections {
        target: _configList
        onCountChanged: {
            ensureValidSelection()
            _refreshState()
            rebuildMenu()
        }
    }

    Connections {
        target: _linkManager
        onAutoConnectLinksChanged: {
            ensureValidSelection()
            _refreshState()
            rebuildMenu()
        }
        // ключевое: пересчёт статуса при первом/последнем байте и при потере данных
        onLinkStatusChanged: {
            _refreshState()
            rebuildMenu()
        }
    }

    TextMetrics {
        id:                 connectBtnMetrics
        font.pointSize:     ScreenTools.mediumFontPointSize
        text:               qsTr("Connecting…")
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
                                                ? _root._statusSymbol + " " + _root._currentConfig.name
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
                onClicked:      {
                    _linkManager.updateLinkStates()
                    linkSelectionMenu.popup()
                }
            }
        }

        Rectangle {
            id:                     connectBtn
            implicitWidth:          connectBtnMetrics.width + 24
            implicitHeight:         _root._buttonHeight
            height:                 _root._buttonHeight
            radius:                 height / 2

            color: !_root._currentConfig          ? _root._disabledButtonColor :
                   _root._isLost                  ? _root._lostButtonColor   :
                   _root._currentBlocked          ? _root._blockedButtonColor :
                   connectMouse.pressed           ? _root._pressButtonColor  :
                   connectMouse.containsMouse     ? _root._hoverButtonColor  : _root._baseButtonColor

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
                text:               _root._buttonText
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
            property int linkStatus: 0
            text: {
                var sym = (linkStatus === 2) ? "●" :
                          (linkStatus === 1) ? "◌" :
                          (linkStatus === 3) ? "◐" : "○"
                return sym + " " + (configObject ? configObject.name : "")
            }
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
            property var  configObject
            property int  linkStatus: 0
            property bool blocked: false
            text: {
                if (!configObject) return ""
                var sym = blocked             ? "🔒" :
                          (linkStatus === 2)  ? "●"  :
                          (linkStatus === 1)  ? "◌"  :
                          (linkStatus === 3)  ? "◐"  : "○"
                return sym + " " + configObject.name
            }
            onTriggered: _root.selectConfig(configObject)
        }
    }
}