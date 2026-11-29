#include "AppCatalog.h"

#include <QColor>
#include <QDir>
#include <QDirIterator>
#include <QFile>
#include <QFileInfo>
#include <QTimer>
#include <QIcon>
#include <QLocale>
#include <QProcess>
#include <QRegularExpression>
#include <QSet>
#include <QStandardPaths>
#include <QTextStream>
#include <algorithm>

AppCatalog::AppCatalog(QObject *parent) : QObject(parent),
    m_watcher(new QFileSystemWatcher(this)),
    m_reloadDebounce(new QTimer(this)),
    m_periodicRefresh(new QTimer(this))
{
    m_reloadDebounce->setSingleShot(true);
    m_reloadDebounce->setInterval(500);
    m_periodicRefresh->setInterval(30000);

    connect(m_watcher, &QFileSystemWatcher::directoryChanged,
            this, &AppCatalog::scheduleReload);
    connect(m_watcher, &QFileSystemWatcher::fileChanged,
            this, &AppCatalog::scheduleReload);
    connect(m_reloadDebounce, &QTimer::timeout, this, &AppCatalog::reload);
    connect(m_periodicRefresh, &QTimer::timeout, this, &AppCatalog::reload);

    reload();
    m_periodicRefresh->start();
}

void AppCatalog::scheduleReload()
{
    // Package managers often generate several filesystem events per install.
    // Debouncing turns that burst into one catalogue refresh.
    m_reloadDebounce->start();
}

void AppCatalog::updateWatches(const QStringList &directories, const QStringList &files)
{
    const QStringList oldDirectories = m_watcher->directories();
    const QStringList oldFiles = m_watcher->files();
    if (!oldDirectories.isEmpty()) m_watcher->removePaths(oldDirectories);
    if (!oldFiles.isEmpty()) m_watcher->removePaths(oldFiles);

    // Rebuild watches after each scan: package managers may replace desktop
    // files atomically, remove watched files, or create new nested app folders.
    if (!directories.isEmpty()) m_watcher->addPaths(directories);
    if (!files.isEmpty()) m_watcher->addPaths(files);
}

namespace {
QString desktopValue(const QHash<QString, QString> &values, const QString &key)
{
    const QString locale = QLocale::system().name();
    const QString language = locale.section('_', 0, 0);
    const QString localized = values.value(key + '[' + locale + ']');
    if (!localized.isEmpty()) return localized;
    const QString languageOnly = values.value(key + '[' + language + ']');
    return languageOnly.isEmpty() ? values.value(key) : languageOnly;
}

QStringList desktopList(const QString &value)
{
    QStringList result = value.split(';', Qt::SkipEmptyParts);
    for (QString &item : result) item = item.trimmed();
    return result;
}

bool desktopEntryVisible(const QHash<QString, QString> &values)
{
    if (values.value("NoDisplay") == "true" || values.value("Hidden") == "true")
        return false;

    const QStringList currentDesktops =
        qEnvironmentVariable("XDG_CURRENT_DESKTOP").split(':', Qt::SkipEmptyParts);
    const QStringList onlyShowIn = desktopList(values.value("OnlyShowIn"));
    const QStringList notShowIn = desktopList(values.value("NotShowIn"));

    if (!onlyShowIn.isEmpty()) {
        bool matches = false;
        for (const QString &desktop : currentDesktops)
            if (onlyShowIn.contains(desktop)) { matches = true; break; }
        if (!matches) return false;
    }
    for (const QString &desktop : currentDesktops)
        if (notShowIn.contains(desktop)) return false;
    return true;
}

QStringList expandExec(const QString &exec, const QString &name,
                       const QString &icon, const QString &desktopFile)
{
    QStringList source = QProcess::splitCommand(exec);
    QStringList result;
    for (QString argument : source) {
        if (argument == "%i") {
            if (!icon.isEmpty()) result << "--icon" << icon;
            continue;
        }
        argument.replace("%%", "\x01");
        argument.replace("%c", name);
        argument.replace("%k", desktopFile);
        // File/URL arguments are supplied by a file manager, not by the launcher.
        argument.remove(QRegularExpression("%[fFuUdDnNickvm]"));
        argument.replace("\x01", "%");
        if (!argument.isEmpty()) result.append(argument);
    }
    return result;
}

QString applicationCategory(const QStringList &categories)
{
    // Prefer specific menu categories over broad XDG umbrella categories.
    static const QStringList priority = {
        "Development", "Education", "Game", "Graphics", "Network",
        "Office", "AudioVideo", "Science", "Settings", "System",
        "Utility"
    };
    for (const QString &category : priority)
        if (categories.contains(category)) {
            if (category == "Game") return "Games";
            if (category == "Network") return "Internet";
            if (category == "AudioVideo") return "Multimedia";
            if (category == "Utility") return "Accessories";
            return category;
        }
    return "Other";
}

bool executableAvailable(const QString &command)
{
    if (command.isEmpty()) return true;
    const QFileInfo info(command);
    if (info.isAbsolute() || command.contains('/'))
        return info.exists() && info.isExecutable();
    return !QStandardPaths::findExecutable(command).isEmpty();
}
}

