// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <QFileSystemWatcher>
#include <QMap>
#include <QObject>
#include <QPointF>
#include <QUrl>
#include <QVariantList>
#include <QtQmlIntegration/qqmlintegration.h>

namespace klde {

class DesktopItemsBackend : public QObject {
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("Owned by ShellServices")
    Q_PROPERTY(QString desktopPath READ desktopPath NOTIFY desktopEntriesChanged)
    Q_PROPERTY(QVariantList desktopEntries READ desktopEntries NOTIFY desktopEntriesChanged)
    Q_PROPERTY(QVariantList drawerEntries READ drawerEntries NOTIFY drawerEntriesChanged)
    Q_PROPERTY(QString drawerFolder READ drawerFolder WRITE setDrawerFolder NOTIFY drawerEntriesChanged)
    Q_PROPERTY(QString drawerFilter READ drawerFilter WRITE setDrawerFilter NOTIFY drawerEntriesChanged)
    Q_PROPERTY(QString currentDrawerPath READ currentDrawerPath NOTIFY drawerEntriesChanged)
    Q_PROPERTY(int desktopCount READ desktopCount NOTIFY desktopEntriesChanged)

  public:
    explicit DesktopItemsBackend(QObject *parent = nullptr);

    void configure(const QString &configDirectory);

    QString desktopPath() const { return m_desktopPath; }
    QVariantList desktopEntries() const { return m_desktopEntries; }
    QVariantList drawerEntries() const { return m_drawerEntries; }
    QString drawerFolder() const { return m_drawerFolder; }
    void setDrawerFolder(const QString &folderKey);
    QString drawerFilter() const { return m_drawerFilter; }
    void setDrawerFilter(const QString &filter);
    QString currentDrawerPath() const { return folderPathForKey(m_drawerFolder); }
    int desktopCount() const { return static_cast<int>(m_desktopEntries.size()); }

    Q_INVOKABLE void refresh();
    Q_INVOKABLE bool openItem(const QString &path) const;
    Q_INVOKABLE bool openFolderKey(const QString &folderKey = {}) const;
    Q_INVOKABLE QString createFolder(const QString &baseName = {}, const QString &inFolderKey = {});
    Q_INVOKABLE QString createTextFile(const QString &baseName = {}, const QString &inFolderKey = {});
    Q_INVOKABLE bool renameItem(const QString &path, const QString &newName);
    Q_INVOKABLE bool trashItem(const QString &path);
    Q_INVOKABLE bool acceptDroppedUrls(const QList<QUrl> &urls);
    Q_INVOKABLE void setItemPosition(const QString &fileName, qreal normX, qreal normY);
    Q_INVOKABLE void autoArrange();

  signals:
    void desktopEntriesChanged();
    void drawerEntriesChanged();

  private:
    QString resolveDesktopPath() const;
    QString folderPathForKey(const QString &key) const;
    void updateWatches();
    void rebuildDesktopEntries();
    void rebuildDrawerEntries();
    void loadPositions();
    void savePositions() const;
    QVariantMap describeEntry(const QString &filePath, int index) const;

    QFileSystemWatcher m_watcher;
    QString m_configDir;
    QString m_desktopPath;
    QString m_drawerFolder = QStringLiteral("desktop");
    QString m_drawerFilter;
    QMap<QString, QPointF> m_positions;
    QVariantList m_desktopEntries;
    QVariantList m_drawerEntries;
};

} // namespace klde
