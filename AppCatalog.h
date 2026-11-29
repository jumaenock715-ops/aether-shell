#pragma once
#include <QObject>
#include <QHash>
#include <QVariantList>
#include <QQuickImageProvider>
#include <QFileSystemWatcher>
#include <QTimer>

// Discovers and launches applications described by XDG desktop-entry files.
class AppCatalog : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QVariantList apps READ apps NOTIFY appsChanged)

public:
    explicit AppCatalog(QObject *parent = nullptr);

    QVariantList apps() const { return m_apps; }

    Q_INVOKABLE void reload();
    Q_INVOKABLE bool launch(const QString &desktopId);

signals:
    void appsChanged();

private:
    void scheduleReload();
    void updateWatches(const QStringList &directories, const QStringList &files);

    QVariantList m_apps;
    QFileSystemWatcher *m_watcher = nullptr;
    QTimer *m_reloadDebounce = nullptr;
    QTimer *m_periodicRefresh = nullptr;
    QHash<QString, QString> m_exec;
    QHash<QString, QString> m_desktopFiles;
    QHash<QString, QString> m_names;
    QHash<QString, QString> m_icons;
    QHash<QString, QString> m_categories;
    QHash<QString, QString> m_workingDirectories;
    QHash<QString, bool> m_terminal;
    QHash<QString, bool> m_dbusActivatable;
};

// Serves icons by theme name or absolute path: image://aethericon/<name>
class IconProvider : public QQuickImageProvider
{
public:
    IconProvider() : QQuickImageProvider(QQuickImageProvider::Pixmap) {}
    QPixmap requestPixmap(const QString &id, QSize *size, const QSize &requestedSize) override;
};