void AppCatalog::reload()
{
    QSet<QString> seen;
    QSet<QString> watchedDirectories;
    QStringList watchedFiles;
    QVector<QVariantMap> found;

    m_exec.clear();
    m_desktopFiles.clear();
    m_names.clear();
    m_icons.clear();
    m_categories.clear();
    m_workingDirectories.clear();
    m_terminal.clear();
    m_dbusActivatable.clear();

    // QStandardPaths returns application roots in precedence order. Desktop IDs
    // are relative paths with '/' replaced by '-', not merely file basenames.
    const QStringList roots = QStandardPaths::standardLocations(QStandardPaths::ApplicationsLocation);
    for (const QString &rootPath : roots) {
        const QDir root(rootPath);
        if (!root.exists()) continue;
        watchedDirectories.insert(root.absolutePath());

        QDirIterator directoryIt(rootPath, QDir::Dirs | QDir::NoDotAndDotDot | QDir::NoSymLinks,
                                 QDirIterator::Subdirectories);
        while (directoryIt.hasNext())
            watchedDirectories.insert(QFileInfo(directoryIt.next()).absoluteFilePath());

        QDirIterator it(rootPath, {"*.desktop"},
                        QDir::Files | QDir::Readable | QDir::NoSymLinks,
                        QDirIterator::Subdirectories);
        while (it.hasNext()) {
            const QString filePath = it.next();
            watchedFiles.append(QFileInfo(filePath).absoluteFilePath());
            QString relative = root.relativeFilePath(filePath);
            relative.replace('/', '-');
            const QString desktopId = relative;
            if (seen.contains(desktopId)) continue;
            seen.insert(desktopId); // Hidden entries also mask lower-priority copies.

            QFile file(filePath);
            if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) continue;

            QTextStream stream(&file);
            QHash<QString, QString> values;
            bool inDesktopEntry = false;
            while (!stream.atEnd()) {
                const QString line = stream.readLine().trimmed();
                if (line.startsWith('[')) {
                    inDesktopEntry = (line == "[Desktop Entry]");
                    continue;
                }
                if (!inDesktopEntry || line.isEmpty() || line.startsWith('#')) continue;
                const int equals = line.indexOf('=');
                if (equals <= 0) continue;
                values.insert(line.left(equals).trimmed(), line.mid(equals + 1).trimmed());
            }

            if (values.value("Type") != "Application" || !desktopEntryVisible(values))
                continue;

            const QString name = desktopValue(values, "Name");
            const QString exec = values.value("Exec");
            const QString icon = values.value("Icon");
            if (name.isEmpty() || (exec.isEmpty() && values.value("DBusActivatable") != "true"))
                continue;
            if (!executableAvailable(values.value("TryExec"))) continue;

            QVariantMap entry;
            entry["appId"] = desktopId;
            entry["desktopId"] = desktopId;
            entry["name"] = name;
            const QStringList categories = desktopList(values.value("Categories"));
            const QString category = applicationCategory(categories);
            entry["icon"] = icon;
            entry["categories"] = categories;
            entry["category"] = category;
            entry["kind"] = "system";
            entry["tint"] = QColor::fromHsl(qHash(name) % 360, 150, 120).name();
            found.append(entry);

            m_exec.insert(desktopId, exec);
            m_desktopFiles.insert(desktopId, filePath);
            m_names.insert(desktopId, name);
            m_icons.insert(desktopId, icon);
            m_categories.insert(desktopId, category);
            m_workingDirectories.insert(desktopId, values.value("Path"));
            m_terminal.insert(desktopId, values.value("Terminal") == "true");
            m_dbusActivatable.insert(desktopId, values.value("DBusActivatable") == "true");
        }
    }

    std::sort(found.begin(), found.end(), [](const QVariantMap &a, const QVariantMap &b) {
        return a["name"].toString().compare(b["name"].toString(), Qt::CaseInsensitive) < 0;
    });

    updateWatches(watchedDirectories.values(), watchedFiles);

    QVariantList updatedApps;
    for (const QVariantMap &entry : std::as_const(found)) updatedApps.append(entry);
    if (updatedApps != m_apps) {
        m_apps = updatedApps;
        emit appsChanged();
    }
}

bool AppCatalog::launch(const QString &desktopId)
{
    if (!m_desktopFiles.contains(desktopId)) return false;

    const QString desktopFile = m_desktopFiles.value(desktopId);
    const QString workingDirectory = m_workingDirectories.value(desktopId);

    // Use GIO for D-Bus-activatable desktop entries when available. If GIO
    // is absent, fall back to Exec so the launcher remains usable on lean systems.
    if (m_dbusActivatable.value(desktopId)) {
        const QString gio = QStandardPaths::findExecutable("gio");
        if (!gio.isEmpty())
            return QProcess::startDetached(gio, {"launch", desktopFile}, workingDirectory);
    }

    QStringList arguments = expandExec(m_exec.value(desktopId),
                                      m_names.value(desktopId),
                                      m_icons.value(desktopId), desktopFile);
    if (arguments.isEmpty()) return false;
    const QString program = arguments.takeFirst();

    if (m_terminal.value(desktopId)) {
        const QStringList terminals = {
            "x-terminal-emulator", "konsole", "gnome-terminal", "xfce4-terminal", "xterm"
        };
        for (const QString &terminal : terminals) {
            const QString executable = QStandardPaths::findExecutable(terminal);
            if (executable.isEmpty()) continue;
            QStringList terminalArgs;
            if (terminal == "gnome-terminal") terminalArgs << "--";
            else if (terminal == "xfce4-terminal") terminalArgs << "--execute";
            else terminalArgs << "-e";
            terminalArgs << program;
            terminalArgs.append(arguments);
            return QProcess::startDetached(executable, terminalArgs, workingDirectory);
        }
        return false;
    }

    return QProcess::startDetached(program, arguments, workingDirectory);
}

QPixmap IconProvider::requestPixmap(const QString &id, QSize *size, const QSize &requestedSize)
{
    const int side = requestedSize.isValid() && requestedSize.width() > 0
        ? requestedSize.width() : 128;
    const QIcon icon = id.startsWith('/') ? QIcon(id) : QIcon::fromTheme(id);
    if (icon.isNull()) return QPixmap();
    const QPixmap pixmap = icon.pixmap(QSize(side, side));
    if (size) *size = pixmap.size();
    return pixmap;
}
