// SPDX-License-Identifier: LicenseRef-KDock-Proprietary
import QtQuick
import QtQuick.Controls as QQC2
import QtQuick.Layouts
import org.kde.kirigami as Kirigami

Kirigami.Dialog {
    id: sheet
    title: dockerClient.composeTitle !== "" ? dockerClient.composeTitle : i18n("Compose output")
    preferredWidth: Math.min(root.width * 0.9, Kirigami.Units.gridUnit * 56)
    preferredHeight: Math.min(root.height * 0.85, Kirigami.Units.gridUnit * 32)
    padding: 0
    standardButtons: Kirigami.Dialog.Close

    customFooterActions: [
        Kirigami.Action {
            text: i18n("Copy")
            icon.name: "edit-copy"
            onTriggered: {
                outputArea.selectAll()
                outputArea.copy()
                outputArea.deselect()
                root.showPassiveNotification(i18n("Output copied to clipboard"), 2000)
            }
        }
    ]

    QQC2.ScrollView {
        QQC2.TextArea {
            id: outputArea
            readOnly: true
            text: dockerClient.composeOutput
            font.family: "monospace"
            font.pointSize: Kirigami.Theme.smallFont.pointSize
            wrapMode: TextEdit.WrapAnywhere
            selectByMouse: true
            background: null

            onTextChanged: if (length > 0) cursorPosition = length
        }
    }
}
