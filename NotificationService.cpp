#include "NotificationService.h"

NotificationService::NotificationService(QObject *parent) : QObject(parent)
{
    const QDBusConnection bus = QDBusConnection::sessionBus();
    if (!bus.isConnected()) return;
    if (!bus.registerService(QStringLiteral("org.freedesktop.Notifications"))) return;
    m_available = bus.registerObject(
        QStringLiteral("/org/freedesktop/Notifications"), this,
        QDBusConnection::ExportAllSlots | QDBusConnection::ExportAllSignals);
    if (!m_available)
        bus.unregisterService(QStringLiteral("org.freedesktop.Notifications"));
}

QStringList NotificationService::GetCapabilities() const
{
    return {QStringLiteral("body"), QStringLiteral("body-markup"),
            QStringLiteral("persistence")};
}

void NotificationService::GetServerInformation(QString &name, QString &vendor,
                                               QString &version, QString &specVersion) const
{
    name = QStringLiteral("Aether Shell");
    vendor = QStringLiteral("Aether Project");
    version = QStringLiteral("0.1");
    specVersion = QStringLiteral("1.2");
}

uint NotificationService::Notify(const QString &appName, uint replacesId,
                                 const QString &appIcon, const QString &summary,
                                 const QString &body, const QStringList &actions,
                                 const QVariantMap &hints, int expireTimeout)
{
    Q_UNUSED(appIcon)
    Q_UNUSED(actions)
    Q_UNUSED(hints)
    Q_UNUSED(expireTimeout)

    uint id = replacesId;
    if (id == 0 || !m_active.contains(id)) {
        id = m_nextId++;
        if (m_nextId == 0) m_nextId = 1;
    }
    m_active.insert(id);
    emit notificationReceived(appName, summary, body);
    return id;
}

void NotificationService::CloseNotification(uint id)
{
    if (!m_active.remove(id)) return;
    emit NotificationClosed(id, 3); // Closed by call.
}
