// SPDX-License-Identifier: LicenseRef-KDock-Proprietary
import QtQuick
import QtQuick.Controls as QQC2
import QtQuick.Layouts
import org.kde.kirigami as Kirigami

Kirigami.ScrollablePage {
    id: page
    title: i18n("Networks")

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
            placeholderText: i18n("Filter networks…")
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

        Repeater {
            model: dockerClient.daemonRunning ? dockerClient.networks : null
            delegate: Kirigami.AbstractCard {
                id: card
                required property string id
                required property string name
                required property string driver
                required property string scope
                required property string detail
                required property bool builtIn

                readonly property bool matchesFilter: page.searchQuery === ""
                    || name.toLowerCase().includes(page.searchQuery)
                    || driver.toLowerCase().includes(page.searchQuery)

                visible: matchesFilter
                Layout.fillWidth: true

                contentItem: RowLayout {
                    spacing: Kirigami.Units.mediumSpacing

                    Kirigami.Icon {
                        source: "network-workgroup"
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
                            QQC2.Label {
                                visible: card.builtIn
                                text: i18n("Built-in")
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
                                text: card.detail
                                font.family: "monospace"
                                font.pointSize: Kirigami.Theme.smallFont.pointSize
                                opacity: 0.6
                            }
                        }

                        QQC2.Label {
                            text: i18n("Driver: %1  •  Scope: %2", card.driver, card.scope)
                            font.pointSize: Kirigami.Theme.smallFont.pointSize
                            opacity: 0.75
                            elide: Text.ElideRight
                            Layout.fillWidth: true
                        }
                    }

                    RowLayout {
                        spacing: 2
                        QQC2.ToolButton {
                            icon.name: "documentinfo"
                            QQC2.ToolTip.text: i18n("Inspect")
                            QQC2.ToolTip.visible: hovered
                            onClicked: dockerClient.inspectTarget(card.id, card.name)
                        }
                        QQC2.ToolButton {
                            visible: !card.builtIn
                            icon.name: "edit-delete"
                            QQC2.ToolTip.text: i18n("Remove Network")
                            QQC2.ToolTip.visible: hovered
                            onClicked: {
                                removeNetDialog.targetId = card.id
                                removeNetDialog.targetName = card.name
                                removeNetDialog.open()
                            }
                        }
                    }
                }
            }
        }
    }

    Kirigami.PromptDialog {
        id: removeNetDialog
        property string targetId: ""
        property string targetName: ""
        title: i18n("Remove Network")
        subtitle: i18n("Remove network \"%1\"?", targetName)
        standardButtons: Kirigami.Dialog.Ok | Kirigami.Dialog.Cancel
        onAccepted: dockerClient.removeNetwork(targetId, targetName)
    }

    Kirigami.PromptDialog {
        id: pruneDialog
        title: i18n("Prune Unused Networks")
        subtitle: i18n("Remove all custom networks not used by any container?")
        standardButtons: Kirigami.Dialog.Ok | Kirigami.Dialog.Cancel
        onAccepted: dockerClient.pruneNetworks()
    }
}
