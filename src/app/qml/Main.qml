// SPDX-License-Identifier: LicenseRef-KDock-Proprietary
import QtQuick
import QtQuick.Controls as QQC2
import QtQuick.Layouts
import org.kde.kirigami as Kirigami

Kirigami.ApplicationWindow {
    id: root
    title: i18n("KDock")
    width: 1120
    height: 740
    minimumWidth: 760
    minimumHeight: 520

    property int currentSection: 0

    readonly property var pageComponents: [containersPageComponent, composePageComponent, imagesPageComponent,
                                           volumesPageComponent, networksPageComponent, systemPageComponent]

    function switchPage(sectionIndex) {
        currentSection = sectionIndex
        pageStack.replace(pageComponents[sectionIndex])
        if (!wideScreen) {
            globalDrawer.close()
        }
    }

    // Used by the screenshot mode (KDOCK_SCREENSHOT_SECTION).
    function openSection(name) {
        const sections = ["containers", "compose", "images", "volumes", "networks", "system"]
        const index = sections.indexOf(name)
        if (index >= 0) {
            switchPage(index)
        }
    }

    function openRunDialog(imageName) {
        runContainerDialog.initialImage = imageName || ""
        runContainerDialog.open()
    }

    function openLogsFor(id, name) {
        dockerClient.openLogs(id, name)
        logsSheet.open()
    }

    function openComposeLogsFor(name, configFiles) {
        dockerClient.openComposeLogs(name, configFiles)
        logsSheet.open()
    }

    Connections {
        target: dockerClient
        function onToastRequested(message, type) {
            root.showPassiveNotification(message, 3500)
        }
        function onInspectReady() {
            inspectSheet.open()
        }
        function onComposeOperationStarted() {
            composeOutputSheet.open()
        }
    }

    globalDrawer: Kirigami.OverlayDrawer {
        id: globalDrawer
        edge: Qt.LeftEdge
        modal: !root.wideScreen
        drawerOpen: root.wideScreen
        width: 240
        leftPadding: 0
        rightPadding: 0
        topPadding: 0
        bottomPadding: 0

        contentItem: ColumnLayout {
            spacing: 0

            // App & daemon status header
            Item {
                Layout.fillWidth: true
                Layout.preferredHeight: 92

                RowLayout {
                    anchors.fill: parent
                    anchors.margins: Kirigami.Units.largeSpacing
                    spacing: Kirigami.Units.mediumSpacing

                    Kirigami.Icon {
                        source: "qrc:/icons/io.github.marleys439.kdock.svg"
                        Layout.preferredWidth: 42
                        Layout.preferredHeight: 42
                    }

                    ColumnLayout {
                        Layout.fillWidth: true
                        spacing: 2

                        Kirigami.Heading {
                            text: i18n("KDock")
                            level: 3
                            Layout.fillWidth: true
                        }

                        RowLayout {
                            spacing: 6
                            Rectangle {
                                width: 8
                                height: 8
                                radius: 4
                                color: dockerClient.daemonRunning ? Kirigami.Theme.positiveTextColor : Kirigami.Theme.negativeTextColor
                            }
                            QQC2.Label {
                                text: dockerClient.daemonRunning
                                    ? i18n("Docker %1", dockerClient.dockerVersion)
                                    : i18n("Daemon offline")
                                font.pointSize: Kirigami.Theme.smallFont.pointSize
                                opacity: 0.8
                                elide: Text.ElideRight
                                Layout.fillWidth: true
                            }
                        }
                    }
                }
            }

            Kirigami.Separator {
                Layout.fillWidth: true
            }

            ListView {
                Layout.fillWidth: true
                Layout.fillHeight: true
                topMargin: Kirigami.Units.smallSpacing
                model: [
                    { title: i18n("Containers"), icon: "view-list-details", count: dockerClient.runningCount + "/" + dockerClient.totalContainers },
                    { title: i18n("Compose"), icon: "application-x-compressed-tar", count: String(dockerClient.composeProjectCount) },
                    { title: i18n("Images"), icon: "package-x-generic", count: String(dockerClient.imageCount) },
                    { title: i18n("Volumes"), icon: "drive-harddisk", count: String(dockerClient.volumeCount) },
                    { title: i18n("Networks"), icon: "network-workgroup", count: String(dockerClient.networkCount) },
                    { title: i18n("System"), icon: "configure", count: "" }
                ]
                delegate: QQC2.ItemDelegate {
                    required property int index
                    required property var modelData
                    width: ListView.view.width
                    highlighted: root.currentSection === index
                    icon.name: modelData.icon
                    text: modelData.title

                    contentItem: RowLayout {
                        spacing: Kirigami.Units.smallSpacing
                        Kirigami.Icon {
                            source: modelData.icon
                            Layout.preferredWidth: Kirigami.Units.iconSizes.smallMedium
                            Layout.preferredHeight: Kirigami.Units.iconSizes.smallMedium
                        }
                        QQC2.Label {
                            text: modelData.title
                            Layout.fillWidth: true
                            elide: Text.ElideRight
                        }
                        QQC2.Label {
                            visible: modelData.count !== ""
                            text: modelData.count
                            font.pointSize: Kirigami.Theme.smallFont.pointSize
                            opacity: 0.75
                        }
                    }

                    onClicked: root.switchPage(index)
                }
            }

            Kirigami.Separator {
                Layout.fillWidth: true
            }

            RowLayout {
                Layout.fillWidth: true
                Layout.margins: Kirigami.Units.smallSpacing

                QQC2.BusyIndicator {
                    running: dockerClient.busy || dockerClient.pulling
                    visible: running
                    Layout.preferredWidth: 20
                    Layout.preferredHeight: 20
                }

                QQC2.Label {
                    text: dockerClient.pulling ? i18n("Pulling image…")
                        : (dockerClient.busy ? i18n("Running action…")
                        : (dockerClient.showSampleNotice ? i18n("Sample data: nothing is changed") : i18n("Auto-refresh: 5s")))
                    font.pointSize: Kirigami.Theme.smallFont.pointSize
                    opacity: 0.65
                    Layout.fillWidth: true
                }

                QQC2.ToolButton {
                    icon.name: "view-refresh"
                    QQC2.ToolTip.text: i18n("Refresh Now")
                    QQC2.ToolTip.visible: hovered
                    onClicked: dockerClient.refreshAll()
                }
            }
        }
    }

    Component.onCompleted: {
        pageStack.push(containersPageComponent)
    }

    Component {
        id: containersPageComponent
        ContainersPage {}
    }
    Component {
        id: composePageComponent
        ComposePage {}
    }
    Component {
        id: imagesPageComponent
        ImagesPage {}
    }
    Component {
        id: volumesPageComponent
        VolumesPage {}
    }
    Component {
        id: networksPageComponent
        NetworksPage {}
    }
    Component {
        id: systemPageComponent
        SystemPage {}
    }

    LogsSheet {
        id: logsSheet
    }

    ComposeOutputSheet {
        id: composeOutputSheet
    }

    InspectSheet {
        id: inspectSheet
    }

    RunContainerDialog {
        id: runContainerDialog
    }
}
