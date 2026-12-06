// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <QDBusConnection>
#include <QDBusContext>
#include <QDBusServiceWatcher>
#include <QHash>
#include <QImage>
#include <QQuickImageProvider>
#include <QTimer>
#include <QWindow>
#include <QtQml/qqmlregistration.h>

namespace klde {
class StatusNotifierWatcher;
class StatusNotifierHost : public QObject {
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("Provided by Shell.tray")
    Q_PROPERTY(QVariantList items READ items NOTIFY changed)
    Q_PROPERTY(bool available READ available NOTIFY changed)
    Q_PROPERTY(QVariantList menuItems READ menuItems NOTIFY menuChanged)
    Q_PROPERTY(bool menuOpen READ menuOpen NOTIFY menuChanged)
    Q_PROPERTY(bool menuBusy READ menuBusy NOTIFY menuChanged)
    Q_PROPERTY(bool menuCanGoBack READ menuCanGoBack NOTIFY menuChanged)
  public:
    explicit StatusNotifierHost(QObject *parent = nullptr);
    ~StatusNotifierHost() override;
    void start();
    bool available() const { return m_available; }
    QVariantList items() const;
    QVariantList menuItems() const { return m_menuItems; }
    bool menuOpen() const { return !m_menuItem.isEmpty(); }
    bool menuBusy() const { return m_menuBusy; }
    bool menuCanGoBack() const { return m_menuTrail.size() > 1; }
    QImage image(const QString &id) const;
    Q_INVOKABLE void activate(const QString &id, int x, int y, bool secondary = false);
    Q_INVOKABLE void requestActivation(const QString &id, QWindow *window, int x, int y,
                                       bool secondary = false);
    Q_INVOKABLE void contextMenu(const QString &id, int x, int y);
    Q_INVOKABLE bool openMenu(const QString &id);
    Q_INVOKABLE void menuBack();
    Q_INVOKABLE void menuAction(int id);
    Q_INVOKABLE void clearMenu();
    void registerItem(const QString &service, const QString &sender);
    QStringList registeredItems() const;
  signals:
    void changed();
    void menuChanged();
    void activationReady(const QString &id, int x, int y, bool secondary);
    void itemStatusChanged(const QString &applicationId);
    void requestRejected(const QString &message);
  private slots:
    void itemSignal(const QDBusMessage &message);
    void itemRegistered(const QString &id);
    void itemUnregistered(const QString &id);
    void menuSignal(const QDBusMessage &message);

  private:
    struct Item {
        QString id, service, path, owner, applicationId, title, status, menuPath;
        QImage icon;
        bool menu = false, pending = false, dirty = false;
        quint64 key = 0;
        int revision = 0;
    };
    void connectWatcher();
    void addItem(const QString &service, const QString &path, const QString &owner);
    void refreshItem(const QString &id);
    void removeItem(const QString &id);
    void invokeItem(const QString &id, const QVariantList &args, const QString &method);
    void loadMenu();
    QDBusConnection m_bus;
    QDBusServiceWatcher m_ownerWatcher;
    StatusNotifierWatcher *m_protocol = nullptr;
    QHash<QString, Item> m_items;
    QStringList m_order;
    QString m_hostService;
    int m_generation = 0;
    quint64 m_nextKey = 1;
    bool m_available = false, m_started = false, m_ownsWatcher = false;
    QString m_menuItem;
    QList<int> m_menuTrail;
    QVariantList m_menuItems;
    QTimer m_menuRefresh;
    int m_menuGeneration = 0;
    int m_activationGeneration = 0;
    bool m_menuBusy = false;
};
class TrayIconProvider final : public QQuickImageProvider {
  public:
    explicit TrayIconProvider(StatusNotifierHost *host)
        : QQuickImageProvider(QQuickImageProvider::Image), m_host(host) {}
    QImage requestImage(const QString &id, QSize *size, const QSize &requestedSize) override;

  private:
    StatusNotifierHost *m_host;
};

// Only this small protocol object is exported, never the host's internal API.
class StatusNotifierWatcher final : public QObject, protected QDBusContext {
    Q_OBJECT
    Q_CLASSINFO("D-Bus Interface", "org.kde.StatusNotifierWatcher")
    Q_PROPERTY(QStringList RegisteredStatusNotifierItems READ registeredItems)
    Q_PROPERTY(bool IsStatusNotifierHostRegistered READ hostRegistered)
    Q_PROPERTY(int ProtocolVersion READ protocolVersion)
  public:
    explicit StatusNotifierWatcher(StatusNotifierHost *host) : QObject(host), m_host(host) {}
    QStringList registeredItems() const { return m_host->registeredItems(); }
    bool hostRegistered() const { return true; }
    int protocolVersion() const { return 0; }
  public slots:
    Q_SCRIPTABLE void RegisterStatusNotifierItem(const QString &service);
    Q_SCRIPTABLE void RegisterStatusNotifierHost(const QString &service);
  signals:
    Q_SCRIPTABLE void StatusNotifierItemRegistered(const QString &service);
    Q_SCRIPTABLE void StatusNotifierItemUnregistered(const QString &service);
    Q_SCRIPTABLE void StatusNotifierHostRegistered();
    Q_SCRIPTABLE void StatusNotifierHostUnregistered();

  private:
    StatusNotifierHost *m_host;
};
} // namespace klde
