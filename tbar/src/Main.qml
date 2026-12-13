import QtQuick
import QtQuick.Controls
import QtQuick.Controls.Material
import QtQuick.Layouts

ApplicationWindow {
    id: root
    visible: true
    width: 1180
    height: 780
    minimumWidth: 900
    minimumHeight: 600
    title: qsTr("Touch Bar layouts")
    color: "#171717"
    Material.theme: Material.Dark
    Material.accent: desktop.accent
    LayoutMirroring.enabled: Qt.application.layoutDirection === Qt.RightToLeft
    LayoutMirroring.childrenInherit: true
    Component.onCompleted: {
        backend.startPreview()
        // `tbar --preview FILE --tab=N` opens a given properties tab, for screenshots.
        for (const argument of Qt.application.arguments)
            if (argument.startsWith("--tab=")) tabs.currentIndex = parseInt(argument.substring(6))
    }

    readonly property bool narrow: width < 1060
    readonly property var saverStyles: ["matrix", "text", "image", "scanner", "waves", "stars", "equalizer", "plasma", "pong"]
    readonly property var saverNames: [qsTr("Running characters"), qsTr("Floating text"), qsTr("Floating image"),
                                       qsTr("Scanner"), qsTr("Waves"), qsTr("Stars"), qsTr("Equalizer"),
                                       qsTr("Plasma"), qsTr("Pong")]
    // Appearance edits are saved at once: for every layout, or only this one when the box is ticked.
    function saveLook() { backend.setLook(escLabel.text, escIcon.text, lookFont.text, lookDim.value, !scopeOwn.checked) }
    function saveKeys() {
        backend.setKeys(keyRadius.value, keyOpacity.value, keyAnimation.styles[keyAnimation.currentIndex],
                        keyBorder.value, keyShadow.value, !scopeOwn.checked)
    }
    function saveSaver() {
        backend.setSaver(saverSeconds.value, saverStyles[saverStyle.currentIndex], saverText.text, saverImage.text,
                         backgroundImage.text, !scopeOwn.checked)
    }

    Shortcut { sequence: "?"; context: Qt.ApplicationShortcut; onActivated: help.open() }
    Shortcut { sequence: "Ctrl+Return"; context: Qt.ApplicationShortcut; onActivated: applyConfirm.open() }

    component Pane: Rectangle { color: "#1f1f1f"; radius: 6 }
    component Hint: Label { wrapMode: Text.Wrap; color: "#a0a0a0"; Layout.fillWidth: true }

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 12
        spacing: 10

        RowLayout {
            Label { text: qsTr("Touch Bar layouts"); font.pixelSize: 22; font.bold: true }
            Label {
                objectName: "appliedState"
                Layout.fillWidth: true
                horizontalAlignment: Text.AlignRight
                elide: Text.ElideRight
                color: "#a0a0a0"
                text: !backend.rendererAvailable ? qsTr("Renderer not found. Hardware support is also required.")
                    : backend.applied === "" ? qsTr("No layout from this app is on the Touch Bar yet.")
                    : qsTr("On the Touch Bar now: %1").arg(backend.applied)
            }
            CheckBox { text: qsTr("Fn layer"); checked: backend.previewFn; onToggled: backend.previewFn = checked }
        }
        Rectangle {
            objectName: "problemBanner"
            visible: backend.problem !== ""
            Layout.fillWidth: true
            implicitHeight: problemRow.implicitHeight + 16
            color: "#4a3a12"
            radius: 4
            RowLayout {
                id: problemRow
                anchors.fill: parent
                anchors.margins: 8
                Label { text: backend.problem; wrapMode: Text.Wrap; Layout.fillWidth: true }
                Button { visible: backend.problemFixable; text: qsTr("Apply again"); onClicked: fixConfirm.open() }
            }
        }
        // The bar is very wide, so the preview shows its two halves one above the other.
        Rectangle {
            id: previewBox
            objectName: "previewBox"
            Layout.fillWidth: true
            implicitHeight: 2 * half + 6
            color: "#000000"
            radius: 4
            readonly property real half: Math.round((width - 8) * 60 / 1085)
            Column {
                anchors.centerIn: parent
                spacing: 2
                Repeater {
                    model: 2
                    Image {
                        required property int index
                        width: previewBox.width - 8
                        height: previewBox.half
                        source: backend.preview
                        sourceClipRect: Qt.rect(index * 1085, 0, 1085, 60)
                        cache: false
                        fillMode: Image.PreserveAspectFit
                    }
                }
            }
        }
        Label { visible: text !== ""; text: backend.previewError; color: "#e05a5a"; Layout.fillWidth: true; elide: Text.ElideRight }

        RowLayout {
            Layout.fillHeight: true
            Layout.fillWidth: true
            spacing: 10

            Pane {
                Layout.preferredWidth: root.narrow ? 200 : 230
                Layout.maximumWidth: root.narrow ? 200 : 230
                Layout.fillHeight: true
                ColumnLayout {
                    anchors.fill: parent
                    anchors.margins: 8
                    Label { text: qsTr("Layouts"); font.bold: true }
                    ListView {
                        id: sceneList
                        objectName: "sceneList"
                        Layout.fillWidth: true
                        Layout.fillHeight: true
                        Layout.maximumWidth: (root.narrow ? 200 : 230) - 16
                        clip: true
                        spacing: 2
                        model: backend.scenes
                        ScrollBar.vertical: ScrollBar {}
                        delegate: Rectangle {
                            required property int index
                            required property var modelData
                            width: sceneList.width
                            height: 40
                            radius: 4
                            color: index === backend.selected ? "#333d4d" : sceneArea.containsMouse ? "#2a2a2a" : "transparent"
                            RowLayout {
                                anchors.fill: parent
                                anchors.leftMargin: 8
                                anchors.rightMargin: 8
                                Label { text: modelData.name; Layout.fillWidth: true; elide: Text.ElideRight; font.bold: index === backend.selected }
                                Label {
                                    visible: modelData.apps
                                    text: ""
                                    font.family: "JetBrainsMono Nerd Font"
                                    color: "#a0a0a0"
                                    ToolTip.visible: appsHover.hovered
                                    ToolTip.text: qsTr("Shown automatically for some applications")
                                    HoverHandler { id: appsHover }
                                }
                                Label {
                                    visible: modelData.applied
                                    text: "●"
                                    color: Material.accent
                                    ToolTip.visible: appliedHover.hovered
                                    ToolTip.text: qsTr("On the Touch Bar now")
                                    HoverHandler { id: appliedHover }
                                }
                            }
                            MouseArea { id: sceneArea; anchors.fill: parent; hoverEnabled: true; onClicked: backend.select(index); z: -1 }
                        }
                    }
                    RowLayout {
                        id: sceneTools
                        spacing: 0
                        Layout.fillWidth: true
                        ToolButton { implicitWidth: 36; text: "+"; onClicked: createProfile.open(); ToolTip.visible: hovered; ToolTip.text: qsTr("New") }
                        ToolButton { implicitWidth: 36; text: ""; font.family: "JetBrainsMono Nerd Font"; objectName: "duplicateScene"; onClicked: backend.duplicateProfile(); ToolTip.visible: hovered; ToolTip.text: qsTr("Duplicate") }
                        ToolButton { implicitWidth: 36; text: "↑"; enabled: backend.selected > 0; onClicked: backend.moveProfile(backend.selected, backend.selected - 1) }
                        ToolButton { implicitWidth: 36; text: "↓"; enabled: backend.selected + 1 < backend.profiles.length; onClicked: backend.moveProfile(backend.selected, backend.selected + 1) }
                        ToolButton { implicitWidth: 36; text: "×"; enabled: backend.profiles.length > 1; onClicked: deleteProfile.open(); ToolTip.visible: hovered; ToolTip.text: qsTr("Delete") }
                    }
                    Button { text: qsTr("Add examples"); Layout.fillWidth: true; flat: true; onClicked: backend.addExamples() }
                }
            }

            Pane {
                Layout.fillWidth: true
                Layout.fillHeight: true
                ColumnLayout {
                    anchors.fill: parent
                    anchors.margins: 8
                    RowLayout {
                        Label { text: qsTr("Items"); font.bold: true }
                        Label { text: qsTr("%1 of 12").arg(backend.buttons.length); color: "#a0a0a0"; Layout.fillWidth: true }
                        Button {
                            text: qsTr("Add item")
                            objectName: "addItem"
                            enabled: backend.buttons.length < 12
                            onClicked: addDialog.open()
                        }
                    }
                    ListView {
                        id: list
                        objectName: "itemList"
                        Layout.fillWidth: true
                        Layout.fillHeight: true
                        clip: true
                        spacing: 4
                        model: backend.buttons
                        ScrollBar.vertical: ScrollBar {}
                        delegate: Rectangle {
                            required property int index
                            required property var modelData
                            width: list.width
                            height: 50
                            radius: 4
                            color: "#272727"
                            RowLayout {
                                anchors.fill: parent
                                anchors.leftMargin: 10
                                anchors.rightMargin: 4
                                spacing: 2
                                ColumnLayout {
                                    Layout.fillWidth: true
                                    spacing: 0
                                    Label { text: modelData.label; font.bold: true; Layout.fillWidth: true; elide: Text.ElideRight }
                                    Label {
                                        text: (modelData.section === "center" ? qsTr("Center") : modelData.section === "right" ? qsTr("Right") : qsTr("Left"))
                                            + " · " + (modelData.kind === "scene-next" ? qsTr("Next layout")
                                                : modelData.kind === "scene" ? qsTr("Layout: %1").arg(modelData.command)
                                                : modelData.kind === "clock" ? qsTr("Clock")
                                                : modelData.kind === "workspaces" ? qsTr("Hyprland workspaces")
                                                : modelData.kind === "spacer" ? qsTr("Spacer")
                                                : modelData.command)
                                        color: "#a0a0a0"
                                        font.pixelSize: 12
                                        Layout.fillWidth: true
                                        elide: Text.ElideMiddle
                                    }
                                }
                                ToolButton { text: qsTr("Edit"); onClicked: itemSettings.openItem(index, modelData) }
                                ToolButton { text: "↑"; enabled: index > 0; onClicked: backend.moveButton(index, index - 1) }
                                ToolButton { text: "↓"; enabled: index + 1 < list.count; onClicked: backend.moveButton(index, index + 1) }
                                ToolButton { text: "×"; onClicked: backend.removeButton(index) }
                            }
                        }
                    }
                    Hint { text: qsTr("Escape is always present. Hold Fn for F1–F12.") }
                }
            }

            Pane {
                Layout.preferredWidth: root.narrow ? 330 : 400
                Layout.fillHeight: true
                ColumnLayout {
                    anchors.fill: parent
                    anchors.margins: 4
                    spacing: 0
                    TabBar {
                        id: tabs
                        objectName: "tabs"
                        Layout.fillWidth: true
                        background: Rectangle { color: "transparent" }
                        TabButton { text: qsTr("Layout") }
                        TabButton { text: qsTr("Look") }
                        TabButton { text: qsTr("Strip") }
                    }
                    StackLayout {
                        Layout.fillWidth: true
                        Layout.fillHeight: true
                        currentIndex: tabs.currentIndex

                        ScrollView {
                            id: sceneTab
                            clip: true
                            contentWidth: availableWidth
                            ColumnLayout {
                                width: sceneTab.availableWidth - 16
                                x: 8
                                spacing: 8
                                Item { implicitHeight: 4 }
                                Label { text: qsTr("Name") }
                                TextField {
                                    id: sceneName
                                    objectName: "sceneName"
                                    Layout.fillWidth: true
                                    maximumLength: 40
                                    text: backend.profiles[backend.selected] === undefined ? "" : backend.profiles[backend.selected]
                                    onEditingFinished: if (!backend.renameProfile(text)) text = backend.profiles[backend.selected]
                                }
                                Label { text: qsTr("Show for apps") }
                                TextField {
                                    id: appsInput
                                    objectName: "appsInput"
                                    Layout.fillWidth: true
                                    text: backend.apps
                                    placeholderText: qsTr("Window classes, e.g. firefox, code")
                                    onEditingFinished: if (text !== backend.apps && !backend.setApps(text)) text = backend.apps
                                }
                                Hint { text: qsTr("While the tbar-watch service runs, this layout appears when such a window is focused.") }
                                CheckBox {
                                    text: qsTr("Show the common strip")
                                    checked: backend.stripEnabled
                                    onClicked: backend.setStripEnabled(checked)
                                }
                                Hint { visible: backend.ownLook; text: qsTr("This layout has its own look in some settings.") }
                                Button {
                                    visible: backend.ownLook
                                    text: qsTr("Use the common look here")
                                    onClicked: backend.clearOwnLook()
                                }
                                Connections {
                                    target: backend
                                    function onChanged() {
                                        sceneName.text = backend.profiles[backend.selected]
                                        appsInput.text = backend.apps
                                    }
                                }
                            }
                        }

                        ScrollView {
                            id: lookTab
                            clip: true
                            contentWidth: availableWidth
                            ColumnLayout {
                                width: lookTab.availableWidth - 16
                                x: 8
                                spacing: 6
                                CheckBox { id: scopeOwn; objectName: "scopeOwn"; text: qsTr("Only this layout") }
                                Hint {
                                    text: scopeOwn.checked ? qsTr("Changes below are saved for this layout only.")
                                                           : qsTr("Changes below apply to all layouts.")
                                }
                                Label { text: qsTr("Colors") }
                                ComboBox {
                                    id: themeStyle
                                    objectName: "themeStyle"
                                    Layout.fillWidth: true
                                    readonly property var styles: ["", "auto", "tinted", "accent", "magenta", "blue",
                                                                   "cyan", "green", "yellow", "orange", "red", "#"]
                                    model: [qsTr("Default grey"), qsTr("Omarchy theme: subtle"), qsTr("Omarchy theme: tinted bar"),
                                            qsTr("Omarchy theme: accent keys"), qsTr("Omarchy theme: magenta keys"),
                                            qsTr("Omarchy theme: blue keys"), qsTr("Omarchy theme: cyan keys"),
                                            qsTr("Omarchy theme: green keys"), qsTr("Omarchy theme: yellow keys"),
                                            qsTr("Omarchy theme: orange keys"), qsTr("Omarchy theme: red keys"),
                                            qsTr("Own colour")]
                                    readonly property bool own: currentIndex === styles.length - 1
                                    currentIndex: backend.themeStyle.charAt(0) === "#" ? styles.length - 1
                                                                                       : Math.max(0, styles.indexOf(backend.themeStyle))
                                    onActivated: function(index) { if (!own) backend.setThemeStyle(styles[index], !scopeOwn.checked) }
                                }
                                RowLayout {
                                    visible: themeStyle.own
                                    TextField {
                                        id: customColor
                                        objectName: "customColor"
                                        Layout.preferredWidth: 110
                                        maximumLength: 7
                                        placeholderText: "#cba6f7"
                                        text: backend.themeStyle.charAt(0) === "#" ? backend.themeStyle : ""
                                        onEditingFinished: if (text.length === 7) backend.setThemeStyle(text, !scopeOwn.checked)
                                    }
                                    Hint { text: qsTr("or pick one:") }
                                }
                                Flow {
                                    visible: themeStyle.own
                                    Layout.fillWidth: true
                                    spacing: 6
                                    Repeater {
                                        model: ["#cba6f7", "#b4befe", "#89b4fa", "#74c7ec", "#94e2d5", "#a6e3a1", "#f9e2af",
                                                "#fab387", "#f38ba8", "#f5c2e7", "#ffffff", "#9399b2", "#45475a", "#7c3aed",
                                                "#2563eb", "#059669", "#dc2626"]
                                        Rectangle {
                                            required property string modelData
                                            width: 30
                                            height: 30
                                            radius: 4
                                            color: modelData
                                            border.width: backend.themeStyle === modelData ? 3 : 1
                                            border.color: backend.themeStyle === modelData ? "#ffffff" : "#555555"
                                            MouseArea { anchors.fill: parent; onClicked: backend.setThemeStyle(parent.modelData, !scopeOwn.checked) }
                                        }
                                    }
                                }
                                Label { text: qsTr("Keys") }
                                GridLayout {
                                    columns: 2
                                    Layout.fillWidth: true
                                    Label { text: qsTr("Key corners") }
                                    SpinBox { id: keyRadius; objectName: "keyRadius"; from: 0; to: 26; stepSize: 2; editable: true; value: backend.keys.radius; onValueModified: saveKeys() }
                                    Label { text: qsTr("Key opacity (%)") }
                                    SpinBox { id: keyOpacity; from: 10; to: 100; stepSize: 5; editable: true; value: backend.keys.opacity; onValueModified: saveKeys() }
                                    Label { text: qsTr("Outline") }
                                    SpinBox { id: keyBorder; from: 0; to: 3; editable: true; value: backend.keys.border; onValueModified: saveKeys() }
                                    Label { text: qsTr("Shadow") }
                                    SpinBox { id: keyShadow; from: 0; to: 4; editable: true; value: backend.keys.shadow; onValueModified: saveKeys() }
                                }
                                Label { text: qsTr("Animation behind keys") }
                                ComboBox {
                                    id: keyAnimation
                                    Layout.fillWidth: true
                                    readonly property var styles: ["", "matrix", "scanner", "waves", "stars", "equalizer", "plasma", "pong"]
                                    model: [qsTr("None"), qsTr("Running characters"), qsTr("Scanner"), qsTr("Waves"), qsTr("Stars"),
                                            qsTr("Equalizer"), qsTr("Plasma"), qsTr("Pong")]
                                    currentIndex: Math.max(0, styles.indexOf(backend.keys.animation))
                                    onActivated: saveKeys()
                                }
                                Label { text: qsTr("Escape") }
                                RowLayout {
                                    Layout.fillWidth: true
                                    TextField {
                                        id: escLabel
                                        Layout.fillWidth: true
                                        maximumLength: 16
                                        placeholderText: qsTr("Text")
                                        text: backend.look.escLabel
                                        onEditingFinished: if (text !== backend.look.escLabel) saveLook()
                                    }
                                    TextField {
                                        id: escIcon
                                        Layout.preferredWidth: 64
                                        maximumLength: 4
                                        placeholderText: qsTr("Icon")
                                        text: backend.look.escIcon
                                        font.family: "JetBrainsMono Nerd Font"
                                        onTextChanged: if (text !== backend.look.escIcon && !activeFocus) saveLook()
                                        onEditingFinished: if (text !== backend.look.escIcon) saveLook()
                                    }
                                    ToolButton { text: "…"; onClicked: iconPicker.pick(escIcon) }
                                }
                                Label { text: qsTr("Font") }
                                TextField {
                                    id: lookFont
                                    Layout.fillWidth: true
                                    maximumLength: 64
                                    placeholderText: "JetBrainsMono Nerd Font"
                                    text: backend.look.font
                                    onEditingFinished: if (text !== backend.look.font) saveLook()
                                }
                                GridLayout {
                                    columns: 2
                                    Layout.fillWidth: true
                                    Label { text: qsTr("Dim after (s)") }
                                    SpinBox { id: lookDim; from: 0; to: 3600; stepSize: 10; editable: true; value: backend.look.idleDim; onValueModified: saveLook() }
                                    Label { text: qsTr("Screensaver after (s)") }
                                    SpinBox { id: saverSeconds; objectName: "saverSeconds"; from: 0; to: 3600; stepSize: 30; editable: true; value: backend.saver.seconds; onValueModified: saveSaver() }
                                }
                                ComboBox {
                                    id: saverStyle
                                    Layout.fillWidth: true
                                    enabled: saverSeconds.value > 0
                                    model: root.saverNames
                                    currentIndex: Math.max(0, root.saverStyles.indexOf(backend.saver.style))
                                    onActivated: saveSaver()
                                }
                                TextField {
                                    id: saverText
                                    visible: saverStyle.currentIndex === 1
                                    Layout.fillWidth: true
                                    maximumLength: 32
                                    placeholderText: "OMARCHY"
                                    text: backend.saver.text
                                    onEditingFinished: if (text !== backend.saver.text) saveSaver()
                                }
                                TextField {
                                    id: saverImage
                                    visible: saverStyle.currentIndex === 2
                                    Layout.fillWidth: true
                                    maximumLength: 512
                                    placeholderText: qsTr("Path to a .png image")
                                    text: backend.saver.image
                                    onEditingFinished: if (text !== backend.saver.image) saveSaver()
                                }
                                Label { text: qsTr("Bar background") }
                                TextField {
                                    id: backgroundImage
                                    Layout.fillWidth: true
                                    maximumLength: 512
                                    placeholderText: qsTr("Path to a .png image")
                                    text: backend.saver.background
                                    onEditingFinished: if (text !== backend.saver.background) saveSaver()
                                }
                                Hint { text: qsTr("Rounded keys, screensaver and backgrounds need a renderer that supports them; the stock omarchy-glance ignores them.") }
                                Item { implicitHeight: 6 }
                                Connections {
                                    target: backend
                                    function onChanged() {
                                        escLabel.text = backend.look.escLabel
                                        escIcon.text = backend.look.escIcon
                                        lookFont.text = backend.look.font
                                        lookDim.value = backend.look.idleDim
                                        customColor.text = backend.themeStyle.charAt(0) === "#" ? backend.themeStyle : ""
                                        keyRadius.value = backend.keys.radius
                                        keyOpacity.value = backend.keys.opacity
                                        keyBorder.value = backend.keys.border
                                        keyShadow.value = backend.keys.shadow
                                        keyAnimation.currentIndex = Math.max(0, keyAnimation.styles.indexOf(backend.keys.animation))
                                        saverSeconds.value = backend.saver.seconds
                                        saverStyle.currentIndex = Math.max(0, root.saverStyles.indexOf(backend.saver.style))
                                        saverText.text = backend.saver.text
                                        saverImage.text = backend.saver.image
                                        backgroundImage.text = backend.saver.background
                                    }
                                }
                            }
                        }

                        ScrollView {
                            id: stripTab
                            clip: true
                            contentWidth: availableWidth
                            ColumnLayout {
                                width: stripTab.availableWidth - 16
                                x: 8
                                spacing: 6
                                Item { implicitHeight: 4 }
                                Hint { text: qsTr("The common strip is shown at the right end of every layout. It holds up to 4 items.") }
                                Repeater {
                                    model: backend.stripItems
                                    Rectangle {
                                        required property int index
                                        required property var modelData
                                        Layout.fillWidth: true
                                        height: 44
                                        radius: 4
                                        color: "#272727"
                                        RowLayout {
                                            anchors.fill: parent
                                            anchors.leftMargin: 10
                                            Label { text: modelData.label; font.bold: true; Layout.fillWidth: true; elide: Text.ElideRight }
                                            ToolButton { text: "×"; onClicked: backend.removeFromStrip(index) }
                                        }
                                    }
                                }
                                Hint {
                                    text: backend.stripItems.length === 0
                                        ? qsTr("Empty. Move an item here from its Edit dialog to show it in every layout.")
                                        : qsTr("To add one, open an item's Edit dialog and move it here. Removing an item deletes it.")
                                }
                            }
                        }
                    }
                }
            }
        }

        RowLayout {
            Label { text: backend.message; Layout.fillWidth: true; elide: Text.ElideRight; color: "#a0a0a0" }
            Button { text: qsTr("Restore original"); flat: true; onClicked: restoreConfirm.open() }
            Button { text: qsTr("Help (?)"); flat: true; onClicked: help.open() }
            Button {
                text: qsTr("Apply to Touch Bar")
                objectName: "applyButton"
                enabled: backend.profiles.length > 0
                highlighted: true
                onClicked: applyConfirm.open()
            }
        }
    }

    Dialog {
        id: addDialog
        objectName: "addDialog"
        anchors.centerIn: parent
        width: Math.min(520, root.width - 40)
        title: qsTr("Add item")
        modal: true
        background: Rectangle { color: root.color; radius: 6 }
        standardButtons: Dialog.Ok | Dialog.Cancel
        function add() {
            const kind = addKind.currentIndex
            if (kind === 0) return backend.addButton(labelInput.text, commandInput.text)
            if (kind === 1) return backend.addStatus(["internet", "temperature", "process"][statusKind.currentIndex], labelInput.text, statusArgument.text)
            if (kind === 2) return backend.addText(textKind.kinds[textKind.currentIndex],
                                                   labelInput.text === "" ? textKind.currentText.substring(0, 16) : labelInput.text,
                                                   commandInput.text, textInterval.value)
            if (kind === 3) return backend.addWidget(["cpu", "memory", "network", "disk", "battery"][widgetKind.currentIndex])
            if (kind === 4) return backend.addControl(["volume", "brightness", "keyboard", "media", "mic"][controlKind.currentIndex])
            if (kind === 5) return backend.addSceneButton(labelInput.text, sceneTarget.currentIndex === 0 ? "" : sceneTarget.currentText)
            return backend.addSpacer()
        }
        onAccepted: {
            if (add()) {
                labelInput.clear()
                commandInput.clear()
                statusArgument.clear()
            } else {
                open()  // keep what was typed and show why it was refused
            }
        }
        ColumnLayout {
            width: parent.width
            spacing: 8
            ComboBox {
                id: addKind
                objectName: "addKind"
                Layout.fillWidth: true
                model: [qsTr("Button with a command"), qsTr("Status"), qsTr("Clock or text"), qsTr("Live graph"),
                        qsTr("Control keys"), qsTr("Layout switch"), qsTr("Spacer")]
            }
            ComboBox {
                id: template
                visible: addKind.currentIndex === 0
                Layout.fillWidth: true
                textRole: "name"
                displayText: qsTr("Templates")
                model: [
                    { name: qsTr("Keyboard shortcuts"), label: "Keys", command: "omarchy menu keybindings" },
                    { name: qsTr("Omarchy menu"), label: "Menu", command: "omarchy menu toggle" },
                    { name: qsTr("Change theme"), label: "Theme", command: "omarchy menu toggle appearance.theme" },
                    { name: qsTr("AI agent"), label: "Agent", command: "omarchy agent" },
                    { name: qsTr("Lock screen"), label: "Lock", command: "omarchy system lock" },
                    { name: qsTr("Screenshot"), label: "Shot", command: "omarchy-capture-screenshot" },
                    { name: qsTr("Terminal"), label: "Term", command: "omarchy-launch-terminal" }
                ]
                onActivated: function(index) {
                    labelInput.text = model[index].label
                    commandInput.text = model[index].command
                }
            }
            ComboBox {
                id: statusKind
                visible: addKind.currentIndex === 1
                Layout.fillWidth: true
                model: [qsTr("Internet"), qsTr("CPU temperature"), qsTr("Application")]
            }
            ComboBox {
                id: textKind
                visible: addKind.currentIndex === 2
                Layout.fillWidth: true
                readonly property var kinds: ["clock", "workspaces", "text"]
                model: [qsTr("Clock"), qsTr("Hyprland workspaces"), qsTr("Command output")]
            }
            ComboBox {
                id: widgetKind
                visible: addKind.currentIndex === 3
                Layout.fillWidth: true
                model: [qsTr("CPU graph"), qsTr("Memory graph"), qsTr("Network graph"), qsTr("Disk graph"), qsTr("Battery")]
            }
            ComboBox {
                id: controlKind
                visible: addKind.currentIndex === 4
                Layout.fillWidth: true
                model: [qsTr("Volume (mute, −, +)"), qsTr("Display brightness (−, +)"),
                        qsTr("Keyboard backlight (−, +)"), qsTr("Media player"), qsTr("Microphone")]
            }
            ComboBox {
                id: sceneTarget
                visible: addKind.currentIndex === 5
                Layout.fillWidth: true
                model: [qsTr("Next layout")].concat(backend.profiles)
            }
            TextField {
                id: labelInput
                objectName: "labelInput"
                visible: [0, 1, 2, 5].indexOf(addKind.currentIndex) >= 0
                Layout.fillWidth: true
                placeholderText: qsTr("Label")
                maximumLength: 16
            }
            TextField {
                id: commandInput
                objectName: "commandInput"
                visible: addKind.currentIndex === 0 || (addKind.currentIndex === 2 && textKind.currentIndex === 2)
                Layout.fillWidth: true
                placeholderText: addKind.currentIndex === 0 ? qsTr("Command, e.g. omarchy agent")
                                                            : qsTr("Command whose first output line is shown")
                maximumLength: 1024
            }
            RowLayout {
                visible: addKind.currentIndex === 2 && textKind.currentIndex === 2
                Label { text: qsTr("Update interval (s)") }
                SpinBox { id: textInterval; from: 1; to: 3600; value: 5; editable: true }
            }
            TextField {
                id: statusArgument
                visible: addKind.currentIndex === 1 && statusKind.currentIndex === 2
                Layout.fillWidth: true
                placeholderText: qsTr("Process name, e.g. firefox")
                maximumLength: 15
            }
            Hint {
                visible: addKind.currentIndex === 0
                text: qsTr("Commands run as your user. Only use commands you trust.")
            }
            Hint {
                visible: addKind.currentIndex === 2
                text: qsTr("Text items keep running and stay visible while the screen is locked.")
            }
            Label { visible: backend.message !== "" && addDialog.visible; text: backend.message; color: "#e0a050"; wrapMode: Text.Wrap; Layout.fillWidth: true }
        }
    }

    Dialog {
        id: itemSettings
        objectName: "itemSettings"
        anchors.centerIn: parent
        implicitWidth: Math.min(450, root.width - 24)
        title: qsTr("Edit item")
        modal: true
        background: Rectangle { color: root.color }
        standardButtons: Dialog.Ok | Dialog.Cancel
        property int itemIndex: -1
        property bool graph: false
        property bool cpu: false
        property bool iconic: false
        function openItem(index, item) {
            itemIndex = index
            iconic = item.kind === undefined || item.kind === "button" || item.kind === "scene" || item.kind === "scene-next"
            itemIcon.text = item.icon === undefined ? "" : item.icon
            graph = item.kind === "widget"
            cpu = graph && item.command === "cpu"
            itemSection.currentIndex = item.section === "center" ? 1 : item.section === "right" ? 2 : 0
            itemWidth.value = item.width === undefined ? (graph ? 50 : item.kind === "spacer" ? 40 : 150) : item.width
            itemStyle.currentIndex = item.style === "bars" ? 1 : 0
            itemInterval.value = item.interval === undefined ? 1 : item.interval
            itemTemperature.checked = item.temperature === true
            open()
        }
        onAccepted: {
            backend.editItem(itemIndex, ["left", "center", "right"][itemSection.currentIndex],
                             itemWidth.value, ["dots", "bars"][itemStyle.currentIndex],
                             itemInterval.value, itemTemperature.checked)
            if (iconic) backend.setItemIcon(itemIndex, itemIcon.text)
        }
        ScrollView {
            id: settingsScroll
            implicitWidth: Math.min(390, root.width - 80)
            implicitHeight: Math.min(settingsContent.implicitHeight, root.height - 170)
            contentWidth: Math.min(390, root.width - 80)
            contentHeight: settingsContent.implicitHeight
            clip: true
            ScrollBar.vertical.policy: ScrollBar.AsNeeded
            ColumnLayout {
                id: settingsContent
                width: Math.min(390, root.width - 80)
                RowLayout {
                    Label { text: qsTr("Position") }
                    ComboBox {
                        id: itemSection
                        Layout.fillWidth: true
                        model: [qsTr("Left"), qsTr("Center"), qsTr("Right")]
                    }
                }
                RowLayout {
                    Label { text: itemSettings.graph ? qsTr("Graph width (px)") : qsTr("Width (px)") }
                    SpinBox { id: itemWidth; from: 10; to: 500; editable: true }
                }
                RowLayout {
                    visible: itemSettings.graph
                    Label { text: qsTr("Graph style") }
                    ComboBox { id: itemStyle; model: [qsTr("Dots"), qsTr("Bars")] }
                }
                RowLayout {
                    visible: itemSettings.graph
                    Label { text: qsTr("Update interval (s)") }
                    SpinBox { id: itemInterval; from: 1; to: 60; editable: true }
                }
                CheckBox { id: itemTemperature; visible: itemSettings.cpu; text: qsTr("Show CPU temperature") }
                Button {
                    text: qsTr("Move to the common strip")
                    enabled: backend.stripItems.length < 4
                    onClicked: { backend.moveToStrip(itemSettings.itemIndex); itemSettings.reject() }
                }
                RowLayout {
                    visible: itemSettings.iconic
                    Label { text: qsTr("Icon instead of text") }
                    TextField {
                        id: itemIcon
                        Layout.fillWidth: true
                        maximumLength: 4
                        placeholderText: qsTr("One Nerd Font glyph")
                        font.family: "JetBrainsMono Nerd Font"
                    }
                    ToolButton { text: "…"; onClicked: iconPicker.pick(itemIcon) }
                }
            }
        }
    }
    Popup {
        id: iconPicker
        objectName: "iconPicker"
        anchors.centerIn: Overlay.overlay
        modal: true
        padding: 12
        background: Rectangle { color: "#202020"; border.color: "#555555"; radius: 6 }
        property var target: null
        function pick(field) { target = field; open() }
        ColumnLayout {
            Label { text: qsTr("Choose an icon"); font.bold: true }
            GridLayout {
                columns: 12
                rowSpacing: 2
                columnSpacing: 2
                Repeater {
                    model: ["\uf303", "\uf17c", "\uf120", "\uf121", "\uf023", "\uf09c", "\uf011", "\uf015", "\uf002", "\uf013", "\uf0c9", "\uf07b", "\uf0ac", "\uf269", "\uf268", "\uf09b", "\uf0e0", "\uf1d8", "\uf0f3", "\uf005", "\uf004", "\uf0e7", "\uf06e", "\uf02d", "\uf001", "\uf04b", "\uf04c", "\uf04d", "\uf048", "\uf051", "\uf028", "\uf027", "\uf026", "\uf130", "\uf030", "\uf03e", "\uf008", "\uf185", "\uf186", "\uf108", "\uf109", "\uf11c", "\uf1eb", "\uf240", "\uf019", "\uf093", "\uf0c5", "\uf0c4", "\uf0ea", "\uf044", "\uf1f8", "\uf021", "\uf0ec", "\uf060", "\uf061", "\uf062", "\uf063", "\uf067", "\uf068", "\uf00c", "\uf00d", "\uf128"]
                    ToolButton {
                        required property string modelData
                        text: modelData
                        font.family: "JetBrainsMono Nerd Font"
                        font.pixelSize: 22
                        implicitWidth: 42
                        implicitHeight: 42
                        onClicked: { iconPicker.target.text = modelData; iconPicker.close() }
                    }
                }
            }
            RowLayout {
                Label {
                    text: qsTr("More glyphs: copy one from nerdfonts.com/cheat-sheet into the field.")
                    wrapMode: Text.Wrap
                    Layout.fillWidth: true
                    Layout.maximumWidth: 420
                }
                Button { text: qsTr("No icon"); onClicked: { iconPicker.target.text = ""; iconPicker.close() } }
            }
        }
    }
    Dialog {
        id: createProfile
        objectName: "createProfile"
        anchors.centerIn: parent
        title: qsTr("New layout")
        modal: true
        standardButtons: Dialog.Ok | Dialog.Cancel
        onAccepted: { backend.addProfile(profileName.text); profileName.clear() }
        TextField { id: profileName; objectName: "profileName"; placeholderText: qsTr("Layout name"); maximumLength: 40 }
    }
    Dialog {
        id: deleteProfile
        anchors.centerIn: parent
        title: qsTr("Delete layout?")
        modal: true
        standardButtons: Dialog.Yes | Dialog.No
        onAccepted: backend.deleteProfile()
        Label { text: qsTr("This removes the selected saved layout."); wrapMode: Text.Wrap; width: Math.min(350, root.width - 80) }
    }
    Dialog {
        id: applyConfirm
        objectName: "applyConfirm"
        anchors.centerIn: parent
        title: qsTr("Apply layout?")
        modal: true
        standardButtons: Dialog.Yes | Dialog.No
        onAccepted: backend.apply()
        Label {
            text: qsTr("This replaces the omarchy-glance configuration and saves a backup. Commands run as your user.")
            wrapMode: Text.Wrap
            width: Math.min(390, root.width - 80)
        }
    }
    Dialog {
        id: fixConfirm
        anchors.centerIn: parent
        title: qsTr("Apply the layout again?")
        modal: true
        standardButtons: Dialog.Yes | Dialog.No
        onAccepted: backend.fixProblem()
        Label {
            text: qsTr("This replaces what is on the Touch Bar now with the last layout from this app and saves a backup.")
            wrapMode: Text.Wrap
            width: Math.min(390, root.width - 80)
        }
    }
    Dialog {
        id: restoreConfirm
        objectName: "restoreConfirm"
        anchors.centerIn: parent
        title: qsTr("Restore original layout?")
        modal: true
        standardButtons: Dialog.Yes | Dialog.No
        onAccepted: backend.restoreOriginal()
        Label {
            text: qsTr("Restore the renderer configuration saved before the first apply.")
            wrapMode: Text.Wrap
            width: Math.min(390, root.width - 80)
        }
    }
    Dialog {
        id: help
        anchors.centerIn: parent
        title: qsTr("Keyboard shortcuts")
        modal: true
        standardButtons: Dialog.Close
        Label {
            text: qsTr("? — help\nCtrl+Enter — apply layout\nEscape — close dialog")
            wrapMode: Text.Wrap
        }
    }
}
