#include "SystemBridge.h"

SystemBridge::SystemBridge(QObject *parent)
    : QObject(parent), m_network(this), m_hardware(this), m_software(this), m_preferences(this), m_notifications(this)
{
}
