#pragma once

#include <QObject>
#include <QDBusConnection>
#include <QSet>
#include <QVariantMap>

class NotificationService final : public QObject
{
    Q_OBJECT
    Q_CLASSINFO("D-Bus Interface", "org.freedesktop.Notifications")
    Q_PROPERTY(bool available READ available CONSTANT)

public:
    explicit NotificationService(QObject *parent = nullptr);
    bool available() const { return m_available; }

public slots:
    QStringList GetCapabilities() const;
    void GetServerInformation(QString &name, QString &vendor,
                              QString &version, QString &specVersion) const;
    uint Notify(const QString &appName, uint replacesId, const QString &appIcon,
                const QString &summary, const QString &body,
                const QStringList &actions, const QVariantMap &hints,
                int expireTimeout);
    void CloseNotification(uint id);

signals:
    void notificationReceived(const QString &appName,
                              const QString &summary, const QString &body);
    void NotificationClosed(uint id, uint reason);
    void ActionInvoked(uint id, const QString &actionKey);

private:
    bool m_available = false;
    uint m_nextId = 1;
    QSet<uint> m_active;
};
