// SPDX-License-Identifier: LicenseRef-KDock-Proprietary
import QtQuick
import QtQuick.Controls as QQC2
import QtQuick.Layouts
import org.kde.kirigami as Kirigami

Kirigami.Dialog {
    id: sheet
    title: i18n("Logs: %1", dockerClient.logsContainerName)
    preferredWidth: Math.min(root.width * 0.9, Kirigami.Units.gridUnit * 56)
    preferredHeight: Math.min(root.height * 0.85, Kirigami.Units.gridUnit * 36)
    padding: 0
    standardButtons: Kirigami.Dialog.Close

    property bool followTail: true

    onClosed: dockerClient.stopLogs()

    customFooterActions: [
        Kirigami.Action {
            text: i18n("Follow")
            icon.name: "go-bottom"
            checkable: true
            checked: sheet.followTail
            onToggled: sheet.followTail = checked
        },
        Kirigami.Action {
            text: i18n("Copy")
            icon.name: "edit-copy"
            onTriggered: {
                logsArea.selectAll()
                logsArea.copy()
                logsArea.deselect()
                root.showPassiveNotification(i18n("Logs copied to clipboard"), 2000)
            }
        },
        Kirigami.Action {
            text: i18n("Clear")
            icon.name: "edit-clear"
            onTriggered: dockerClient.clearLogs()
        }
    ]

    QQC2.ScrollView {
        QQC2.TextArea {
            id: logsArea
            readOnly: true
            text: dockerClient.logsText
            font.family: "monospace"
            font.pointSize: Kirigami.Theme.smallFont.pointSize
            wrapMode: TextEdit.WrapAnywhere
            selectByMouse: true
            background: null

            onTextChanged: {
                if (sheet.followTail && length > 0) {
                    cursorPosition = length
                }
            }
        }
    }
}
