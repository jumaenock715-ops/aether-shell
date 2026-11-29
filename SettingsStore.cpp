#include "SettingsStore.h"

SettingsStore::SettingsStore(QObject *parent) : QObject(parent) {}

bool SettingsStore::darkMode() const
{
    return m_settings.value("appearance/darkMode", true).toBool();
}

QString SettingsStore::accentColor() const
{
    return m_settings.value("appearance/accentColor", QStringLiteral("#6D4AFF")).toString();
}

bool SettingsStore::doNotDisturb() const
{
    return m_settings.value("notifications/doNotDisturb", false).toBool();
}

bool SettingsStore::notificationsEnabled() const
{
    return m_settings.value("notifications/enabled", true).toBool();
}

void SettingsStore::setDarkMode(bool value)
{
    if (darkMode() == value) return;
    m_settings.setValue("appearance/darkMode", value);
    m_settings.sync();
    emit darkModeChanged();
}

void SettingsStore::setAccentColor(const QString &value)
{
    if (accentColor() == value) return;
    m_settings.setValue("appearance/accentColor", value);
    m_settings.sync();
    emit accentColorChanged();
}

void SettingsStore::setDoNotDisturb(bool value)
{
    if (doNotDisturb() == value) return;
    m_settings.setValue("notifications/doNotDisturb", value);
    m_settings.sync();
    emit doNotDisturbChanged();
}

void SettingsStore::setNotificationsEnabled(bool value)
{
    if (notificationsEnabled() == value) return;
    m_settings.setValue("notifications/enabled", value);
    m_settings.sync();
    emit notificationsEnabledChanged();
}

QVariant SettingsStore::value(const QString &key, const QVariant &fallback) const
{
    return m_settings.value(key, fallback);
}

void SettingsStore::setValue(const QString &key, const QVariant &value)
{
    m_settings.setValue(key, value);
    m_settings.sync();
}

void SettingsStore::sync()
{
    m_settings.sync();
}
