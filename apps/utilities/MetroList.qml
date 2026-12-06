// SPDX-License-Identifier: GPL-3.0-or-later
pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls
import QtQuick.Dialogs
import QtQuick.Layouts

UtilityWindow {
    id: root
    width: 640
    height: 430
    title: chinese ? "MetroList 集成 · owoDE" : "MetroList integration · owoDE"
    property url appImage
    property url checksumFile

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 24
        spacing: 12
        Label {
            text: "MetroList"
            font.pixelSize: 28
            font.weight: Font.DemiBold
            Accessible.role: Accessible.Heading
        }
        Label {
            Layout.fillWidth: true
            wrapMode: Text.WordWrap
            text: root.chinese ? "选择官方发布的 Linux AppImage 和同一版本的 SHA256SUMS。校验通过后，MetroList 会出现在应用菜单里。"
                               : "Choose an official Linux AppImage and its matching SHA256SUMS. MetroList will appear in the app menu after verification."
        }
        Button {
            text: root.chinese ? "查看官方发布" : "Official releases"
            onClicked: Qt.openUrlExternally("https://github.com/MetrolistGroup/Metrolist/releases")
        }
        RowLayout {
            Layout.fillWidth: true
            Button {
                text: root.chinese ? "选择 AppImage…" : "Choose AppImage…"
                enabled: !Utilities.metroListBusy
                onClicked: imageDialog.open()
            }
            Button {
                text: root.chinese ? "选择 SHA256SUMS…" : "Choose SHA256SUMS…"
                enabled: !Utilities.metroListBusy
                onClicked: checksumDialog.open()
            }
        }
        Label {
            Layout.fillWidth: true
            visible: root.appImage.toString().length || root.checksumFile.toString().length
            elide: Text.ElideMiddle
            textFormat: Text.PlainText
            text: [Utilities.fileName(root.appImage), Utilities.fileName(root.checksumFile)].filter(name => name.length).join("  ·  ")
        }
        RowLayout {
            Layout.fillWidth: true
            Button {
                text: Utilities.metroListEnabled ? (root.chinese ? "更新" : "Update") : (root.chinese ? "启用 MetroList" : "Enable MetroList")
                highlighted: true
                enabled: !Utilities.metroListBusy && root.appImage.toString().length > 0 && root.checksumFile.toString().length > 0
                onClicked: Utilities.enableMetroList(root.appImage, root.checksumFile)
            }
            Button {
                text: root.chinese ? "打开 MetroList" : "Open MetroList"
                visible: Utilities.metroListEnabled
                enabled: !Utilities.metroListBusy
                onClicked: Utilities.launchMetroList()
            }
            Button {
                text: root.chinese ? "移除菜单入口" : "Remove launcher"
                visible: Utilities.metroListEnabled
                enabled: !Utilities.metroListBusy
                onClicked: Utilities.disableMetroList()
            }
        }
        BusyIndicator {
            running: Utilities.metroListBusy
            visible: running
        }
        Label {
            Layout.fillWidth: true
            visible: text.length > 0
            text: Utilities.message
            textFormat: Text.PlainText
            wrapMode: Text.WordWrap
            Accessible.role: Accessible.AlertMessage
        }
        Item { Layout.fillHeight: true }
    }
    FileDialog {
        id: imageDialog
        title: root.chinese ? "选择 MetroList AppImage" : "Choose MetroList AppImage"
        nameFilters: ["AppImage (*.AppImage)"]
        onAccepted: root.appImage = selectedFile
    }
    FileDialog {
        id: checksumDialog
        title: root.chinese ? "选择校验文件" : "Choose checksum file"
        onAccepted: root.checksumFile = selectedFile
    }
}
