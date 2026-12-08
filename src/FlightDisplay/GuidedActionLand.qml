/****************************************************************************
 *
 * (c) 2009-2020 QGROUNDCONTROL PROJECT <http://www.qgroundcontrol.org>
 *
 * QGroundControl is licensed according to the terms in the file
 * COPYING.md in the root of the source code directory.
 *
 ****************************************************************************/

import QGroundControl.FlightDisplay  1.0
import QGroundControl.FactSystem     1.0
import QGroundControl                1.0

GuidedToolStripAction {
    text:       _guidedController.landTitle
    message:    _guidedController.landMessage
    iconSource: "/res/land.svg"
    visible:    !(QGroundControl.settingsManager.flyViewSettings.hideAutomaticActions &&
                  QGroundControl.settingsManager.flyViewSettings.hideAutomaticActions.value) &&
                _guidedController.showLand && !_guidedController.showTakeoff
    enabled:    _guidedController.showLand
    actionID:   _guidedController.actionLand
}
