#pragma once

#include <QObject>
#include "NetworkService.h"
#include "LinuxHardwareService.h"
#include "SoftwareManager.h"
#include "SettingsStore.h"
#include "NotificationService.h"

class SystemBridge final : public QObject
{
    Q_OBJECT
    Q_PROPERTY(NetworkService *network READ network CONSTANT)
    Q_PROPERTY(LinuxHardwareService *hardware READ hardware CONSTANT)
    Q_PROPERTY(SoftwareManager *software READ software CONSTANT)
    Q_PROPERTY(SettingsStore *preferences READ preferences CONSTANT)
    Q_PROPERTY(NotificationService *notifications READ notifications CONSTANT)

public:
    explicit SystemBridge(QObject *parent = nullptr);
    NetworkService *network() { return &m_network; }
    LinuxHardwareService *hardware() { return &m_hardware; }
    SoftwareManager *software() { return &m_software; }
    SettingsStore *preferences() { return &m_preferences; }
    NotificationService *notifications() { return &m_notifications; }

private:
    NetworkService m_network;
    LinuxHardwareService m_hardware;
    SoftwareManager m_software;
    SettingsStore m_preferences;
    NotificationService m_notifications;
};
