#pragma once
#include <QObject>
#include <QHash>
#include <QVariantList>
#include <QQuickImageProvider>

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
    QVariantList m_apps;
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
