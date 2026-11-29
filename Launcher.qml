import QtQuick

Item {
    id: root
    signal launch(var app)
    signal closeRequested()

    property string query: ""
    property string selectedCategory: "All"
    readonly property var categories: [
        "All", "Accessories", "Development", "Education", "Games",
        "Graphics", "Internet", "Multimedia", "Office", "Science",
        "Settings", "System", "Other"
    ]

    function appCategory(app) {
        if (app.category !== undefined && app.category !== "") return app.category
        if (app.appId === "browser") return "Internet"
        if (app.appId === "media") return "Multimedia"
        if (app.appId === "notes") return "Office"
        if (app.appId === "settings") return "Settings"
        if (app.appId === "software") return "System"
        if (app.appId === "terminal" || app.appId === "android") return "System"
        return "Accessories"
    }

    readonly property var results: {
        var needle = query.toLowerCase()
        var all = Apps.list.concat(AppCatalog.apps)
        var filtered = all.filter(function (app) {
            var matchesText = app.name.toLowerCase().indexOf(needle) >= 0
            var matchesCategory = selectedCategory === "All" || appCategory(app) === selectedCategory
            return matchesText && matchesCategory
        })
        filtered.sort(function (a, b) {
            return a.name.localeCompare(b.name, undefined, { sensitivity: "base" })
        })
        return filtered
    }

    onVisibleChanged: if (visible) {
        AppCatalog.reload()
        query = ""
        selectedCategory = "All"
        search.text = ""
        search.forceActiveFocus()
    }

    Rectangle {
        anchors.fill: parent
        color: Qt.rgba(0, 0, 0, 0.55)
        MouseArea { anchors.fill: parent; onClicked: root.closeRequested() }
    }

    Rectangle {
        id: panel
        anchors.centerIn: parent
        width: Math.min(820, root.width - 60)
        height: Math.min(620, root.height - 100)
        radius: 24
        color: Theme.panel
        border.color: Theme.border

        Rectangle {
            id: searchBox
            anchors { top: parent.top; left: parent.left; right: parent.right; margins: 24 }
            height: 44
            radius: 22
            color: Theme.surface
            border.color: search.activeFocus ? Theme.accent : Theme.border

            TextInput {
                id: search
                anchors.fill: parent
                anchors.leftMargin: 20
                anchors.rightMargin: 20
                verticalAlignment: TextInput.AlignVCenter
                color: Theme.text
                font.pixelSize: 15
                selectionColor: Theme.accent
                clip: true
                onTextChanged: root.query = text
                Keys.onEscapePressed: root.closeRequested()
                Keys.onReturnPressed: if (root.results.length > 0) root.launch(root.results[0])
                Text {
                    visible: search.text.length === 0
                    anchors.verticalCenter: parent.verticalCenter
                    text: "Search installed applications..."
                    color: Theme.textDim
                    font.pixelSize: 15
                }
            }
        }

        Flickable {
            id: categoryScroller
            anchors { top: searchBox.bottom; left: parent.left; right: parent.right; leftMargin: 24; rightMargin: 24; topMargin: 14 }
            height: 38
            contentWidth: categoryRow.width
            contentHeight: height
            clip: true
            boundsBehavior: Flickable.StopAtBounds

            Row {
                id: categoryRow
                spacing: 8
                Repeater {
                    model: root.categories
                    delegate: Rectangle {
                        required property string modelData
                        width: categoryLabel.implicitWidth + 24
                        height: 32
                        radius: 16
                        color: root.selectedCategory === modelData ? Theme.accent : Theme.surface
                        border.color: root.selectedCategory === modelData ? Theme.accent : Theme.border
                        Text {
                            id: categoryLabel
                            anchors.centerIn: parent
                            text: modelData
                            color: root.selectedCategory === modelData ? "white" : Theme.text
                            font.pixelSize: 12
                        }
                        MouseArea {
                            anchors.fill: parent
                            cursorShape: Qt.PointingHandCursor
                            onClicked: root.selectedCategory = modelData
                        }
                    }
                }
            }
        }

        Text {
            id: resultCount
            anchors { top: categoryScroller.bottom; left: parent.left; leftMargin: 26; topMargin: 10 }
            text: root.results.length + (root.results.length === 1 ? " application" : " applications")
            color: Theme.textDim
            font.pixelSize: 11
        }

        Flickable {
            id: scroller
            anchors { top: resultCount.bottom; left: parent.left; right: parent.right; bottom: parent.bottom; margins: 24 }
            anchors.topMargin: 12
            clip: true
            contentWidth: width
            contentHeight: grid.height
            boundsBehavior: Flickable.StopAtBounds

            Flow {
                id: grid
                width: scroller.width
                spacing: 14
                Repeater {
                    model: root.results
                    delegate: Item {
                        required property var modelData
                        width: 110
                        height: 110
                        scale: tileArea.containsMouse ? 1.06 : 1.0
                        Behavior on scale { NumberAnimation { duration: 120 } }

                        Column {
                            anchors.horizontalCenter: parent.horizontalCenter
                            spacing: 8
                            AppIcon {
                                size: 60
                                tint: modelData.tint
                                label: modelData.name
                                iconName: modelData.icon !== undefined ? modelData.icon : ""
                                anchors.horizontalCenter: parent.horizontalCenter
                            }
                            Text {
                                width: 100
                                text: modelData.name
                                elide: Text.ElideRight
                                horizontalAlignment: Text.AlignHCenter
                                color: Theme.text
                                font.pixelSize: 12
                            }
                        }
                        MouseArea {
                            id: tileArea
                            anchors.fill: parent
                            hoverEnabled: true
                            cursorShape: Qt.PointingHandCursor
                            onClicked: root.launch(modelData)
                        }
                    }
                }
            }
        }

        Text {
            visible: root.results.length === 0
            anchors.centerIn: parent
            text: root.query.length > 0
                  ? "No applications match \"" + root.query + "\""
                  : "No applications in " + root.selectedCategory
            color: Theme.textDim
            font.pixelSize: 14
        }
    }
}
