#pragma once

#include <QObject>
#include <QSettings>
#include <QVariant>

class SettingsStore final : public QObject
{
    Q_OBJECT
    Q_PROPERTY(bool darkMode READ darkMode WRITE setDarkMode NOTIFY darkModeChanged)
    Q_PROPERTY(QString accentColor READ accentColor WRITE setAccentColor NOTIFY accentColorChanged)
    Q_PROPERTY(bool doNotDisturb READ doNotDisturb WRITE setDoNotDisturb NOTIFY doNotDisturbChanged)
    Q_PROPERTY(bool notificationsEnabled READ notificationsEnabled WRITE setNotificationsEnabled NOTIFY notificationsEnabledChanged)

public:
    explicit SettingsStore(QObject *parent = nullptr);
    bool darkMode() const;
    QString accentColor() const;
    bool doNotDisturb() const;
    bool notificationsEnabled() const;

    void setDarkMode(bool value);
    void setAccentColor(const QString &value);
    void setDoNotDisturb(bool value);
    void setNotificationsEnabled(bool value);

    Q_INVOKABLE QVariant value(const QString &key, const QVariant &fallback = {}) const;
    Q_INVOKABLE void setValue(const QString &key, const QVariant &value);
    Q_INVOKABLE void sync();

signals:
    void darkModeChanged();
    void accentColorChanged();
    void doNotDisturbChanged();
    void notificationsEnabledChanged();

private:
    QSettings m_settings;
};
