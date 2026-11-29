#include "SoftwareManager.h"

#include <QRegularExpression>
#include <QStandardPaths>
#include <QSet>

SoftwareManager::SoftwareManager(QObject *parent) : QObject(parent),
    m_process(new QProcess(this))
{
    m_available = !QStandardPaths::findExecutable("apt-cache").isEmpty()
        && !QStandardPaths::findExecutable("dpkg-query").isEmpty()
        && !QStandardPaths::findExecutable("pkexec").isEmpty();
    connect(m_process, &QProcess::finished, this,
            [this](int exitCode, QProcess::ExitStatus exitStatus) {
        const QString output = QString::fromLocal8Bit(m_process->readAllStandardOutput());
        const QString error = QString::fromLocal8Bit(m_process->readAllStandardError()).trimmed();
        const Operation completed = m_operation;
        m_operation = Operation::None;

        if (completed == Operation::Search) {
            if (exitStatus != QProcess::NormalExit || exitCode != 0) {
                setStatus(error.isEmpty() ? QStringLiteral("Package search failed.") : error);
                setBusy(false);
                return;
            }
            finishSearch(output);
            const QString dpkg = QStandardPaths::findExecutable("dpkg-query");
            start(dpkg, {"-W", "-f=${binary:Package}\t${db:Status-Status}\n"},
                  Operation::Installed);
            return;
        }

        if (completed == Operation::Installed) {
            QSet<QString> installed;
            const QStringList lines = output.split('\n', Qt::SkipEmptyParts);
            for (const QString &line : lines) {
                const QStringList fields = line.split('\t');
                if (fields.size() == 2 && fields.at(1).trimmed() == "installed")
                    installed.insert(fields.at(0).trimmed().section(QLatin1Char(58), 0, 0));
            }
            for (int i = 0; i < m_packages.size(); ++i) {
                QVariantMap item = m_packages.at(i).toMap();
                item["installed"] = installed.contains(item.value("name").toString());
                m_packages[i] = item;
            }
            emit packagesChanged();
            setStatus(QStringLiteral("%1 package results").arg(m_packages.size()));
            setBusy(false);
            return;
        }

        if (completed == Operation::Install || completed == Operation::Remove) {
            if (exitStatus == QProcess::NormalExit && exitCode == 0) {
                setStatus(completed == Operation::Install
                    ? QStringLiteral("Installation completed.")
                    : QStringLiteral("Removal completed."));
                setBusy(false);
                refreshSearchResults();
            } else {
                setStatus(error.isEmpty()
                    ? QStringLiteral("Package operation failed or was cancelled.")
                    : error);
                setBusy(false);
            }
            return;
        }

        setBusy(false);
    });

    connect(m_process, &QProcess::errorOccurred, this, [this](QProcess::ProcessError) {
        if (m_process->state() == QProcess::NotRunning) {
            setStatus(QStringLiteral("Could not start package manager process."));
            m_operation = Operation::None;
            setBusy(false);
        }
    });
    if (!m_available)
        setStatus(QStringLiteral("APT package tools or PolicyKit (pkexec) are unavailable."));
}

void SoftwareManager::setBusy(bool value)
{
    if (m_busy == value) return;
    m_busy = value;
    emit busyChanged();
}

void SoftwareManager::setStatus(const QString &value)
{
    if (m_status == value) return;
    m_status = value;
    emit statusChanged();
}

bool SoftwareManager::validPackageName(const QString &name) const
{
    static const QRegularExpression valid(
        QStringLiteral("^[A-Za-z0-9][A-Za-z0-9+.-]*(:[a-z0-9]+)?$"));
    return valid.match(name).hasMatch();
}

void SoftwareManager::start(const QString &program, const QStringList &arguments,
                            Operation operation)
{
    if (m_process->state() != QProcess::NotRunning) return;
    m_operation = operation;
    setBusy(true);
    m_process->start(program, arguments);
}

void SoftwareManager::search(const QString &query)
{
    if (!m_available || m_busy) return;
    m_query = query.trimmed();
    m_packages.clear();
    emit packagesChanged();
    if (m_query.isEmpty()) {
        setStatus(QStringLiteral("Enter an application or package name."));
        return;
    }
    const QString aptCache = QStandardPaths::findExecutable("apt-cache");
    start(aptCache, {"search", "--names-only", m_query}, Operation::Search);
}

void SoftwareManager::finishSearch(const QString &output)
{
    m_packages.clear();
    const QStringList lines = output.split('\n', Qt::SkipEmptyParts);
    for (const QString &line : lines) {
        const int separator = line.indexOf(" - ");
        if (separator <= 0) continue;
        const QString name = line.left(separator).trimmed();
        if (!validPackageName(name)) continue;
        QVariantMap item;
        item["name"] = name;
        item["description"] = line.mid(separator + 3).trimmed();
        item["installed"] = false;
        m_packages.append(item);
        if (m_packages.size() >= 100) break;
    }
    emit packagesChanged();
}

void SoftwareManager::refreshSearchResults()
{
    const QString query = m_query;
    // Re-run after apt/dpkg has finished so the installed state is authoritative.
    search(query);
}

void SoftwareManager::install(const QString &packageName)
{
    if (!m_available || m_busy || !validPackageName(packageName)) return;
    const QString pkexec = QStandardPaths::findExecutable("pkexec");
    const QString aptGet = QStandardPaths::findExecutable("apt-get");
    if (aptGet.isEmpty()) {
        setStatus(QStringLiteral("apt-get is not installed."));
        return;
    }
    setStatus(QStringLiteral("Requesting administrator approval to install %1…").arg(packageName));
    start(pkexec, {aptGet, "-y", "install", "--", packageName}, Operation::Install);
}

void SoftwareManager::remove(const QString &packageName)
{
    if (!m_available || m_busy || !validPackageName(packageName)) return;
    const QString pkexec = QStandardPaths::findExecutable("pkexec");
    const QString aptGet = QStandardPaths::findExecutable("apt-get");
    if (aptGet.isEmpty()) {
        setStatus(QStringLiteral("apt-get is not installed."));
        return;
    }
    setStatus(QStringLiteral("Requesting administrator approval to remove %1…").arg(packageName));
    start(pkexec, {aptGet, "-y", "remove", "--", packageName}, Operation::Remove);
}
