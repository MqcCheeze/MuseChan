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
import QtQuick.Layouts

import Muse.Ui
import Muse.UiComponents

BaseSection {
    id: root

    navigation.direction: NavigationPanel.Both

    property int navigationRowStart: 0

    property alias wallpaperDialogTitle: wallpaperPicker.dialogTitle

    property bool useColor: true
    property alias color: colorPicker.color

    property alias wallpaperPath: wallpaperPicker.path
    property alias wallpapersDir: wallpaperPicker.dir
    property alias wallpaperFilter: wallpaperPicker.filter

    property bool imageFillVisible: false
    property bool imageFill: false
    property bool imageOpacityVisible: false
    property int imageOpacity: 100
    readonly property bool hasWallpaperImage: !root.useColor && root.wallpaperPath !== ""

    property alias opacityOverride: gridSection.opacity

    signal useColorChangeRequested(var newValue)
    signal colorChangeRequested(var newColor)
    signal wallpaperPathChangeRequested(var newWallpaperPath)
    signal imageFillChangeRequested(bool newValue)
    signal imageOpacityChangeRequested(int newValue)

    GridLayout {
        id: gridSection

        rows: imageOpacityVisible ? 4 : (imageFillVisible ? 3 : 2)
        columns: 2

        rowSpacing: root.rowSpacing
        columnSpacing: root.columnSpacing

        RoundedRadioButton {
            id: colorButton
            implicitWidth: root.columnWidth

            checked: root.useColor
            text: qsTrc("preferences", "Color")

            navigation.name: "ColorBox"
            navigation.panel: root.navigation
            navigation.row: root.navigationRowStart
            navigation.column: 0

            onToggled: {
                root.useColorChangeRequested(true)
            }
        }

        ColorPicker {
            id: colorPicker

            width: 112

            enabled: root.useColor

            navigation.name: "ColorBox"
            navigation.panel: root.navigation
            navigation.row: root.navigationRowStart
            navigation.column: 1

            onNewColorSelected: function(newColor) {
                root.colorChangeRequested(newColor)
            }
        }

        RoundedRadioButton {
            implicitWidth: root.columnWidth

            checked: !root.useColor
            text: qsTrc("preferences", "Image")

            navigation.name: "WallpaperBox"
            navigation.panel: root.navigation
            navigation.row: root.navigationRowStart + 1
            navigation.column: 0

            onToggled: {
                root.useColorChangeRequested(false)
            }
        }

        FilePicker {
            id: wallpaperPicker
            pathFieldWidth: root.columnWidth

            enabled: !root.useColor

            navigation: root.navigation
            navigationRowOrderStart: root.navigationRowStart + 1
            navigationColumnOrderStart: 1

            onPathEdited: function(newPath) {
                root.wallpaperPathChangeRequested(newPath)
            }
        }

        CheckBox {
            id: imageFillCheckBox

            Layout.row: root.imageFillVisible ? 2 : 0
            Layout.column: 0

            visible: root.imageFillVisible
            enabled: root.hasWallpaperImage
            checked: root.imageFill
            text: qsTrc("preferences", "Image Fill")

            navigation.name: "ImageFillBox"
            navigation.panel: root.navigation
            navigation.row: root.navigationRowStart + 2
            navigation.column: 0

            onClicked: {
                root.imageFillChangeRequested(!checked)
            }
        }

        IncrementalPropertyControlWithTitle {
            id: imageOpacityControl

            Layout.row: root.imageOpacityVisible ? 3 : 0
            Layout.column: 0
            Layout.columnSpan: 2

            visible: root.imageOpacityVisible
            enabled: root.hasWallpaperImage
            title: qsTrc("preferences", "Opacity")
            columnWidth: root.columnWidth
            currentValue: root.imageOpacity
            minValue: 0
            maxValue: 100
            measureUnitsSymbol: "%"

            navigation.name: "ImageOpacityControl"
            navigation.panel: root.navigation
            navigation.row: root.navigationRowStart + 3

            onValueEdited: function(value) {
                root.imageOpacityChangeRequested(value)
            }
        }

    }
}
