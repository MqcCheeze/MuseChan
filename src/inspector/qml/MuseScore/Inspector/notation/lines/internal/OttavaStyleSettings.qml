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

import Muse.UiComponents
import Muse.Ui
import MuseScore.Inspector

import "../../../common"

FocusableItem {
    id: root

    required property OttavaSettingsModel model

    property NavigationPanel navigationPanel: null
    property int navigationRowStart: 1

    implicitHeight: contentColumn.height
    width: parent.width

    Column {
        id: contentColumn

        width: parent.width

        spacing: 12

        DropdownPropertyView {
            id: typeSection
            titleText: qsTrc("inspector", "Type")
            propertyItem: root.model ? root.model.ottavaType : null
            model: root.model ? root.model.possibleOttavaTypes() : null

            navigationPanel: root.navigationPanel
            navigationRowStart: root.navigationRowStart
        }

        PropertyCheckBox {
            id: showNumbersOnlyCheckBox
            text: qsTrc("inspector", "Show numbers only")
            propertyItem: root.model ? root.model.showNumbersOnly : null

            navigation.name: "ShowNumbersOnly"
            navigation.panel: root.navigationPanel
            navigation.row: typeSection.navigationRowEnd + 1
        }

        SeparatorLine { anchors.margins: -12 }

        InspectorPropertyView {
            id: advancedSection
            width: parent.width
            titleText: qsTrc("inspector", "Advanced")
            propertyItem: root.model ? root.model.advancedEnabled : null
            showButton: true
            onRequestResetToDefault: root.model.resetAdvancedOttava()
            navigationName: "AdvancedOttava"
            navigationPanel: root.navigationPanel
            navigationRowStart: showNumbersOnlyCheckBox.navigation.row + 1
            navigationRowEnd: navigationRowStart + 8 + root.model.advancedAnchorCount * 3

            Column {
                width: parent.width
                spacing: 8

                PropertyCheckBox {
                    id: advancedEnabledCheckBox
                    text: qsTrc("inspector", "Enable Advanced Ottava")
                    propertyItem: root.model ? root.model.advancedEnabled : null

                    navigation.name: "EnableAdvancedOttava"
                    navigation.panel: root.navigationPanel
                    navigation.row: advancedSection.navigationRowStart + 1
                }

                Repeater {
                    model: root.model && root.model.advancedEnabled.value ? 2 : 0

                    delegate: Column {
                        required property int index
                        width: parent.width
                        spacing: 4

                        Row {
                            width: parent.width
                            spacing: 4

                            StyledTextLabel {
                                width: parent.width - endpointMenu.width - 4
                                text: index === 0
                                      ? qsTrc("inspector", "First anchor point")
                                      : qsTrc("inspector", "Last anchor point")
                            }

                            MenuButton {
                                id: endpointMenu
                                width: 20
                                height: 20
                                navigation.name: "OttavaEndpointMenu" + index
                                navigation.panel: root.navigationPanel
                                navigation.row: advancedSection.navigationRowStart + 2 + index * 3
                                menuModel: [
                                    { title: qsTrc("inspector", "Reset offset"), enabled: true, icon: IconCode.UNDO, id: "reset" }
                                ]
                                onHandleMenuItem: function(itemId) {
                                    if (itemId === "reset") {
                                        if (index === 0) {
                                            root.model.resetStartAnchorOffset()
                                        } else {
                                            root.model.resetEndAnchorOffset()
                                        }
                                    }
                                }
                            }
                        }

                        Row {
                            width: parent.width
                            spacing: 8

                            IncrementalPropertyControl {
                                width: parent.width / 2 - 4
                                navigation.name: "OttavaEndpointHorizontal" + index
                                navigation.panel: root.navigationPanel
                                navigation.row: advancedSection.navigationRowStart + 3 + index * 3
                                icon: IconCode.HORIZONTAL
                                measureUnitsSymbol: qsTrc("global", "sp")
                                currentValue: {
                                    const revision = root.model.advancedAnchorValuesRevision
                                    const offset = index === 0 ? root.model.startAnchorOffset() : root.model.endAnchorOffset()
                                    return revision >= 0 ? offset.x : 0
                                }
                                onValueEditingFinished: function(value) {
                                    const offset = index === 0 ? root.model.startAnchorOffset() : root.model.endAnchorOffset()
                                    if (index === 0) {
                                        root.model.setStartAnchorOffset(value, offset.y)
                                    } else {
                                        root.model.setEndAnchorOffset(value, offset.y)
                                    }
                                }
                            }

                            IncrementalPropertyControl {
                                width: parent.width / 2 - 4
                                navigation.name: "OttavaEndpointVertical" + index
                                navigation.panel: root.navigationPanel
                                navigation.row: advancedSection.navigationRowStart + 4 + index * 3
                                icon: IconCode.VERTICAL
                                measureUnitsSymbol: qsTrc("global", "sp")
                                currentValue: {
                                    const revision = root.model.advancedAnchorValuesRevision
                                    const offset = index === 0 ? root.model.startAnchorOffset() : root.model.endAnchorOffset()
                                    return revision >= 0 ? offset.y : 0
                                }
                                onValueEditingFinished: function(value) {
                                    const offset = index === 0 ? root.model.startAnchorOffset() : root.model.endAnchorOffset()
                                    if (index === 0) {
                                        root.model.setStartAnchorOffset(offset.x, value)
                                    } else {
                                        root.model.setEndAnchorOffset(offset.x, value)
                                    }
                                }
                            }
                        }
                    }
                }

                Repeater {
                    model: root.model && root.model.advancedEnabled.value ? root.model.advancedAnchorCount : 0

                    delegate: Column {
                        required property int index
                        width: parent.width
                        spacing: 4

                        Row {
                            width: parent.width
                            spacing: 4

                            StyledTextLabel {
                                width: parent.width - anchorMenu.width - 4
                                text: qsTrc("inspector", "Anchor point %1").arg(index + 1)
                            }

                            MenuButton {
                                id: anchorMenu
                                width: 20
                                height: 20
                                navigation.name: "OttavaAnchorMenu" + index
                                navigation.panel: root.navigationPanel
                                navigation.row: advancedSection.navigationRowStart + 8 + index * 3
                                menuModel: [
                                    { title: qsTrc("inspector", "Reset anchor point"), enabled: true, icon: IconCode.UNDO, id: "reset" },
                                    { title: qsTrc("inspector", "Remove anchor point"), enabled: true, id: "remove" }
                                ]
                                onHandleMenuItem: function(itemId) {
                                    if (itemId === "reset") {
                                        root.model.resetAdvancedAnchor(index)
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
                                navigation.name: "OttavaAnchorPosition" + index
                                navigation.panel: root.navigationPanel
                                navigation.row: advancedSection.navigationRowStart + 9 + index * 3
                                measureUnitsSymbol: "%"
                                minValue: 0
                                maxValue: 100
                                step: 1
                                decimals: 0
                                currentValue: {
                                    const revision = root.model.advancedAnchorValuesRevision
                                    return revision >= 0 ? root.model.advancedAnchor(index).position : 0
                                }
                                onValueEditingFinished: function(value) {
                                    const anchor = root.model.advancedAnchor(index)
                                    root.model.setAdvancedAnchor(index, value, anchor.verticalOffset)
                                }
                            }

                            IncrementalPropertyControl {
                                width: parent.width / 2 - 4
                                navigation.name: "OttavaAnchorVertical" + index
                                navigation.panel: root.navigationPanel
                                navigation.row: advancedSection.navigationRowStart + 10 + index * 3
                                icon: IconCode.VERTICAL
                                measureUnitsSymbol: qsTrc("global", "sp")
                                currentValue: {
                                    const revision = root.model.advancedAnchorValuesRevision
                                    return revision >= 0 ? root.model.advancedAnchor(index).verticalOffset : 0
                                }
                                onValueEditingFinished: function(value) {
                                    const anchor = root.model.advancedAnchor(index)
                                    root.model.setAdvancedAnchor(index, anchor.position, value)
                                }
                            }
                        }
                    }
                }

                FlatButton {
                    width: parent.width
                    text: qsTrc("inspector", "Add anchor point")
                    visible: root.model && root.model.advancedEnabled.value
                    onClicked: root.model.addAdvancedAnchor()
                    navigation.panel: root.navigationPanel
                    navigation.row: advancedSection.navigationRowStart + 8 + root.model.advancedAnchorCount * 3
                }
            }
        }

        SeparatorLine { anchors.margins: -12 }

        LineWithHooksCommonStyleSettings {
            model: root.model

            navigationPanel: root.navigationPanel
            navigationRowStart: showNumbersOnlyCheckBox.navigation.row + 1
        }
    }
}
