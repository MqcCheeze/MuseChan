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
import MuseScore.Preferences

import "internal/NoteInput"
import "internal"

PreferencesPage {
    id: root

    Component.onCompleted: {
        noteInputModel.load()
        filterPreferences.load()
    }

    NoteInputPreferencesModel {
        id: noteInputModel
    }

    SelectionFilterPreferencesModel {
        id: filterPreferences
    }

    Column {
        width: parent.width
        spacing: root.sectionsSpacing

        NoteInputSection {
            noteInputMethods: noteInputModel.noteInputMethods()
            defaultNoteInputMethod: noteInputModel.defaultNoteInputMethod
            addAccidentalDotsArticulationsToNextNoteEntered: noteInputModel.addAccidentalDotsArticulationsToNextNoteEntered
            useNoteInputCursorInInputByDuration: noteInputModel.useNoteInputCursorInInputByDuration

            navigation.section: root.navigationSection
            navigation.order: root.navigationOrderStart + 1

            onDefaultNoteInputMethodChangeRequested: function(method) {
                noteInputModel.defaultNoteInputMethod = method
            }

            onAddAccidentalDotsArticulationsToNextNoteEnteredChangeRequested: function(add) {
                noteInputModel.addAccidentalDotsArticulationsToNextNoteEntered = add
            }

            onUseNoteInputCursorInInputByDurationChangeRequested: function(use) {
                noteInputModel.useNoteInputCursorInInputByDuration = use
            }
        }

        SeparatorLine {}

        MidiInputSection {
            midiInputEnabled: noteInputModel.midiInputEnabled
            startNoteInputWhenPressingKey: noteInputModel.startNoteInputAtSelectedNoteRestWhenPressingMidiKey
            advanceToNextNote: noteInputModel.advanceToNextNoteOnKeyRelease
            delayBetweenNotes: noteInputModel.delayBetweenNotesInRealTimeModeMilliseconds

            navigation.section: root.navigationSection
            navigation.order: root.navigationOrderStart + 2

            onMidiInputEnabledChangeRequested: function(enabled) {
                noteInputModel.midiInputEnabled = enabled
            }

            onStartNoteInputWhenPressingKeyChangeRequested: function(start) {
                noteInputModel.startNoteInputAtSelectedNoteRestWhenPressingMidiKey = start
            }

            onAdvanceToNextNoteChangeRequested: function(advance) {
                noteInputModel.advanceToNextNoteOnKeyRelease = advance
            }

            onDelayBetweenNotesChangeRequested: function(delay) {
                noteInputModel.delayBetweenNotesInRealTimeModeMilliseconds = delay
            }
        }

        SeparatorLine {}

        NotePreviewSection {
            id: notePreviewSection

            playNotesWhenEditing: noteInputModel.playNotesWhenEditing
            playPreviewNotesInInputByDuration: noteInputModel.playPreviewNotesInInputByDuration
            playChordWhenEditing: noteInputModel.playNotesWhenEditing ? noteInputModel.playChordWhenEditing : false
            playChordSymbolWhenEditing: noteInputModel.playNotesWhenEditing ? noteInputModel.playChordSymbolWhenEditing : false
            notePlayDurationMilliseconds: noteInputModel.notePlayDurationMilliseconds
            playNotesWithScoreDynamics: noteInputModel.playPreviewNotesWithScoreDynamics

            playNotesOnMidiInputBoxEnabled: noteInputModel.midiInputEnabled && noteInputModel.playNotesWhenEditing
            playNotesOnMidiInput: notePreviewSection.playNotesOnMidiInputBoxEnabled && noteInputModel.playNotesOnMidiInput
            useMidiVelocityAndDurationDuringNoteInput: notePreviewSection.playNotesOnMidiInputBoxEnabled && noteInputModel.useMidiVelocityAndDurationDuringNoteInput

            navigation.section: root.navigationSection
            navigation.order: root.navigationOrderStart + 3

            onPlayNotesWhenEditingChangeRequested: function(play) {
                noteInputModel.playNotesWhenEditing = play
            }

            onPlayPreviewNotesInInputByDurationChangeRequested: function(play) {
                noteInputModel.playPreviewNotesInInputByDuration = play
            }

            onPlayChordWhenEditingChangeRequested: function(play) {
                noteInputModel.playChordWhenEditing = play
            }

            onPlayChordSymbolWhenEditingChangeRequested: function(play) {
                noteInputModel.playChordSymbolWhenEditing = play
            }

            onNotePlayDurationChangeRequested: function(duration) {
                noteInputModel.notePlayDurationMilliseconds = duration
            }

            onPlayNotesWithScoreDynamicsChangeRequested: function(play) {
                noteInputModel.playPreviewNotesWithScoreDynamics = play
            }

            onPlayNotesOnMidiInputChangeRequested: function(play) {
                noteInputModel.playNotesOnMidiInput = play
            }

            onUseMidiVelocityAndDurationDuringNoteInputChangeRequested: function(use) {
                noteInputModel.useMidiVelocityAndDurationDuringNoteInput = use
            }
        }

        SeparatorLine {}

        VoiceAssignmentSection {
            width: parent.width

            navigation.section: root.navigationSection
            navigation.order: root.navigationOrderStart + 4

            dynamicsApplyToAllVoices: noteInputModel.dynamicsApplyToAllVoices

            onDynamicsApplyToAllVoicesChangeRequested: function(value) {
                noteInputModel.dynamicsApplyToAllVoices = value
            }
        }

        SeparatorLine {}

        FretboardDiagramsSection {
            width: parent.width

            autoUpdateFretboardDiagrams: noteInputModel.autoUpdateFretboardDiagrams

            navigation.section: root.navigationSection
            navigation.order: root.navigationOrderStart + 5

            onAutoUpdateFretboardDiagramsChangeRequested: function(update) {
                noteInputModel.autoUpdateFretboardDiagrams = update
            }
        }

        SeparatorLine {}

        NoteColorsSection {
            width: parent.width

            colorNotes: noteInputModel.colorNotesOutsideOfUsablePitchRange
            warnGuitarBends: noteInputModel.warnGuitarBends

            navigation.section: root.navigationSection
            navigation.order: root.navigationOrderStart + 6

            onColorNotesChangeRequested: function(color) {
                noteInputModel.colorNotesOutsideOfUsablePitchRange = color
            }

            onWarnGuitarBendsChangeRequested: function(warn) {
                noteInputModel.warnGuitarBends = warn
            }
        }

        SeparatorLine {}

        BaseSection {
            id: copyPasteSection
            width: parent.width
            title: qsTrc("preferences", "Copy and paste")

            navigation.section: root.navigationSection
            navigation.order: root.navigationOrderStart + 7

            Column {
                width: parent.width
                spacing: 12

                ComboBoxWithTitle {
                    title: qsTrc("preferences", "Special Paste:")
                    currentIndex: indexOfValue(noteInputModel.specialPasteFilter)
                    model: noteInputModel.specialPasteOptions

                    navigation.name: "SpecialPasteMode"
                    navigation.panel: copyPasteSection.navigation
                    navigation.row: 0

                    onValueEdited: function(index, value) {
                        noteInputModel.specialPasteFilter = value
                    }
                }

                StyledTextLabel {
                    width: parent.width
                    horizontalAlignment: Text.AlignLeft
                    wrapMode: Text.WordWrap
                    text: qsTrc("preferences", "Special Paste uses this selection filter. A preset also controls whether time signatures are included. Paste follows the Time signatures selection filter.")
                }
            }
        }

        SeparatorLine {}

        BaseSection {
            id: filterDefaultsSection
            width: parent.width
            title: qsTrc("preferences", "Selection filter defaults and presets")
            navigation.section: root.navigationSection
            navigation.order: root.navigationOrderStart + 8

            StyledTextLabel {
                width: parent.width
                horizontalAlignment: Text.AlignLeft
                wrapMode: Text.WordWrap
                text: qsTrc("preferences", "Choose which elements are selected by default in newly opened scores, or save a preset to switch filters quickly in the Selection filter panel.")
            }

            ComboBoxWithTitle {
                title: qsTrc("preferences", "Edit configuration:")
                model: filterPreferences.presets
                currentIndex: indexOfValue(filterPreferences.currentPresetName)
                navigation.name: "EditSelectionFilterPreset"
                navigation.panel: filterDefaultsSection.navigation
                navigation.row: 0
                onValueEdited: function(index, value) {
                    filterPreferences.choosePreset(value)
                }
            }

            TextInputField {
                id: presetNameField
                width: 320
                hint: qsTrc("preferences", "Preset name")
                currentText: filterPreferences.currentPresetName
                maximumLength: 60
                navigation.name: "SelectionFilterPresetName"
                navigation.panel: filterDefaultsSection.navigation
                navigation.row: 1
                navigation.accessible.name: qsTrc("preferences", "Preset name")
            }

            Row {
                spacing: 8

                FlatButton {
                    text: qsTrc("preferences", "Save preset")
                    navigation.panel: filterDefaultsSection.navigation
                    navigation.row: 2
                    navigation.column: 0
                    onClicked: filterPreferences.savePreset(presetNameField.inputField.text)
                }
                FlatButton {
                    text: qsTrc("preferences", "Delete preset")
                    enabled: filterPreferences.currentPresetName !== ""
                    navigation.panel: filterDefaultsSection.navigation
                    navigation.row: 2
                    navigation.column: 1
                    onClicked: filterPreferences.deletePreset()
                }
            }

            Row {
                spacing: 8

                FlatButton {
                    text: qsTrc("preferences", "Save as default")
                    navigation.panel: filterDefaultsSection.navigation
                    navigation.row: 3
                    navigation.column: 0
                    onClicked: filterPreferences.saveAsDefault()
                }
                FlatButton {
                    text: qsTrc("preferences", "Reset defaults")
                    navigation.panel: filterDefaultsSection.navigation
                    navigation.row: 3
                    navigation.column: 1
                    onClicked: filterPreferences.resetDefaults()
                }
            }

            StyledTextLabel {
                width: parent.width
                visible: text !== ""
                text: filterPreferences.errorMessage
                horizontalAlignment: Text.AlignLeft
                wrapMode: Text.WordWrap
            }

            Repeater {
                model: filterPreferences

                delegate: Column {
                    id: filterOptionRow
                    required property var model
                    required property int index
                    width: filterDefaultsSection.width
                    spacing: 6

                    StyledTextLabel {
                        visible: filterOptionRow.model.startsCategory
                        text: filterOptionRow.model.category
                        font: ui.theme.bodyBoldFont
                        horizontalAlignment: Text.AlignLeft
                    }

                    CheckBox {
                        width: parent.width
                        text: filterOptionRow.model.title
                        checked: filterOptionRow.model.isSelected
                        navigation.panel: filterDefaultsSection.navigation
                        navigation.row: filterOptionRow.index + 4
                        onClicked: filterPreferences.setSelected(filterOptionRow.index, !checked)
                    }
                }
            }
        }
    }
}
