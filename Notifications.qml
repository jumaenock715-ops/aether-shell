pragma Singleton
import QtQuick

QtObject {
    id: root
    property ListModel items: ListModel {}
    readonly property int count: items.count
    signal pushed(string title, string body)

    function persist() {
        var history = []
        for (var i = 0; i < items.count; ++i) {
            var item = items.get(i)
            history.push({ title: item.title, body: item.body, time: item.time })
        }
        SystemBridge.preferences.setValue("notifications/history", history)
    }

    function push(title, body) {
        if (!SystemBridge.preferences.notificationsEnabled) return
        items.insert(0, { title: title, body: body,
                          time: Qt.formatTime(new Date(), "hh:mm") })
        while (items.count > 100) items.remove(items.count - 1)
        persist()
        pushed(title, body)
    }
    function clear() {
        items.clear()
        persist()
    }

    Component.onCompleted: {
        var saved = SystemBridge.preferences.value("notifications/history", [])
        for (var i = 0; i < saved.length && i < 100; ++i)
            items.append(saved[i])
    }
}
