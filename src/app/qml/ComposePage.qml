// SPDX-License-Identifier: LicenseRef-KDock-Proprietary
import QtQuick
import QtQuick.Controls as QQC2
import QtQuick.Layouts
import QtQuick.Dialogs as QtDialogs
import org.kde.kirigami as Kirigami

Kirigami.ScrollablePage {
    id: page
    title: i18n("Compose")

    property string searchQuery: ""

    actions: [
        Kirigami.Action {
            text: i18n("Add Compose File")
            icon.name: "list-add"
            onTriggered: addFileDialog.open()
        },
        Kirigami.Action {
            text: i18n("Refresh")
            icon.name: "view-refresh"
            onTriggered: dockerClient.refreshAll()
        }
    ]

    header: QQC2.ToolBar {
        visible: dockerClient.daemonRunning
        contentItem: RowLayout {
            spacing: Kirigami.Units.smallSpacing

            Kirigami.SearchField {
                Layout.fillWidth: true
                placeholderText: i18n("Filter stacks by name…")
                onTextChanged: page.searchQuery = text.trim().toLowerCase()
            }

            QQC2.Button {
                text: i18n("Add Compose File")
                icon.name: "list-add"
                onClicked: addFileDialog.open()
            }
        }
    }

    QtDialogs.FileDialog {
        id: addFileDialog
        title: i18n("Choose a Docker Compose file")
        nameFilters: [i18n("Compose files (*.yml *.yaml)"), i18n("All files (*)")]
        onAccepted: dockerClient.addComposeFile(selectedFile)
    }

    ColumnLayout {
        width: parent.width
        spacing: Kirigami.Units.largeSpacing

        Kirigami.InlineMessage {
            Layout.fillWidth: true
            visible: dockerClient.composeRunning || dockerClient.composeOutput !== ""
            type: dockerClient.composeRunning ? Kirigami.MessageType.Information : Kirigami.MessageType.Positive
            text: dockerClient.composeOutput.trim().split("\n").slice(-3).join("\n")
            showCloseButton: !dockerClient.composeRunning
            actions: [
                Kirigami.Action {
                    text: i18n("View output")
                    icon.name: "view-list-text"
                    onTriggered: composeOutputSheet.open()
                }
            ]
            onVisibleChanged: if (!visible) dockerClient.clearComposeOutput()
        }

        Kirigami.PlaceholderMessage {
            Layout.fillWidth: true
            Layout.topMargin: Kirigami.Units.gridUnit * 3
            visible: !dockerClient.daemonRunning
            icon.name: "network-disconnect"
            text: i18n("Docker daemon is not running")
        }

        Kirigami.PlaceholderMessage {
            Layout.fillWidth: true
            Layout.topMargin: Kirigami.Units.gridUnit * 3
            visible: dockerClient.daemonRunning && dockerClient.composeProjectCount === 0
            icon.name: "application-x-compressed-tar"
            text: i18n("No Compose stacks")
            explanation: i18n("Running stacks appear here automatically. Use “Add Compose File” to register a docker-compose.yml so you can start it and manage it from KDock.")
            helpfulAction: Kirigami.Action {
                icon.name: "list-add"
                text: i18n("Add Compose File")
                onTriggered: addFileDialog.open()
            }
        }

        Repeater {
            model: dockerClient.daemonRunning ? dockerClient.compose : null
            delegate: Kirigami.AbstractCard {
                id: card
                required property string name
                required property string configPath
                required property string configFiles
                required property string status
                required property int runningCount
                required property int totalCount
                required property bool isSaved
                required property bool fileExists
                required property bool isActive

                readonly property bool matchesFilter: page.searchQuery === ""
                    || name.toLowerCase().includes(page.searchQuery)
                    || configPath.toLowerCase().includes(page.searchQuery)

                visible: matchesFilter
                Layout.fillWidth: true

                contentItem: ColumnLayout {
                    spacing: Kirigami.Units.smallSpacing

                    RowLayout {
                        Layout.fillWidth: true
                        spacing: Kirigami.Units.mediumSpacing

                        Kirigami.Icon {
                            source: "application-x-compressed-tar"
                            Layout.preferredWidth: Kirigami.Units.iconSizes.medium
                            Layout.preferredHeight: Kirigami.Units.iconSizes.medium
                        }

                        ColumnLayout {
                            Layout.fillWidth: true
                            spacing: 2

                            RowLayout {
                                Layout.fillWidth: true
                                spacing: Kirigami.Units.smallSpacing

                                Kirigami.Heading {
                                    text: card.name
                                    level: 4
                                }

                                // State badge
                                QQC2.Label {
                                    readonly property string stateText: card.isActive
                                        ? i18np("%1 running", "%1 running", card.runningCount)
                                        : i18n("stopped")
                                    text: card.totalCount > 0 && card.isActive
                                        ? i18nc("running out of total services", "%1 / %2", card.runningCount, card.totalCount)
                                        : stateText
                                    font.pointSize: Kirigami.Theme.smallFont.pointSize
                                    padding: 3
                                    leftPadding: 6
                                    rightPadding: 6
                                    background: Rectangle {
                                        radius: 4
                                        color: card.isActive ? Kirigami.Theme.positiveTextColor : Kirigami.Theme.disabledTextColor
                                        opacity: 0.18
                                    }
                                }

                                QQC2.Label {
                                    visible: card.isSaved
                                    text: i18n("saved")
                                    font.pointSize: Kirigami.Theme.smallFont.pointSize
                                    opacity: 0.6
                                }

                                Item { Layout.fillWidth: true }
                            }

                            RowLayout {
                                Layout.fillWidth: true
                                spacing: Kirigami.Units.smallSpacing
                                Kirigami.Icon {
                                    visible: !card.fileExists
                                    source: "dialog-warning"
                                    Layout.preferredWidth: Kirigami.Units.iconSizes.small
                                    Layout.preferredHeight: Kirigami.Units.iconSizes.small
                                    QQC2.ToolTip.text: i18n("The compose file was not found at this path")
                                    QQC2.ToolTip.visible: fileWarnHover.hovered
                                    HoverHandler { id: fileWarnHover }
                                }
                                QQC2.Label {
                                    text: card.configPath !== "" ? card.configPath : i18n("(no compose file on disk — discovered from the engine)")
                                    font.family: "monospace"
                                    font.pointSize: Kirigami.Theme.smallFont.pointSize
                                    opacity: 0.7
                                    elide: Text.ElideMiddle
                                    Layout.fillWidth: true
                                }
                            }
                        }
                    }

                    // Actions
                    RowLayout {
                        Layout.fillWidth: true
                        spacing: 2

                        QQC2.Button {
                            visible: !card.isActive
                            enabled: card.fileExists && !dockerClient.composeRunning
                            text: i18n("Up")
                            icon.name: "media-playback-start"
                            onClicked: dockerClient.composeUp(card.name, card.configFiles)
                        }
                        QQC2.Button {
                            visible: card.isActive
                            enabled: card.fileExists
                            text: i18n("Stop")
                            icon.name: "media-playback-stop"
                            onClicked: dockerClient.composeStop(card.name, card.configFiles)
                        }
                        QQC2.Button {
                            visible: card.isActive
                            enabled: card.fileExists
                            text: i18n("Restart")
                            icon.name: "view-refresh"
                            onClicked: dockerClient.composeRestart(card.name, card.configFiles)
                        }

                        Item { Layout.fillWidth: true }

                        QQC2.ToolButton {
                            icon.name: "download"
                            enabled: card.fileExists && !dockerClient.composeRunning
                            QQC2.ToolTip.text: i18n("Pull images")
                            QQC2.ToolTip.visible: hovered
                            onClicked: dockerClient.composePull(card.name, card.configFiles)
                        }
                        QQC2.ToolButton {
                            icon.name: "view-list-text"
                            enabled: card.fileExists
                            QQC2.ToolTip.text: i18n("Logs")
                            QQC2.ToolTip.visible: hovered
                            onClicked: root.openComposeLogsFor(card.name, card.configFiles)
                        }
                        QQC2.ToolButton {
                            icon.name: "documentinfo"
                            enabled: card.fileExists
                            QQC2.ToolTip.text: i18n("Inspect merged config")
                            QQC2.ToolTip.visible: hovered
                            onClicked: dockerClient.inspectComposeConfig(card.name, card.configFiles)
                        }
                        QQC2.ToolButton {
                            icon.name: "application-menu"
                            QQC2.ToolTip.text: i18n("More actions")
                            QQC2.ToolTip.visible: hovered
                            onClicked: moreMenu.open()

                            QQC2.Menu {
                                id: moreMenu
                                QQC2.MenuItem {
                                    text: i18n("Start (existing containers)")
                                    enabled: card.fileExists && !card.isActive
                                    icon.name: "media-playback-start"
                                    onTriggered: dockerClient.composeStart(card.name, card.configFiles)
                                }
                                QQC2.MenuItem {
                                    text: i18n("Down (stop and remove)")
                                    enabled: card.fileExists && !dockerClient.composeRunning
                                    icon.name: "edit-delete"
                                    onTriggered: {
                                        downDialog.targetName = card.name
                                        downDialog.targetFiles = card.configFiles
                                        downDialog.open()
                                    }
                                }
                                QQC2.MenuItem {
                                    text: i18n("Down + remove volumes (deletes data)")
                                    enabled: card.fileExists && !dockerClient.composeRunning
                                    icon.name: "edit-delete-shred"
                                    onTriggered: {
                                        downVolumesDialog.targetName = card.name
                                        downVolumesDialog.targetFiles = card.configFiles
                                        downVolumesDialog.open()
                                    }
                                }
                                QQC2.MenuSeparator {}
                                QQC2.MenuItem {
                                    text: i18n("Remove from list")
                                    enabled: card.isSaved
                                    icon.name: "list-remove"
                                    onTriggered: dockerClient.removeSavedComposeFile(card.name)
                                }
                            }
                        }
                    }
                }
            }
        }
    }

    Kirigami.PromptDialog {
        id: downDialog
        property string targetName: ""
        property string targetFiles: ""
        title: i18n("Remove stack")
        subtitle: i18n("Stop and remove the containers and networks of “%1”? Named volumes are kept.", targetName)
        standardButtons: Kirigami.Dialog.Ok | Kirigami.Dialog.Cancel
        onAccepted: dockerClient.composeDown(targetName, targetFiles, false)
    }

    Kirigami.PromptDialog {
        id: downVolumesDialog
        property string targetName: ""
        property string targetFiles: ""
        title: i18n("Remove stack and volumes")
        subtitle: i18n("Remove “%1” INCLUDING its named volumes? This permanently deletes the stack's data and cannot be undone.", targetName)
        standardButtons: Kirigami.Dialog.Ok | Kirigami.Dialog.Cancel
        onAccepted: dockerClient.composeDown(targetName, targetFiles, true)
    }
}
