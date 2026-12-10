// SPDX-License-Identifier: LicenseRef-KDock-Proprietary
import QtQuick
import QtQuick.Controls as QQC2
import QtQuick.Layouts
import org.kde.kirigami as Kirigami

Kirigami.ScrollablePage {
    id: page
    title: i18n("Containers")

    property string searchQuery: ""
    property string stateFilter: "all" // "all", "running", "stopped"

    actions: [
        Kirigami.Action {
            text: i18n("Run Container")
            icon.name: "list-add"
            enabled: dockerClient.daemonRunning
            onTriggered: root.openRunDialog("")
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
                id: searchField
                Layout.fillWidth: true
                placeholderText: i18n("Filter containers by name, image or Compose project…")
                onTextChanged: page.searchQuery = text.trim().toLowerCase()
            }

            QQC2.ComboBox {
                model: [
                    { text: i18n("All (%1)", dockerClient.totalContainers), value: "all" },
                    { text: i18n("Running (%1)", dockerClient.runningCount), value: "running" },
                    { text: i18n("Stopped (%1)", dockerClient.stoppedCount + dockerClient.pausedCount), value: "stopped" }
                ]
                textRole: "text"
                valueRole: "value"
                onActivated: page.stateFilter = currentValue
            }
        }
    }

    ColumnLayout {
        width: parent.width
        spacing: Kirigami.Units.largeSpacing

        // Daemon offline placeholder
        Kirigami.PlaceholderMessage {
            Layout.fillWidth: true
            Layout.topMargin: Kirigami.Units.gridUnit * 3
            visible: !dockerClient.daemonRunning
            icon.name: "network-disconnect"
            text: i18n("Docker daemon is not running")
            explanation: dockerClient.daemonError
            helpfulAction: Kirigami.Action {
                icon.name: "media-playback-start"
                text: i18n("Start Docker Service")
                onTriggered: dockerClient.startDaemon()
            }
        }

        // Empty state when daemon is online
        Kirigami.PlaceholderMessage {
            Layout.fillWidth: true
            Layout.topMargin: Kirigami.Units.gridUnit * 3
            visible: dockerClient.daemonRunning && dockerClient.totalContainers === 0
            icon.name: "package-x-generic"
            text: i18n("No containers found")
            explanation: i18n("Run a container from an image, or open the Compose page to start a Docker Compose stack.")
            helpfulAction: Kirigami.Action {
                icon.name: "list-add"
                text: i18n("Run Container")
                onTriggered: root.openRunDialog("")
            }
        }

        Repeater {
            model: dockerClient.daemonRunning ? dockerClient.containers : null
            delegate: Kirigami.AbstractCard {
                id: card
                required property string id
                required property string shortId
                required property string name
                required property string image
                required property string containerState
                required property string status
                required property string ports
                required property string composeProject
                required property string composeService
                required property string cpuPerc
                required property string memUsage
                required property string memPerc
                required property int primaryHttpPort

                readonly property bool matchesFilter: {
                    if (page.stateFilter === "running" && containerState !== "running") return false
                    if (page.stateFilter === "stopped" && containerState === "running") return false
                    if (page.searchQuery === "") return true
                    return name.toLowerCase().includes(page.searchQuery)
                        || image.toLowerCase().includes(page.searchQuery)
                        || composeProject.toLowerCase().includes(page.searchQuery)
                        || shortId.toLowerCase().includes(page.searchQuery)
                }

                visible: matchesFilter
                Layout.fillWidth: true

                contentItem: ColumnLayout {
                    spacing: Kirigami.Units.smallSpacing

                    RowLayout {
                        Layout.fillWidth: true
                        spacing: Kirigami.Units.mediumSpacing

                        // Status dot
                        Rectangle {
                            width: 12
                            height: 12
                            radius: 6
                            color: card.containerState === "running" ? Kirigami.Theme.positiveTextColor
                                : (card.containerState === "paused" ? Kirigami.Theme.neutralTextColor : Kirigami.Theme.disabledTextColor)
                        }

                        ColumnLayout {
                            Layout.fillWidth: true
                            spacing: 2

                            RowLayout {
                                spacing: Kirigami.Units.smallSpacing
                                Kirigami.Heading {
                                    text: card.name
                                    level: 4
                                }
                                QQC2.Label {
                                    visible: card.composeProject !== ""
                                    text: card.composeProject
                                    font.pointSize: Kirigami.Theme.smallFont.pointSize
                                    padding: 3
                                    leftPadding: 6
                                    rightPadding: 6
                                    background: Rectangle {
                                        radius: 4
                                        color: Kirigami.Theme.highlightColor
                                        opacity: 0.2
                                    }
                                }
                                QQC2.Label {
                                    text: card.shortId
                                    font.family: "monospace"
                                    font.pointSize: Kirigami.Theme.smallFont.pointSize
                                    opacity: 0.6
                                }
                            }

                            QQC2.Label {
                                text: card.image + "  •  " + card.status
                                font.pointSize: Kirigami.Theme.smallFont.pointSize
                                opacity: 0.8
                                elide: Text.ElideRight
                                Layout.fillWidth: true
                            }
                        }

                        // Action buttons
                        RowLayout {
                            spacing: 2

                            QQC2.ToolButton {
                                visible: card.containerState !== "running" && card.containerState !== "paused"
                                icon.name: "media-playback-start"
                                QQC2.ToolTip.text: i18n("Start")
                                QQC2.ToolTip.visible: hovered
                                onClicked: dockerClient.startContainer(card.id, card.name)
                            }
                            QQC2.ToolButton {
                                visible: card.containerState === "running"
                                icon.name: "media-playback-stop"
                                QQC2.ToolTip.text: i18n("Stop")
                                QQC2.ToolTip.visible: hovered
                                onClicked: dockerClient.stopContainer(card.id, card.name)
                            }
                            QQC2.ToolButton {
                                visible: card.containerState === "paused"
                                icon.name: "media-playback-start"
                                QQC2.ToolTip.text: i18n("Resume")
                                QQC2.ToolTip.visible: hovered
                                onClicked: dockerClient.unpauseContainer(card.id, card.name)
                            }
                            QQC2.ToolButton {
                                visible: card.containerState === "running"
                                icon.name: "media-playback-pause"
                                QQC2.ToolTip.text: i18n("Pause")
                                QQC2.ToolTip.visible: hovered
                                onClicked: dockerClient.pauseContainer(card.id, card.name)
                            }
                            QQC2.ToolButton {
                                icon.name: "view-refresh"
                                QQC2.ToolTip.text: i18n("Restart")
                                QQC2.ToolTip.visible: hovered
                                onClicked: dockerClient.restartContainer(card.id, card.name)
                            }
                            QQC2.ToolButton {
                                visible: card.containerState === "running"
                                icon.name: "utilities-terminal"
                                QQC2.ToolTip.text: i18n("Open Shell in Konsole")
                                QQC2.ToolTip.visible: hovered
                                onClicked: dockerClient.openShell(card.id)
                            }
                            QQC2.ToolButton {
                                icon.name: "text-x-log"
                                QQC2.ToolTip.text: i18n("Live Logs")
                                QQC2.ToolTip.visible: hovered
                                onClicked: root.openLogsFor(card.id, card.name)
                            }
                            QQC2.ToolButton {
                                visible: card.containerState === "running" && card.primaryHttpPort > 0
                                icon.name: "internet-web-browser"
                                QQC2.ToolTip.text: i18n("Open http://localhost:%1", card.primaryHttpPort)
                                QQC2.ToolTip.visible: hovered
                                onClicked: dockerClient.openUrl("http://localhost:" + card.primaryHttpPort)
                            }
                            QQC2.ToolButton {
                                icon.name: "documentinfo"
                                QQC2.ToolTip.text: i18n("Inspect")
                                QQC2.ToolTip.visible: hovered
                                onClicked: dockerClient.inspectTarget(card.id, card.name)
                            }
                            QQC2.ToolButton {
                                icon.name: "edit-delete"
                                QQC2.ToolTip.text: i18n("Remove Container")
                                QQC2.ToolTip.visible: hovered
                                onClicked: {
                                    removeDialog.targetId = card.id
                                    removeDialog.targetName = card.name
                                    removeDialog.isRunning = (card.containerState === "running")
                                    removeDialog.open()
                                }
                            }
                        }
                    }

                    // Ports & Live stats row
                    RowLayout {
                        visible: card.ports !== "" || (card.containerState === "running" && card.cpuPerc !== "")
                        Layout.fillWidth: true
                        spacing: Kirigami.Units.largeSpacing

                        QQC2.Label {
                            visible: card.ports !== ""
                            text: i18n("Ports: %1", card.ports)
                            font.pointSize: Kirigami.Theme.smallFont.pointSize
                            opacity: 0.75
                            elide: Text.ElideRight
                            Layout.fillWidth: true
                        }

                        QQC2.Label {
                            visible: card.containerState === "running" && card.cpuPerc !== ""
                            text: i18n("CPU: %1  •  RAM: %2 (%3)", card.cpuPerc, card.memUsage, card.memPerc)
                            font.family: "monospace"
                            font.pointSize: Kirigami.Theme.smallFont.pointSize
                            opacity: 0.85
                        }
                    }
                }
            }
        }
    }

    Kirigami.PromptDialog {
        id: removeDialog
        property string targetId: ""
        property string targetName: ""
        property bool isRunning: false

        title: i18n("Remove Container")
        subtitle: isRunning
            ? i18n("Container \"%1\" is running. Force stop and remove it?", targetName)
            : i18n("Are you sure you want to remove container \"%1\"?", targetName)
        standardButtons: Kirigami.Dialog.Ok | Kirigami.Dialog.Cancel
        onAccepted: dockerClient.removeContainer(targetId, targetName, isRunning)
    }
}
