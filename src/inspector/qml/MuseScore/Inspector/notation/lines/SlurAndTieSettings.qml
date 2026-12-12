/*
 * SPDX-License-Identifier: GPL-3.0-only
 * MuseScore-Studio-CLA-applies
 *
 * MuseScore Studio
 * Music Composition & Notation
 *
 * Copyright (C) 2021 MuseScore Limited and others
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License version 3 as
 * published by the Free Software Foundation.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program.  If not, see <https://www.gnu.org/licenses/>.
 */
import QtQuick

import Muse.Ui
import Muse.UiComponents
import MuseScore.Inspector

import "../../common"
import "internal"

Column {
    id: root

    required property SlurAndTieSettingsModel model

    property NavigationPanel navigationPanel: null
    property int navigationRowStart: 1

    property bool isLaissezVib: model ? model.isLaissezVib : false

    objectName: "SlurAndTieSettings"

    spacing: 12

    function focusOnFirst() {
        if (root.model && root.model.isSlur) {
            advancedEnabledCheckBox.navigation.requestActive()
            return
        }
        styleSection.focusOnFirst()
    }

    InspectorPropertyView {
        id: advancedSection
        width: parent.width
        visible: root.model ? root.model.isSlur : false
        titleText: qsTrc("inspector", "Advanced")
        propertyItem: root.model ? root.model.advancedEnabled : null
        showButton: true
        onRequestResetToDefault: root.model.resetAdvancedSlur()
        navigationName: "AdvancedSlur"
        navigationPanel: root.navigationPanel
        navigationRowStart: root.navigationRowStart + 1
        navigationRowEnd: root.model && root.model.isSlur
                          ? navigationRowStart + 4 + root.model.advancedAnchorCount * 4
                          : navigationRowStart + 1

        Column {
            width: parent.width
            spacing: 8

            PropertyCheckBox {
                id: advancedEnabledCheckBox
                text: qsTrc("inspector", "Enable Advanced Slur")
                propertyItem: root.model ? root.model.advancedEnabled : null

                navigation.name: "EnableAdvancedSlur"
                navigation.panel: root.navigationPanel
                navigation.row: advancedSection.navigationRowStart + 1
            }

            Column {
                width: parent.width
                visible: root.model && root.model.advancedEnabled.value
                spacing: 8

                Row {
                    width: parent.width
                    spacing: 8

                    StyledTextLabel {
                        width: parent.width / 2 - 4
                        anchors.verticalCenter: parent.verticalCenter
                        text: qsTrc("inspector", "Start bend angle")
                    }

                    IncrementalPropertyControl {
                        width: parent.width / 2 - 4
                        navigation.name: "SlurStartBendAngle"
                        navigation.panel: root.navigationPanel
                        navigation.row: advancedSection.navigationRowStart + 2
                        measureUnitsSymbol: "°"
                        minValue: -180
                        maxValue: 180
                        step: 1
                        decimals: 0
                        currentValue: root.model.advancedAnchorValuesRevision >= 0 ? root.model.startBendAngle() : 0
                        onValueEditingFinished: function(value) {
                            root.model.setStartBendAngle(value)
                        }
                    }
                }

                Row {
                    width: parent.width
                    spacing: 8

                    StyledTextLabel {
                        width: parent.width / 2 - 4
                        anchors.verticalCenter: parent.verticalCenter
                        text: qsTrc("inspector", "End bend angle")
                    }

                    IncrementalPropertyControl {
                        width: parent.width / 2 - 4
                        navigation.name: "SlurEndBendAngle"
                        navigation.panel: root.navigationPanel
                        navigation.row: advancedSection.navigationRowStart + 3
                        measureUnitsSymbol: "°"
                        minValue: -180
                        maxValue: 180
                        step: 1
                        decimals: 0
                        currentValue: root.model.advancedAnchorValuesRevision >= 0 ? root.model.endBendAngle() : 0
                        onValueEditingFinished: function(value) {
                            root.model.setEndBendAngle(value)
                        }
                    }
                }

                Repeater {
                    model: root.model ? root.model.advancedAnchorCount : 0

                    delegate: Column {
                        required property int index
                        width: parent.width
                        spacing: 4

                        Row {
                            width: parent.width
                            spacing: 4

                            StyledTextLabel {
                                width: parent.width - anchorMenu.width - 4
                                text: index === 0
                                      ? qsTrc("inspector", "First anchor point")
                                      : index === 1
                                        ? qsTrc("inspector", "Last anchor point")
                                        : qsTrc("inspector", "Anchor point %1").arg(index + 1)
                            }

                            MenuButton {
                                id: anchorMenu
                                width: 20
                                height: 20
                                navigation.name: "SlurAnchorMenu" + index
                                navigation.panel: root.navigationPanel
                                navigation.row: advancedSection.navigationRowStart + 4 + index * 4
                                menuModel: index >= 2 ? [
                                    { title: qsTrc("inspector", "Reset offset"), enabled: true, icon: IconCode.UNDO, id: "reset" },
                                    { title: qsTrc("inspector", "Reset bend angle"), enabled: true, id: "resetAngle" },
                                    { title: qsTrc("inspector", "Remove anchor point"), enabled: true, id: "remove" }
                                ] : [
                                    { title: qsTrc("inspector", "Reset offset"), enabled: true, icon: IconCode.UNDO, id: "reset" },
                                    { title: qsTrc("inspector", "Reset bend angle"), enabled: true, id: "resetAngle" }
                                ]
                                onHandleMenuItem: function(itemId) {
                                    if (itemId === "reset") {
                                        root.model.resetAdvancedAnchorOffset(index)
                                    } else if (itemId === "resetAngle") {
                                        root.model.resetAdvancedAnchorAngle(index)
                                    } else if (itemId === "remove") {
                                        root.model.removeAdvancedAnchor(index)
                                    }
                                }
                            }
                        }

                        Row {
                            width: parent.width
                            spacing: 8

                            IncrementalPropertyControl {
                                width: parent.width / 2 - 4
                                navigation.name: "SlurAnchorHorizontal" + index
                                navigation.panel: root.navigationPanel
                                navigation.row: advancedSection.navigationRowStart + 5 + index * 4
                                icon: IconCode.HORIZONTAL
                                measureUnitsSymbol: qsTrc("global", "sp")
                                currentValue: {
                                    const revision = root.model.advancedAnchorValuesRevision
                                    const count = root.model.advancedAnchorCount
                                    return revision >= 0 && index < count ? root.model.advancedAnchorOffset(index).x : 0
                                }
                                onValueEditingFinished: function(value) {
                                    const offset = root.model.advancedAnchorOffset(index)
                                    root.model.setAdvancedAnchorOffset(index, value, offset.y)
                                }
                            }

                            IncrementalPropertyControl {
                                width: parent.width / 2 - 4
                                navigation.name: "SlurAnchorVertical" + index
                                navigation.panel: root.navigationPanel
                                navigation.row: advancedSection.navigationRowStart + 6 + index * 4
                                icon: IconCode.VERTICAL
                                measureUnitsSymbol: qsTrc("global", "sp")
                                currentValue: {
                                    const revision = root.model.advancedAnchorValuesRevision
                                    const count = root.model.advancedAnchorCount
                                    return revision >= 0 && index < count ? root.model.advancedAnchorOffset(index).y : 0
                                }
                                onValueEditingFinished: function(value) {
                                    const offset = root.model.advancedAnchorOffset(index)
                                    root.model.setAdvancedAnchorOffset(index, offset.x, value)
                                }
                            }
                        }

                        Row {
                            width: parent.width
                            spacing: 8

                            StyledTextLabel {
                                width: parent.width / 2 - 4
                                anchors.verticalCenter: parent.verticalCenter
                                text: qsTrc("inspector", "Bend angle")
                            }

                            IncrementalPropertyControl {
                                width: parent.width / 2 - 4
                                navigation.name: "SlurAnchorAngle" + index
                                navigation.panel: root.navigationPanel
                                navigation.row: advancedSection.navigationRowStart + 7 + index * 4
                                measureUnitsSymbol: "°"
                                minValue: -180
                                maxValue: 180
                                step: 1
                                decimals: 0
                                currentValue: root.model.advancedAnchorValuesRevision >= 0
                                              ? root.model.advancedAnchorAngle(index) : 0
                                onValueEditingFinished: function(value) {
                                    root.model.setAdvancedAnchorAngle(index, value)
                                }
                            }
                        }
                    }
                }

                FlatButton {
                    width: parent.width
                    text: qsTrc("inspector", "Add anchor point")
                    enabled: root.model && root.model.advancedAnchorCount > 0
                    navigation.panel: root.navigationPanel
                    navigation.row: advancedSection.navigationRowStart + 4 + root.model.advancedAnchorCount * 4
                    onClicked: root.model.addAdvancedAnchor()
                }
            }
        }
    }

    SeparatorLine {
        visible: root.model ? root.model.isSlur : false
        anchors.margins: -12
    }

    LineStyleSection {
        id: styleSection

        visible: root.model ? root.model.isLineStyleAvailable : false
        lineStyle: root.model ? root.model.lineStyle : null
        possibleLineStyles: root.model ? root.model.possibleLineStyles() : []

        navigationPanel: root.navigationPanel
        navigationRowStart: root.model && root.model.isSlur
                            ? advancedSection.navigationRowEnd + 1
                            : root.navigationRowStart + 1

        lineStyleTitleText: qsTrc("inspector", "Style")
    }

    SeparatorLine {
        visible: root.model ? root.model.isLineStyleAvailable : false
        anchors.margins: -12
    }

    PlacementSection {
        id: placementSection

        propertyItem: root.model ? root.model.direction : null

        navigationPanel: root.navigationPanel
        navigationRowStart: styleSection.navigationRowEnd + 1

        //! NOTE: Slur/tie uses the direction property,
        // but for convenience we will display it in the placement section
        model: [
            { text: qsTrc("inspector", "Auto"), value: DirectionTypes.VERTICAL_AUTO },
            { text: qsTrc("inspector", "Above"), value: DirectionTypes.VERTICAL_UP },
            { text: qsTrc("inspector", "Below"), value: DirectionTypes.VERTICAL_DOWN }
        ]
    }

    FlatRadioButtonGroupPropertyView {
        id: tiePlacementSection

        property bool isLaissezVib: false

        visible: root.model ? root.model.isTiePlacementAvailable : false
        propertyItem: root.model ? root.model.tiePlacement : null
        titleText: root.isLaissezVib ? qsTrc("inspector", "Laissez vibrer placement") : qsTrc("inspector", "Tie placement")

        navigationPanel: root.navigationPanel
        navigationRowStart: placementSection.navigationRowEnd + 1

        model: [
            { text: qsTrc("inspector", "Auto"), value: SlurTieTypes.TIE_PLACEMENT_AUTO, title: qsTrc("inspector", "Auto")  },
            { iconCode: root.isLaissezVib ? IconCode.LV_INSIDE : IconCode.TIE_INSIDE, value: SlurTieTypes.TIE_PLACEMENT_INSIDE, title: qsTrc("inspector", "Inside") },
            { iconCode: root.isLaissezVib ? IconCode.LV_OUTSIDE : IconCode.TIE_OUTSIDE, value: SlurTieTypes.TIE_PLACEMENT_OUTSIDE, title: qsTrc("inspector", "Outside")  }
        ]
    }

    SpinBoxPropertyView {
        id: minLengthSection

        titleText: qsTrc("inspector", "Minimum length")
        visible: root.model ? root.model.isMinLengthAvailable : false
        propertyItem: root.model ? root.model.minLength : null

        step: 0.1
        maxValue: root.isLaissezVib ? 50.00 : 10.00
        minValue: 1
        decimals: 2

        navigationName: "Minimum length"
        navigationPanel: root.navigationPanel
        navigationRowStart: tiePlacementSection.navigationRowEnd + 1
    }
}
