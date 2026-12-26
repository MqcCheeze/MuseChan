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

pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

import Muse.Ui
import Muse.UiComponents
import MuseScore.NotationScene

import "internal"

Item {
    id: root

    property NavigationSection navigationSection: null
    property int navigationOrderStart: 0

    readonly property bool isAllSelected: notesInChordModel.isAllSelected && elementsModel.isAllSelected
    readonly property bool isNoneSelected: notesInChordModel.isNoneSelected && elementsModel.isNoneSelected

    StyledFlickable {
        id: flickable

        anchors {
            top: root.top
            left: root.left
            bottom: clearAllSelectAllRow.top
        }

        width: root.width

        contentWidth: flickable.width
        contentHeight: contentColumn.implicitHeight

        Component.onCompleted: {
            voicesModel.load()
            notesInChordModel.load()
            elementsModel.load()
        }

        Column {
            id: contentColumn

            readonly property real buttonHeight: 24

            anchors {
                fill: parent
                leftMargin: 12
                rightMargin: 12
            }

            spacing: 10

            Column {
                width: parent.width
                spacing: 8

                property NavigationPanel navigation: NavigationPanel {
                    name: "SelectionFilterPresetPanel"
                    section: root.navigationSection
                    order: root.navigationOrderStart
                    direction: NavigationPanel.Vertical
                }
                id: presetsSection

                CheckBox {
                    width: parent.width
                    enabled: elementsModel.enabled
                    text: qsTrc("notation", "Default")
                    checked: elementsModel.currentPresetId === "default"
                    navigation.panel: presetsSection.navigation
                    navigation.row: 0
                    onClicked: elementsModel.applyPreset("default")
                }

                Repeater {
                    model: elementsModel.presets.slice(0, 4)
                    delegate: CheckBox {
                        required property var modelData
                        required property int index
                        width: presetsSection.width
                        enabled: elementsModel.enabled
                        text: modelData.text
                        checked: elementsModel.currentPresetId === modelData.value
                        navigation.panel: presetsSection.navigation
                        navigation.row: index + 1
                        onClicked: elementsModel.applyPreset(modelData.value)
                    }
                }

                FlatButton {
                    id: morePresetsButton
                    visible: elementsModel.presets.length > 4
                    anchors.right: parent.right
                    width: 24
                    height: contentColumn.buttonHeight
                    enabled: elementsModel.enabled
                    transparent: true
                    icon: IconCode.MENU_THREE_DOTS
                    toolTipTitle: qsTrc("notation", "More selection filter presets")
                    navigation.panel: presetsSection.navigation
                    navigation.row: 5
                    navigation.accessible.name: qsTrc("notation", "More selection filter presets")
                    onClicked: {
                        morePresets.openPolicies = 0
                        morePresets.toggleOpened()
                    }
                    Connections {
                        target: morePresetsButton.mouseArea

                        function onHoveredChanged() {
                            if (morePresetsButton.mouseArea.containsMouse) {
                                presetHoverTimer.restart()
                            } else {
                                presetHoverTimer.stop()
                            }
                        }
                    }
                    Timer {
                        id: presetHoverTimer
                        interval: 600
                        onTriggered: {
                            morePresets.openPolicies = PopupView.NoActivateFocus
                            morePresets.open()
                        }
                    }
                    StyledPopupView {
                        id: morePresets
                        contentWidth: Math.max(200, presetsSection.width)
                        contentHeight: overflowPresets.implicitHeight
                        padding: 8
                        Column {
                            id: overflowPresets
                            width: parent.width
                            spacing: 4
                            property NavigationPanel navigation: NavigationPanel {
                                name: "SelectionFilterOverflowPresets"
                                section: morePresets.navigationSection
                                order: 1
                                direction: NavigationPanel.Vertical
                            }
                            Repeater {
                                model: elementsModel.presets.slice(4)
                                delegate: CheckBox {
                                    required property var modelData
                                    required property int index
                                    width: overflowPresets.width
                                    text: modelData.text
                                    checked: elementsModel.currentPresetId === modelData.value
                                    navigation.panel: overflowPresets.navigation
                                    navigation.row: index
                                    onClicked: {
                                        elementsModel.applyPreset(modelData.value)
                                        morePresets.close()
                                    }
                                }
                            }
                        }
                    }
                }
            }

            SeparatorLine {}

            SelectionFilterSection {
                id: voicesSection

                sectionTitle: qsTrc("notation", "Voices")

                navigation {
                    section: root.navigationSection
                    order: root.navigationOrderStart + 1
                    direction: NavigationPanel.Horizontal
                }

                RowLayout {
                    id: voiceButtonsRow

                    width: parent.width
                    spacing: voicesSection.spacing

                    Repeater {
                        model: VoicesSelectionFilterModel {
                            id: voicesModel
                        }

                        delegate: FlatButton {
                            required property var model
                            required property int index

                            Layout.fillWidth: true
                            Layout.preferredHeight: contentColumn.buttonHeight

                            text: model.title

                            navigation.panel: voicesSection.navigation
                            navigation.column: index

                            accentButton: model.isSelected
                            onClicked: {
                                model.isSelected = !model.isSelected
                            }
                        }
                    }
                }
            }

            SeparatorLine {}

            SelectionFilterSection {
                id: notesInChordSection

                visible: notesInChordModel.enabled
                sectionTitle: qsTrc("notation", "Chords")

                navigation {
                    section: root.navigationSection
                    order: root.navigationOrderStart + 2
                    direction: NavigationPanel.Vertical
                }

                ColumnLayout {
                    id: notesInChordButtonsColumn

                    width: parent.width
                    spacing: 6

                    Repeater {
                        model: NotesInChordSelectionFilterModel {
                            id: notesInChordModel
                        }

                        delegate: FlatButton {
                            required property var model
                            required property int index

                            Layout.fillWidth: true
                            Layout.preferredHeight: contentColumn.buttonHeight

                            visible: model.isAllowed
                            text: model.title

                            navigation.panel: notesInChordSection.navigation
                            navigation.row: index

                            accentButton: model.isSelected
                            onClicked: {
                                model.isSelected = !model.isSelected
                            }
                        }
                    }

                    ToggleButton {
                        Layout.fillWidth: true

                        text: qsTrc("notation", "Include single notes")
                        checked: notesInChordModel.includeSingleNotes

                        navigation.name: "SingleNotesToggle"
                        navigation.panel: notesInChordSection.navigation
                        navigation.row: 100

                        onToggled: {
                            notesInChordModel.includeSingleNotes = !notesInChordModel.includeSingleNotes
                        }
                    }
                }
            }

            SeparatorLine { visible: notesInChordModel.enabled }

            SelectionFilterSection {
                id: notationElementsSection

                sectionTitle: qsTrc("notation", "Notation elements")

                navigation {
                    section: root.navigationSection
                    order: root.navigationOrderStart + 3
                    direction: NavigationPanel.Vertical
                }

                StyledListView {
                    width: parent.width
                    height: contentHeight

                    spacing: notationElementsSection.spacing
                    clip: false

                    model: ElementsSelectionFilterModel {
                        id: elementsModel
                    }

                    interactive: false

                    delegate: RowLayout {
                        id: elementRow
                        required property var model
                        required property int index
                        width: ListView.view.width
                        spacing: 2

                        CheckBox {
                            Layout.fillWidth: true
                            text: elementRow.model.title
                            navigation.panel: notationElementsSection.navigation
                            navigation.row: elementRow.index
                            navigation.column: 0
                            checked: elementRow.model.isSelected
                            isIndeterminate: elementRow.model.isIndeterminate
                            onClicked: elementRow.model.isSelected = !checked
                        }

                        FlatButton {
                            visible: elementRow.index === elementsModel.repeatsRow
                            Layout.preferredWidth: 24
                            Layout.preferredHeight: 24
                            transparent: true
                            icon: IconCode.MENU_THREE_DOTS
                            toolTipTitle: qsTrc("notation", "Repeat options")
                            navigation.panel: notationElementsSection.navigation
                            navigation.row: elementRow.index
                            navigation.column: 1
                            onClicked: repeatMenu.toggleOpened(elementsModel.repeatOptions)

                            StyledMenuLoader {
                                id: repeatMenu
                                onHandleMenuItem: function(itemId) {
                                    elementsModel.toggleRepeatOption(itemId)
                                }
                            }
                        }
                    }
                }
            }

            SeparatorLine {}

            RowLayout {
                width: parent.width
                spacing: 6
                CheckBox {
                    id: timeSignaturesCheckBox

                    enabled: elementsModel.enabled

                    Layout.fillWidth: true
                    text: qsTrc("notation", "Time signatures")
                    checked: elementsModel.timeSignaturesSelected

                    navigation.name: "TimeSignaturesSelectionFilter"
                    navigation.panel: NavigationPanel {
                        name: "TimeSignaturesSelectionFilterPanel"
                        section: root.navigationSection
                        order: root.navigationOrderStart + 4
                    }
                    navigation.row: 0
                    navigation.accessible.description: elementsModel.timeSignaturesToolTip

                    onClicked: elementsModel.timeSignaturesSelected = !checked
                }
                StyledTextLabel {
                    text: qsTrc("notation", "paste insert")
                    color: ui.theme.fontPrimaryColor
                    opacity: 0.6
                }
            }

        }
    }

    Row {
        id: clearAllSelectAllRow

        property NavigationPanel navigation: NavigationPanel {
            name: "ClearAllSelectAllRow"
            section: root.navigationSection
            order: root.navigationOrderStart + 5
            direction: NavigationPanel.Horizontal
        }

        readonly property real buttonHeight: 30
        readonly property real buttonWidth: (clearAllSelectAllRow.width / 2) - (clearAllSelectAllRow.spacing / 2)

        topPadding: 12

        spacing: 8
        anchors {
            margins: 12
            bottom: root.bottom
            left: root.left
            right: root.right
        }

        FlatButton {
            id: clearAllbutton

            navigation.panel: clearAllSelectAllRow.navigation
            navigation.column: 0

            height: clearAllSelectAllRow.buttonHeight
            width: clearAllSelectAllRow.buttonWidth

            text: qsTrc("notation", "Clear all")
            enabled: !root.isNoneSelected

            onClicked: {
                //! NOTE: By design voicesModel is exempt from clear/select all
                notesInChordModel.clearAll()
                elementsModel.clearAll()
            }
        }

        FlatButton {
            id: selectAllButton

            navigation.panel: clearAllSelectAllRow.navigation
            navigation.column: 1

            height: clearAllSelectAllRow.buttonHeight
            width: clearAllSelectAllRow.buttonWidth

            text: qsTrc("notation", "Select all")
            enabled: !root.isAllSelected

            onClicked: {
                //! NOTE: By design voicesModel is exempt from clear/select all
                notesInChordModel.selectAll()
                elementsModel.selectAll()
            }
        }
    }
}
