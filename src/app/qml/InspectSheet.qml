// SPDX-License-Identifier: LicenseRef-KDock-Proprietary
import QtQuick
import QtQuick.Controls as QQC2
import QtQuick.Layouts
import org.kde.kirigami as Kirigami

Kirigami.Dialog {
    id: sheet
    title: i18n("Inspect: %1", dockerClient.inspectTitle)
    preferredWidth: Math.min(root.width * 0.9, Kirigami.Units.gridUnit * 56)
    preferredHeight: Math.min(root.height * 0.85, Kirigami.Units.gridUnit * 36)
    padding: 0
    standardButtons: Kirigami.Dialog.Close

    customFooterActions: [
        Kirigami.Action {
            text: i18n("Copy JSON")
            icon.name: "edit-copy"
            onTriggered: {
                inspectArea.selectAll()
                inspectArea.copy()
                inspectArea.deselect()
                root.showPassiveNotification(i18n("JSON copied to clipboard"), 2000)
            }
        }
    ]

    QQC2.ScrollView {
        QQC2.TextArea {
            id: inspectArea
            readOnly: true
            text: dockerClient.inspectText
            font.family: "monospace"
            font.pointSize: Kirigami.Theme.smallFont.pointSize
            wrapMode: TextEdit.NoWrap
            selectByMouse: true
            background: null
        }
    }
}
