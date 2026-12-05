// SPDX-License-Identifier: LicenseRef-KDock-Proprietary
import QtQuick
import QtQuick.Controls as QQC2
import QtQuick.Layouts
import org.kde.kirigami as Kirigami

Kirigami.ScrollablePage {
    id: page
    title: i18n("Images")

    property string searchQuery: ""

    actions: [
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
                placeholderText: i18n("Filter images…")
                onTextChanged: page.searchQuery = text.trim().toLowerCase()
            }

            QQC2.TextField {
                id: pullField
                Layout.preferredWidth: 260
                placeholderText: i18n("Pull image (e.g. nginx:alpine)")
                enabled: !dockerClient.pulling
                onAccepted: pullBtn.clicked()
            }

            QQC2.Button {
                id: pullBtn
                text: i18n("Pull")
                icon.name: "download"
                enabled: !dockerClient.pulling && pullField.text.trim() !== ""
                onClicked: {
                    dockerClient.pullImage(pullField.text)
                    pullField.clear()
                }
            }
        }
    }

    ColumnLayout {
        width: parent.width
        spacing: Kirigami.Units.largeSpacing

        Kirigami.InlineMessage {
            Layout.fillWidth: true
            visible: dockerClient.pulling || dockerClient.pullOutput !== ""
            type: dockerClient.pulling ? Kirigami.MessageType.Information : Kirigami.MessageType.Positive
            text: dockerClient.pullOutput.trim().split("\n").slice(-3).join("\n")
            showCloseButton: !dockerClient.pulling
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
            visible: dockerClient.daemonRunning && dockerClient.imageCount === 0
            icon.name: "package-x-generic"
            text: i18n("No local images")
            explanation: i18n("Use the Pull field above to download an image from Docker Hub or another registry.")
        }

        Repeater {
            model: dockerClient.daemonRunning ? dockerClient.images : null
            delegate: Kirigami.AbstractCard {
                id: card
                required property string id
                required property string shortId
                required property string repository
                required property string tag
                required property string size
                required property string createdSince

                readonly property bool untagged: repository === "<none>"
                readonly property string fullName: untagged ? shortId : repository + ":" + tag
                readonly property bool matchesFilter: page.searchQuery === ""
                    || fullName.toLowerCase().includes(page.searchQuery)
                    || shortId.toLowerCase().includes(page.searchQuery)

                visible: matchesFilter
                Layout.fillWidth: true

                contentItem: RowLayout {
                    spacing: Kirigami.Units.mediumSpacing

                    Kirigami.Icon {
                        source: "package-x-generic"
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
                                text: card.untagged ? i18nc("image without a name", "Untagged image") : card.repository
                                level: 4
                            }
                            QQC2.Label {
                                visible: card.tag !== "<none>"
                                text: card.tag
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
                            text: i18n("%1  •  Created %2", card.size, card.createdSince)
                            font.pointSize: Kirigami.Theme.smallFont.pointSize
                            opacity: 0.75
                            elide: Text.ElideRight
                            Layout.fillWidth: true
                        }
                    }

                    RowLayout {
                        spacing: 2
                        QQC2.Button {
                            text: i18n("Run")
                            icon.name: "media-playback-start"
                            onClicked: root.openRunDialog(card.fullName)
                        }
                        QQC2.ToolButton {
                            icon.name: "documentinfo"
                            QQC2.ToolTip.text: i18n("Inspect")
                            QQC2.ToolTip.visible: hovered
                            onClicked: dockerClient.inspectTarget(card.id, card.fullName)
                        }
                        QQC2.ToolButton {
                            icon.name: "edit-delete"
                            QQC2.ToolTip.text: i18n("Remove Image")
                            QQC2.ToolTip.visible: hovered
                            onClicked: {
                                removeImgDialog.targetId = card.id
                                removeImgDialog.targetLabel = card.fullName
                                removeImgDialog.open()
                            }
                        }
                    }
                }
            }
        }
    }

    Kirigami.PromptDialog {
        id: removeImgDialog
        property string targetId: ""
        property string targetLabel: ""

        title: i18n("Remove Image")
        subtitle: i18n("Remove image \"%1\"?", targetLabel)
        standardButtons: Kirigami.Dialog.Ok | Kirigami.Dialog.Cancel
        onAccepted: dockerClient.removeImage(targetId, targetLabel, false)
    }
}
