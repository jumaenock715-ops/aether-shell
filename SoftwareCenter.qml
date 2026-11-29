import QtQuick

Item {
    id: root
    property string query: ""
    property string confirmRemoval: ""

    Rectangle {
        anchors.fill: parent
        color: Theme.surfaceStrong
    }

    Column {
        anchors.fill: parent
        anchors.margins: 24
        spacing: 14

        Text {
            text: "Software"
            color: Theme.text
            font.pixelSize: 21
            font.bold: true
        }
        Text {
            width: parent.width
            text: "Find applications available from this system's APT repositories. Installing or removing software requires administrator approval."
            wrapMode: Text.WordWrap
            color: Theme.textDim
            font.pixelSize: 12
        }

        Row {
            width: parent.width
            height: 42
            spacing: 8

            Rectangle {
                width: parent.width - searchButton.width - 8
                height: 42
                radius: 10
                color: Theme.surface
                border.color: searchInput.activeFocus ? Theme.accent : Theme.border

                TextInput {
                    id: searchInput
                    anchors.fill: parent
                    anchors.leftMargin: 12
                    anchors.rightMargin: 12
                    verticalAlignment: TextInput.AlignVCenter
                    color: Theme.text
                    font.pixelSize: 13
                    clip: true
                    onTextChanged: root.query = text
                    Keys.onReturnPressed: SystemBridge.software.search(root.query)
                    Text {
                        anchors.verticalCenter: parent.verticalCenter
                        visible: searchInput.text.length === 0
                        text: "Search packages…"
                        color: Theme.textDim
                        font.pixelSize: 13
                    }
                }
            }

            Rectangle {
                id: searchButton
                width: 84
                height: 42
                radius: 10
                color: Theme.accent
                Text {
                    anchors.centerIn: parent
                    text: "Search"
                    color: "white"
                    font.pixelSize: 12
                    font.bold: true
                }
                MouseArea {
                    anchors.fill: parent
                    enabled: !SystemBridge.software.busy && SystemBridge.software.available
                    cursorShape: Qt.PointingHandCursor
                    onClicked: SystemBridge.software.search(root.query)
                }
            }
        }

        Text {
            width: parent.width
            text: SystemBridge.software.status
            color: Theme.textDim
            font.pixelSize: 11
            wrapMode: Text.WordWrap
        }

        Text {
            visible: !SystemBridge.software.available
            width: parent.width
            text: "This build currently supports Debian/Ubuntu systems with APT, dpkg and PolicyKit. A different package backend will be needed for other distributions."
            color: "#D99A45"
            wrapMode: Text.WordWrap
            font.pixelSize: 12
        }

        Rectangle {
            width: parent.width
            height: 1
            color: Theme.border
        }

        ListView {
            id: packageList
            width: parent.width
            height: parent.height - 190
            clip: true
            spacing: 8
            model: SystemBridge.software.packages

            delegate: Rectangle {
                required property string name
                required property string description
                required property bool installed
                width: packageList.width
                height: 74
                radius: 10
                color: Theme.surface
                border.color: Theme.border

                Column {
                    anchors.left: parent.left
                    anchors.right: action.left
                    anchors.leftMargin: 12
                    anchors.rightMargin: 10
                    anchors.verticalCenter: parent.verticalCenter
                    spacing: 4
                    Text {
                        text: name
                        color: Theme.text
                        font.pixelSize: 12
                        font.bold: true
                        elide: Text.ElideRight
                        width: parent.width
                    }
                    Text {
                        text: description
                        color: Theme.textDim
                        font.pixelSize: 11
                        elide: Text.ElideRight
                        width: parent.width
                    }
                    Text {
                        visible: installed
                        text: "Installed"
                        color: "#3DBB83"
                        font.pixelSize: 10
                    }
                }

                Rectangle {
                    id: action
                    anchors.right: parent.right
                    anchors.rightMargin: 10
                    anchors.verticalCenter: parent.verticalCenter
                    width: 76
                    height: 30
                    radius: 15
                    color: installed ? Theme.surfaceStrong : Theme.accent
                    border.color: installed ? Theme.border : Theme.accent
                    Text {
                        anchors.centerIn: parent
                        text: installed ? (root.confirmRemoval === name ? "Confirm" : "Remove") : "Install"
                        color: installed ? Theme.text : "white"
                        font.pixelSize: 10
                        font.bold: true
                    }
                    MouseArea {
                        anchors.fill: parent
                        enabled: !SystemBridge.software.busy && SystemBridge.software.available
                        cursorShape: Qt.PointingHandCursor
                        onClicked: {
                            if (!installed) {
                                SystemBridge.software.install(name)
                                root.confirmRemoval = ""
                            } else if (root.confirmRemoval === name) {
                                SystemBridge.software.remove(name)
                                root.confirmRemoval = ""
                            } else {
                                root.confirmRemoval = name
                            }
                        }
                    }
                }
            }

            Text {
                anchors.centerIn: parent
                visible: packageList.count === 0
                text: root.query.length ? "No matching packages. Try another search." : "Search the repositories to browse available software."
                color: Theme.textDim
                font.pixelSize: 12
                width: parent.width - 30
                horizontalAlignment: Text.AlignHCenter
                wrapMode: Text.WordWrap
            }
        }
    }
}
