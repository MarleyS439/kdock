// SPDX-License-Identifier: LicenseRef-KDock-Proprietary
import QtQuick
import QtQuick.Controls as QQC2
import QtQuick.Layouts
import org.kde.kirigami as Kirigami

Kirigami.ScrollablePage {
    id: page
    title: i18n("Volumes")

    property string searchQuery: ""

    actions: [
        Kirigami.Action {
            text: i18n("Prune Unused")
            icon.name: "edit-clear-history"
            enabled: dockerClient.daemonRunning
            onTriggered: pruneDialog.open()
        },
        Kirigami.Action {
            text: i18n("Refresh")
            icon.name: "view-refresh"
            onTriggered: dockerClient.refreshAll()
        }
    ]

    header: QQC2.ToolBar {
        visible: dockerClient.daemonRunning
        contentItem: Kirigami.SearchField {
            placeholderText: i18n("Filter volumes…")
            onTextChanged: page.searchQuery = text.trim().toLowerCase()
        }
    }

    ColumnLayout {
        width: parent.width
        spacing: Kirigami.Units.largeSpacing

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
            visible: dockerClient.daemonRunning && dockerClient.volumeCount === 0
            icon.name: "drive-harddisk"
            text: i18n("No Docker volumes")
        }

        Repeater {
            model: dockerClient.daemonRunning ? dockerClient.volumes : null
            delegate: Kirigami.AbstractCard {
                id: card
                required property string id
                required property string name
                required property string driver
                required property string scope
                required property string detail

                readonly property bool matchesFilter: page.searchQuery === ""
                    || name.toLowerCase().includes(page.searchQuery)
                    || detail.toLowerCase().includes(page.searchQuery)

                visible: matchesFilter
                Layout.fillWidth: true

                contentItem: RowLayout {
                    spacing: Kirigami.Units.mediumSpacing

                    Kirigami.Icon {
                        source: "drive-harddisk"
                        Layout.preferredWidth: Kirigami.Units.iconSizes.medium
                        Layout.preferredHeight: Kirigami.Units.iconSizes.medium
                    }

                    ColumnLayout {
                        Layout.fillWidth: true
                        spacing: 2

                        Kirigami.Heading {
                            text: card.name
                            level: 4
                            elide: Text.ElideRight
                            Layout.fillWidth: true
                        }
                        QQC2.Label {
                            text: i18n("Driver: %1 (%2)  •  %3", card.driver, card.scope, card.detail)
                            font.pointSize: Kirigami.Theme.smallFont.pointSize
                            opacity: 0.75
                            elide: Text.ElideMiddle
                            Layout.fillWidth: true
                        }
                    }

                    RowLayout {
                        spacing: 2
                        QQC2.ToolButton {
                            icon.name: "documentinfo"
                            QQC2.ToolTip.text: i18n("Inspect")
                            QQC2.ToolTip.visible: hovered
                            onClicked: dockerClient.inspectTarget(card.name, card.name)
                        }
                        QQC2.ToolButton {
                            icon.name: "edit-delete"
                            QQC2.ToolTip.text: i18n("Remove Volume")
                            QQC2.ToolTip.visible: hovered
                            onClicked: {
                                removeVolDialog.targetName = card.name
                                removeVolDialog.open()
                            }
                        }
                    }
                }
            }
        }
    }

    Kirigami.PromptDialog {
        id: removeVolDialog
        property string targetName: ""
        title: i18n("Remove Volume")
        subtitle: i18n("Remove volume \"%1\"? All data inside it will be lost.", targetName)
        standardButtons: Kirigami.Dialog.Ok | Kirigami.Dialog.Cancel
        onAccepted: dockerClient.removeVolume(targetName)
    }

    Kirigami.PromptDialog {
        id: pruneDialog
        title: i18n("Prune Unused Volumes")
        subtitle: i18n("Remove all local volumes not used by at least one container?")
        standardButtons: Kirigami.Dialog.Ok | Kirigami.Dialog.Cancel
        onAccepted: dockerClient.pruneVolumes()
    }
}
