// SPDX-License-Identifier: LicenseRef-KDock-Proprietary
import QtQuick
import QtQuick.Controls as QQC2
import QtQuick.Layouts
import org.kde.kirigami as Kirigami

Kirigami.ScrollablePage {
    id: page
    title: i18n("System & Storage")

    actions: [
        Kirigami.Action {
            text: i18n("Prune System")
            icon.name: "edit-clear-history"
            enabled: dockerClient.daemonRunning
            onTriggered: pruneSystemDialog.open()
        },
        Kirigami.Action {
            text: i18n("Refresh")
            icon.name: "view-refresh"
            onTriggered: dockerClient.refreshAll()
        }
    ]

    ColumnLayout {
        width: parent.width
        spacing: Kirigami.Units.largeSpacing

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

        Kirigami.Card {
            visible: dockerClient.daemonRunning
            Layout.fillWidth: true
            header: Kirigami.Heading {
                text: i18n("Docker Engine")
                level: 3
                padding: Kirigami.Units.largeSpacing
            }
            contentItem: Kirigami.FormLayout {
                QQC2.Label {
                    Kirigami.FormData.label: i18n("Engine Version:")
                    text: dockerClient.dockerVersion
                }
                QQC2.Label {
                    Kirigami.FormData.label: i18n("Operating System:")
                    text: dockerClient.serverOs
                }
                QQC2.Label {
                    Kirigami.FormData.label: i18n("Storage Driver:")
                    text: dockerClient.storageDriver
                }
                QQC2.Label {
                    Kirigami.FormData.label: i18n("Docker Root Dir:")
                    text: dockerClient.rootDir
                    font.family: "monospace"
                }
                QQC2.Label {
                    Kirigami.FormData.label: i18n("Containers:")
                    text: i18n("%1 running, %2 paused, %3 stopped (%4 total)",
                               dockerClient.runningCount,
                               dockerClient.pausedCount,
                               dockerClient.stoppedCount,
                               dockerClient.totalContainers)
                }
            }
        }

        Kirigami.Card {
            visible: dockerClient.daemonRunning && dockerClient.diskUsageItems.length > 0
            Layout.fillWidth: true
            header: Kirigami.Heading {
                text: i18n("Disk Usage")
                level: 3
                padding: Kirigami.Units.largeSpacing
            }
            contentItem: ColumnLayout {
                spacing: Kirigami.Units.smallSpacing
                Repeater {
                    model: dockerClient.diskUsageItems
                    delegate: RowLayout {
                        required property var modelData
                        Layout.fillWidth: true
                        Layout.leftMargin: Kirigami.Units.largeSpacing
                        Layout.rightMargin: Kirigami.Units.largeSpacing
                        spacing: Kirigami.Units.largeSpacing

                        QQC2.Label {
                            text: modelData.type
                            font.bold: true
                            Layout.preferredWidth: 140
                        }
                        QQC2.Label {
                            text: i18n("Total: %1 (Active: %2)", modelData.totalCount, modelData.active)
                            Layout.fillWidth: true
                        }
                        QQC2.Label {
                            text: modelData.size
                            font.family: "monospace"
                            Layout.preferredWidth: 100
                            horizontalAlignment: Text.AlignRight
                        }
                        QQC2.Label {
                            text: i18n("Reclaimable: %1", modelData.reclaimable)
                            font.pointSize: Kirigami.Theme.smallFont.pointSize
                            opacity: 0.75
                            Layout.preferredWidth: 200
                            horizontalAlignment: Text.AlignRight
                        }
                    }
                }
            }
        }
    }

    Kirigami.PromptDialog {
        id: pruneSystemDialog
        title: i18n("Prune Unused Docker Resources")
        subtitle: i18n("This will remove all stopped containers, unused networks, dangling images, and unused build cache.")
        standardButtons: Kirigami.Dialog.Ok | Kirigami.Dialog.Cancel
        onAccepted: dockerClient.pruneSystem()
    }
}
