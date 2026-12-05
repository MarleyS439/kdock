// SPDX-License-Identifier: LicenseRef-KDock-Proprietary
import QtQuick
import QtQuick.Controls as QQC2
import QtQuick.Layouts
import org.kde.kirigami as Kirigami

Kirigami.Dialog {
    id: dialog
    title: i18n("Run New Container")
    standardButtons: Kirigami.Dialog.Ok | Kirigami.Dialog.Cancel
    preferredWidth: 520

    property string initialImage: ""

    onOpened: {
        imageField.text = initialImage
        nameField.clear()
        portsField.clear()
        envField.clear()
        volumesField.clear()
        restartCombo.currentIndex = 0
        autoRemoveBox.checked = false
        imageField.forceActiveFocus()
    }

    onAccepted: {
        dockerClient.runContainer(
            imageField.text,
            nameField.text,
            portsField.text,
            envField.text,
            volumesField.text,
            restartCombo.currentValue,
            autoRemoveBox.checked
        )
    }

    Kirigami.FormLayout {
        QQC2.TextField {
            id: imageField
            Kirigami.FormData.label: i18n("Image:")
            placeholderText: i18n("e.g. nginx:alpine, postgres:16")
            Layout.fillWidth: true
        }

        QQC2.TextField {
            id: nameField
            Kirigami.FormData.label: i18n("Container Name:")
            placeholderText: i18n("Optional (auto-generated if empty)")
            Layout.fillWidth: true
        }

        QQC2.TextField {
            id: portsField
            Kirigami.FormData.label: i18n("Ports:")
            placeholderText: i18n("8080:80, 8443:443")
            Layout.fillWidth: true
        }

        QQC2.TextField {
            id: envField
            Kirigami.FormData.label: i18n("Environment:")
            placeholderText: i18n("KEY=value, OTHER=123")
            Layout.fillWidth: true
        }

        QQC2.TextField {
            id: volumesField
            Kirigami.FormData.label: i18n("Volumes:")
            placeholderText: i18n("/host/path:/container/path")
            Layout.fillWidth: true
        }

        QQC2.ComboBox {
            id: restartCombo
            Kirigami.FormData.label: i18n("Restart Policy:")
            enabled: !autoRemoveBox.checked
            textRole: "text"
            valueRole: "value"
            model: [
                { text: i18nc("@item:inlistbox restart policy", "Never (no)"), value: "no" },
                { text: i18nc("@item:inlistbox restart policy", "Unless stopped (unless-stopped)"), value: "unless-stopped" },
                { text: i18nc("@item:inlistbox restart policy", "Always (always)"), value: "always" },
                { text: i18nc("@item:inlistbox restart policy", "On failure (on-failure)"), value: "on-failure" }
            ]
        }

        QQC2.CheckBox {
            id: autoRemoveBox
            Kirigami.FormData.label: i18n("Auto-remove:")
            text: i18n("Remove container automatically when it stops (--rm)")
        }
    }
}
