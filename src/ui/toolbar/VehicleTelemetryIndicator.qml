/****************************************************************************
 *
 * (c) 2009-2020 QGROUNDCONTROL PROJECT <http://www.qgroundcontrol.org>
 *
 * QGroundControl is licensed according to the terms in the file
 * COPYING.md in the root of the source code directory.
 *
 ****************************************************************************/

import QtQuick          2.11
import QtQuick.Layouts  1.11

import QGroundControl                       1.0
import QGroundControl.Controls              1.0
import QGroundControl.MultiVehicleManager   1.0
import QGroundControl.ScreenTools           1.0
import QGroundControl.Palette               1.0
import MAVLink                              1.0

//-------------------------------------------------------------------------
//-- VehicleTelemetryIndicator
Item {
    id:             _root
    anchors.top:    parent.top
    anchors.bottom: parent.bottom
    width:          indicatorRow.width
    visible:        activeVehicle !== undefined

    property bool showIndicator:        true
    property var  activeVehicle: QGroundControl.multiVehicleManager.activeVehicle

    ColumnLayout {
        id:               indicatorRow
        anchors.centerIn: parent

        RowLayout {
            spacing: 6

            QGCColoredImage {
                source:             "/InstrumentValueIcons/timer.svg"
                color:              qgcPal.text
                width:              ScreenTools.defaultFontPixelHeight * 1
                height:             width
                sourceSize.height:  height
                fillMode:           Image.PreserveAspectFit
            }

            QGCLabel {
                font.pointSize: ScreenTools.mediumFontPointSize * 0.8
                text:           _root.activeVehicle ? _root.activeVehicle.flightTime.valueString : "-"
                color:          qgcPal.text
            }
        }

        RowLayout {
            spacing: 6

            QGCColoredImage {
                source:             "/InstrumentValueIcons/arrow-base-up.svg"
                color:              qgcPal.text
                width:              ScreenTools.defaultFontPixelHeight * 1
                height:             width
                sourceSize.height:  height
                fillMode:           Image.PreserveAspectFit
            }

            QGCLabel {
                font.pointSize: ScreenTools.mediumFontPointSize * 0.8
                text:           _root.activeVehicle ? _root.activeVehicle.altitudeRelative.valueString + " m" : "-"
                color:          qgcPal.text
            }
        }
    }
}
