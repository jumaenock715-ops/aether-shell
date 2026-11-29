#pragma once

#include <QObject>
#include <QProcess>
#include <QVariantList>

class SoftwareManager final : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QVariantList packages READ packages NOTIFY packagesChanged)
    Q_PROPERTY(bool busy READ busy NOTIFY busyChanged)
    Q_PROPERTY(bool available READ available CONSTANT)
    Q_PROPERTY(QString status READ status NOTIFY statusChanged)
    Q_PROPERTY(QString backend READ backend CONSTANT)

public:
    explicit SoftwareManager(QObject *parent = nullptr);
    QVariantList packages() const { return m_packages; }
    bool busy() const { return m_busy; }
    bool available() const { return m_available; }
    QString status() const { return m_status; }
    QString backend() const { return m_backend; }

    Q_INVOKABLE void search(const QString &query);
    Q_INVOKABLE void install(const QString &packageName);
    Q_INVOKABLE void remove(const QString &packageName);

signals:
    void packagesChanged();
    void busyChanged();
    void statusChanged();

private:
    enum class Operation { None, Search, Installed, Install, Remove };
    void setBusy(bool value);
    void setStatus(const QString &value);
    void start(const QString &program, const QStringList &arguments, Operation operation);
    void finishSearch(const QString &output);
    void refreshSearchResults();
    bool validPackageName(const QString &name) const;

    QProcess *m_process = nullptr;
    QVariantList m_packages;
    QString m_query;
    QString m_status = QStringLiteral("Search packages to install or remove.");
    QString m_backend = QStringLiteral("APT / dpkg");
    Operation m_operation = Operation::None;
    bool m_busy = false;
    bool m_available = false;
};
