// SPDX-License-Identifier: GPL-3.0-or-later
#include "ShellServices.h"
#include "fake-input-client-protocol.h"
#include "platform/wayland/NativeBlurRegion.h"
#include <QDBusConnection>
#include <QDBusConnectionInterface>
#include <QDBusInterface>
#include <QDBusReply>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QImage>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLinearGradient>
#include <QPainter>
#include <QPolygon>
#include <QProcess>
#include <QQmlApplicationEngine>
#include <QQuickItem>
#include <QQuickWindow>
#include <QRegularExpression>
#include <QSGRendererInterface>
#include <QScopeGuard>
#include <QScreen>
#include <QSignalSpy>
#include <QStandardPaths>
#include <QtQml/QQmlExtensionPlugin>
#include <QtTest>
#include <algorithm>
#include <csignal>
#include <linux/input-event-codes.h>
#include <memory>
#include <wayland-client.h>

Q_IMPORT_QML_PLUGIN(KldeShellPlugin)
Q_IMPORT_QML_PLUGIN(KldeBackendsPlugin)

namespace {
class Input final {
  public:
    Input() {
        m_display = wl_display_connect(nullptr);
        if (!m_display)
            return;
        m_registry = wl_display_get_registry(m_display);
        static const wl_registry_listener listener{global, removed};
        wl_registry_add_listener(m_registry, &listener, this);
        wl_display_roundtrip(m_display);
        if (m_input) {
            org_kde_kwin_fake_input_authenticate(m_input, "owoDE cloud native test",
                                                 "Isolated test compositor only");
            wl_display_roundtrip(m_display);
        }
    }
    ~Input() {
        if (m_input)
            wl_proxy_destroy(reinterpret_cast<wl_proxy *>(m_input));
        if (m_registry)
            wl_registry_destroy(m_registry);
        if (m_display)
            wl_display_disconnect(m_display);
    }
    bool valid() const { return m_input != nullptr; }
    void move(QPoint point) {
        org_kde_kwin_fake_input_pointer_motion_absolute(m_input, wl_fixed_from_int(point.x()),
                                                        wl_fixed_from_int(point.y()));
        sync();
    }
    void button(bool pressed, uint32_t code = BTN_LEFT) {
        org_kde_kwin_fake_input_button(m_input, code,
                                       pressed ? WL_POINTER_BUTTON_STATE_PRESSED
                                               : WL_POINTER_BUTTON_STATE_RELEASED);
        sync();
    }
    void click(QPoint point, uint32_t code = BTN_LEFT) {
        move(point);
        button(true, code);
        button(false, code);
    }
    void key(uint32_t code, bool pressed) {
        org_kde_kwin_fake_input_keyboard_key(m_input, code,
                                             pressed ? WL_KEYBOARD_KEY_STATE_PRESSED
                                                     : WL_KEYBOARD_KEY_STATE_RELEASED);
        sync();
    }
    void key(uint32_t code) {
        key(code, true);
        key(code, false);
    }

  private:
    static void global(void *data, wl_registry *registry, uint32_t name, const char *interface,
                       uint32_t version) {
        auto *self = static_cast<Input *>(data);
        if (QByteArray(interface) == org_kde_kwin_fake_input_interface.name && version >= 4)
            self->m_input = static_cast<org_kde_kwin_fake_input *>(wl_registry_bind(
                registry, name, &org_kde_kwin_fake_input_interface, std::min(version, 6U)));
    }
    static void removed(void *, wl_registry *, uint32_t) {}
    void sync() { wl_display_roundtrip(m_display); }
    wl_display *m_display = nullptr;
    wl_registry *m_registry = nullptr;
    org_kde_kwin_fake_input *m_input = nullptr;
};

QQuickItem *findItem(QQuickItem *root, const QString &name) {
    if (root->objectName() == name)
        return root;
    for (auto *child : root->childItems())
        if (auto *match = findItem(child, name))
            return match;
    return nullptr;
}
QQuickItem *findApplicationItem(QQuickItem *root, const QString &id) {
    if (root->property("appId").toString() == id)
        return root;
    for (auto *child : root->childItems())
        if (auto *match = findApplicationItem(child, id))
            return match;
    return nullptr;
}
QQuickWindow *findWindow(const QString &name) {
    for (auto *window : QGuiApplication::allWindows())
        if (window->objectName() == name)
            return qobject_cast<QQuickWindow *>(window);
    return nullptr;
}
QJsonObject readObject(const QString &path) {
    QFile file(path);
    return file.open(QIODevice::ReadOnly) ? QJsonDocument::fromJson(file.readAll()).object()
                                          : QJsonObject();
}
} // namespace

class NativeSessionTest final : public QObject {
    Q_OBJECT
    Q_CLASSINFO("D-Bus Interface", "org.owode.NativeAudit")
  public slots:
    void report(const QString &json) {
        m_windows = QJsonDocument::fromJson(json.toUtf8()).array();
        m_received = true;
    }

  private:
    std::unique_ptr<Input> m_input;
    bool snapshot(const QString &action = {}, const QString &windowId = {}) {
        m_received = false;
        const auto name = QStringLiteral("owode-native-audit-%1").arg(++m_script);
        const auto path = m_output + "/" + name + ".js";
        QFile file(path);
        if (!file.open(QIODevice::WriteOnly))
            return false;
        const auto script =
            QStringLiteral(R"JS(
const windows = workspace.windowList();
const target = %2[0];
const client = target ? windows.find(w => String(w.internalId) === target)
    : windows.find(w => w.caption === 'owoDE native CI application');
const action = '%1';
if (client && action === 'maximize') client.setMaximize(true, true);
if (client && action === 'restore') client.setMaximize(false, false);
if (client && action === 'place') {
    client.setMaximize(false, false);
    client.frameGeometry = {x: 500, y: -60, width: 480, height: 420};
}
if (client && action === 'close') client.closeWindow();
if (client && action === 'minimize') client.minimized = true;
if (client && action === 'all-workspaces') client.desktops = [];
if (action === 'close-all') windows.filter(w => w.caption === 'owoDE native CI application').forEach(w => w.closeWindow());
callDBus('org.owode.NativeAudit', '/Audit', 'org.owode.NativeAudit', 'report', JSON.stringify(windows.map(w => ({
    caption: w.caption, resourceClass: w.resourceClass, desktop: w.desktopWindow, dock: w.dock,
    id: String(w.internalId), minimized: w.minimized, maximizeMode: Number(w.maximizeMode),
    normal: w.normalWindow, active: w.active,
    geometry: {x: w.frameGeometry.x, y: w.frameGeometry.y, width: w.frameGeometry.width, height: w.frameGeometry.height}
}))));
)JS")
                .arg(action,
                     QString::fromUtf8(
                         QJsonDocument(QJsonArray{windowId}).toJson(QJsonDocument::Compact)));
        file.write(script.toUtf8());
        file.close();
        QDBusInterface scripting("org.kde.KWin", "/Scripting", "org.kde.kwin.Scripting");
        const QDBusReply<int> loaded = scripting.call("loadScript", path, name);
        if (!loaded.isValid() || loaded.value() < 0)
            return false;
        QDBusInterface runner("org.kde.KWin", "/Scripting/Script" + QString::number(loaded.value()),
                              "org.kde.kwin.Script");
        const auto reply = runner.call("run");
        if (reply.type() == QDBusMessage::ErrorMessage)
            return false;
        QElapsedTimer timer;
        timer.start();
        while (!m_received && timer.elapsed() < 3000)
            QTest::qWait(10);
        scripting.call("unloadScript", name);
        if (m_received) {
            QFile audit(m_output + "/snapshot-" + QString::number(m_script) + ".json");
            if (audit.open(QIODevice::WriteOnly))
                audit.write(QJsonDocument(m_windows).toJson());
        }
        return m_received;
    }
    QJsonObject client() const {
        for (const auto &entry : m_windows)
            if (entry.toObject().value("caption") == "owoDE native CI application")
                return entry.toObject();
        return {};
    }
    bool capture(const QString &name) const {
        return QProcess::execute(QCoreApplication::applicationDirPath() + "/owode-native-capture",
                                 {m_output + "/" + name + ".png"}) == 0;
    }
    QString m_output;
    QJsonArray m_windows;
    int m_script = 0;
    bool m_received = false;

  private slots:
    void initTestCase() {
        m_output = qEnvironmentVariable("OWODE_NATIVE_EVIDENCE");
        QVERIFY(qEnvironmentVariable("OWODE_NATIVE_TEST_ISOLATED") == "1");
        QVERIFY(qEnvironmentVariable("WAYLAND_DISPLAY") == "owode-ci");
        QVERIFY(qEnvironmentVariable("XDG_RUNTIME_DIR")
                    .startsWith(QDir::tempPath() + "/owode-native-ci-"));
        // One persistent virtual seat device for the run. Recreating it between
        // functional cases also hotplugs the seat and races pointer focus;
        // hotplug behavior belongs in a separate, explicit acceptance case.
        m_input = std::make_unique<Input>();
        QVERIFY(m_input->valid());
    }
    void cleanupTestCase() { m_input.reset(); }
    void launcherMovesSelectionWithNativeArrowKeys() {
        QQmlApplicationEngine engine;
        engine.setInitialProperties(
            {{"nativeSurfaceMode", true}, {"initialLocale", "en"}, {"initialView", "launcher"}});
        engine.loadFromModule("KLDE.Shell", "Main");
        QCOMPARE(engine.rootObjects().size(), 1);
        auto *launcher = engine.rootObjects().first()->findChild<QObject *>("launcher");
        auto *popup = findWindow("nativePopupSurface");
        QVERIFY(launcher && popup);
        QTRY_VERIFY(popup->isExposed() && launcher->property("opened").toBool());
        auto *search = findItem(popup->contentItem(), "launcherSearch");
        QVERIFY(search);
        QTRY_VERIFY(search->hasActiveFocus());

        auto *services = engine.singletonInstance<klde::ShellServices *>("KLDE.Backends", "Shell");
        QVERIFY(services);
        m_input->key(KEY_E);
        QTRY_COMPARE(services->search()->query(), QString("e"));
        m_input->key(KEY_RIGHT);
        QTRY_COMPARE(launcher->property("currentIndex").toInt(), 1);
        m_input->key(KEY_LEFT);
        QTRY_COMPARE(launcher->property("currentIndex").toInt(), 0);
        m_input->key(KEY_DOWN);
        QTRY_COMPARE(launcher->property("currentIndex").toInt(),
                     launcher->property("gridColumns").toInt());
        m_input->key(KEY_UP);
        QTRY_COMPARE(launcher->property("currentIndex").toInt(), 0);
        QVERIFY(search->hasActiveFocus());
    }
    void composedDepthClockIsVisibleOnNativeWallpaper() {
        QQmlApplicationEngine engine;
        engine.setInitialProperties({{"nativeSurfaceMode", true}, {"initialLocale", "en"}});
        engine.loadFromModule("KLDE.Shell", "Main");
        QCOMPARE(engine.rootObjects().size(), 1);
        auto *services = engine.singletonInstance<klde::ShellServices *>("KLDE.Backends", "Shell");
        auto *wallpaper = findWindow("nativeWallpaperSurface");
        QVERIFY(services && wallpaper);
        QTRY_VERIFY(wallpaper->isExposed());
        auto *settings = services->settings();
        QVERIFY(settings->setValue("lockscreen.clockLayout", QStringLiteral("free")));
        const auto parts = QStringLiteral("[[275,280,85],[386,300,95],[483,287,80],"
                                          "[577,260,100],[690,245,105],"
                                          "[250,130,100],[359,132,120],[479,136,100],[590,138,110]]");
        QVERIFY(settings->setValue("lockscreen.clockParts", parts));
        const auto cutoutPath = m_output + "/fixture-depth-foreground.png";
        QImage cutout(1600, 1000, QImage::Format_ARGB32_Premultiplied);
        cutout.fill(Qt::transparent);
        QPainter painter(&cutout);
        painter.setPen(Qt::NoPen);
        painter.setBrush(QColor("#849dc4"));
        painter.drawPolygon(QPolygon({QPoint(160, 1000), QPoint(990, 240), QPoint(1440, 1000)}));
        painter.end();
        QVERIFY(cutout.save(cutoutPath));
        services->wallpaperEffects()->importDepthLayer(true, QUrl::fromLocalFile(cutoutPath));
        auto *scene = findItem(wallpaper->contentItem(), "lockLandscapeBackground");
        QVERIFY(scene);
        QTRY_VERIFY(scene->parentItem()->property("depthActive").toBool());
        auto *digit = findItem(scene->parentItem(), "clockPart-0");
        auto *date = findItem(scene->parentItem(), "clockPart-8");
        QVERIFY(digit && date && digit->isVisible() && date->isVisible());
        QVERIFY(qAbs(digit->x() + digit->width() / 2 - wallpaper->width() * 0.275) < 3);
        QVERIFY(qAbs(date->x() + date->width() / 2 - wallpaper->width() * 0.590) < 3);
        auto *ambient = findItem(wallpaper->contentItem(), "nativeDesktopClockLayer");
        QVERIFY(ambient && !ambient->isVisible());
        auto *foreground = findItem(scene->parentItem(), "lockMountainForeground");
        QVERIFY(foreground && foreground->isVisible());
        // A ready Image can precede the compositor's next frame. Check that
        // the capture includes the imported cutout, above the wallpaper and digits.
        const auto screenshot = m_output + "/native-free-depth-clock.png";
        QTRY_VERIFY_WITH_TIMEOUT([&] {
            if (!capture("native-free-depth-clock"))
                return false;
            const QImage image(screenshot);
            if (image.isNull())
                return false;
            const QColor pixel = image.pixelColor(image.width() * 0.60, image.height() * 0.34);
            return qAbs(pixel.red() - 0x84) + qAbs(pixel.green() - 0x9d) +
                       qAbs(pixel.blue() - 0xc4) < 12;
        }(), 4000);
    }
    void ribbonEditToolbarCanExitInTheNativeSession() {
        QQmlApplicationEngine engine;
        engine.setInitialProperties({{"nativeSurfaceMode", true}, {"initialLocale", "en"}});
        engine.loadFromModule("KLDE.Shell", "Main");
        auto *services = engine.singletonInstance<klde::ShellServices *>("KLDE.Backends", "Shell");
        QVERIFY(services);
        auto *ribbon = findWindow("nativeRibbonSurface");
        QVERIFY(ribbon);
        QTRY_VERIFY(ribbon->isExposed());
        const auto point = [](QQuickItem *item, qreal x) {
            return item->mapToScene(QPointF(x, item->height() / 2)).toPoint();
        };

        services->ribbon()->setEditing(true);
        auto *toolbar = findItem(ribbon->contentItem(), "ribbonEditToolbar");
        auto *done = findItem(ribbon->contentItem(), "ribbonEditDone");
        QVERIFY(toolbar && done);
        QTRY_VERIFY(done->isVisible());
        const auto donePoint = point(done, done->width() / 2);
        QTRY_VERIFY(ribbon->mask().contains(donePoint));
        m_input->click(donePoint);
        QTRY_VERIFY(!services->ribbon()->editing());
        QTRY_VERIFY(!ribbon->mask().contains(donePoint));

        services->ribbon()->setEditing(true);
        const auto toolbarPoint = point(toolbar, toolbar->width() / 4);
        QTRY_VERIFY(ribbon->mask().contains(toolbarPoint));
        m_input->click(toolbarPoint);
        QTRY_VERIFY(ribbon->isActive());
        m_input->key(KEY_ESC);
        QTRY_VERIFY(!services->ribbon()->editing());
    }

    void nativeSurfacesAndRealClient() {
        QVERIFY2(qEnvironmentVariable("OWODE_NATIVE_TEST_ISOLATED") == "1" &&
                     qEnvironmentVariable("WAYLAND_DISPLAY") == "owode-ci" &&
                     qEnvironmentVariable("XDG_RUNTIME_DIR")
                         .startsWith(QDir::tempPath() + "/owode-native-ci-"),
                 "Run only through tools/native-session-smoke.sh; never against a host session");
        QCOMPARE(QGuiApplication::platformName(), QString("wayland"));
        m_output = qEnvironmentVariable("OWODE_NATIVE_EVIDENCE");
        QVERIFY(!m_output.isEmpty());
        auto bus = QDBusConnection::sessionBus();
        QVERIFY(bus.registerService("org.owode.NativeAudit"));
        QVERIFY(bus.registerObject("/Audit", this, QDBusConnection::ExportAllSlots));
        QDBusInterface kwin("org.kde.KWin", "/KWin", "org.kde.KWin");
        const QDBusReply<QString> support = kwin.call("supportInformation");
        QVERIFY(support.isValid());
        QFile supportFile(m_output + "/kwin-support.txt");
        QVERIFY(supportFile.open(QIODevice::WriteOnly));
        supportFile.write(support.value().toUtf8());
        supportFile.close();
        auto &input = *m_input;
        QQmlApplicationEngine engine;
        QSignalSpy warnings(&engine, &QQmlApplicationEngine::warnings);
        engine.setInitialProperties({{"nativeSurfaceMode", true}, {"initialLocale", "en"}});
        engine.loadFromModule("KLDE.Shell", "Main");
        QCOMPARE(engine.rootObjects().size(), 1);
        auto *root = qobject_cast<QQuickWindow *>(engine.rootObjects().first());
        QVERIFY(root && !root->isVisible());
        auto *wallpaper = findWindow("nativeWallpaperSurface");
        auto *ribbon = findWindow("nativeRibbonSurface");
        auto *dock = findWindow("nativeDockSurface");
        auto *popup = findWindow("nativePopupSurface");
        QVERIFY(wallpaper && ribbon && dock && popup);
        QTRY_VERIFY(wallpaper->isExposed() && ribbon->isExposed() && dock->isExposed());
        const auto screen = wallpaper->screen()->geometry().size();
        QTRY_COMPARE(wallpaper->size(), screen);
        QTRY_COMPARE(ribbon->width(), screen.width());
        QTRY_VERIFY(!dock->mask().isEmpty() && !ribbon->mask().isEmpty());
        QVERIFY(!dock->mask().contains(QPoint(4, dock->height() / 2)));
        QVERIFY(!popup->isVisible());
        QVERIFY(snapshot());
        bool desktop = false;
        for (const auto &entry : m_windows) {
            const auto object = entry.toObject();
            if (object.value("desktop").toBool()) {
                const auto geometry = object.value("geometry").toObject();
                QCOMPARE(geometry.value("x").toInt(), 0);
                QCOMPARE(geometry.value("y").toInt(), 0);
                QCOMPARE(geometry.value("width").toInt(), screen.width());
                QCOMPARE(geometry.value("height").toInt(), screen.height());
                QVERIFY(!object.value("normal").toBool());
                desktop = true;
            }
        }
        QVERIFY2(desktop, "KWin must identify the wallpaper as a desktop window");
        QVERIFY(capture("native-background"));

        QProcess application;
        application.setProcessChannelMode(QProcess::ForwardedChannels);
        const auto statePath = m_output + "/client-state.json";
        application.start(QCoreApplication::applicationDirPath() + "/owode-native-test-client",
                          {"--state", statePath});
        QVERIFY(application.waitForStarted());
        QTRY_VERIFY(!readObject(statePath).isEmpty());
        // QWidget Show/state-file creation can precede KWin mapping the surface,
        // especially while a target host starts its private portal services.
        // Wait for the compositor-observed client before issuing its action.
        QTRY_VERIFY(snapshot() && client().value("normal").toBool());
        QVERIFY(snapshot("maximize"));
        QTRY_VERIFY(snapshot() &&
                    client().value("geometry").toObject().value("width").toInt() == screen.width());
        QVERIFY(client().value("normal").toBool());
        auto geometry = client().value("geometry").toObject();
        QCOMPARE(geometry.value("x").toInt(), 0);
        QCOMPARE(geometry.value("width").toInt(), screen.width());
        QVERIFY(geometry.value("y").toInt() >= ribbon->height());
        QVERIFY(qAbs(geometry.value("y").toInt() + geometry.value("height").toInt() -
                     screen.height()) <= 1);
        QVERIFY(capture("native-maximized"));
        // The transparent part of a full-width dock window must pass clicks to
        // the real maximized application behind it.
        auto clicks = readObject(statePath).value("clicks").toInt();
        input.click(QPoint(80, screen.height() - 60));
        QTRY_VERIFY(readObject(statePath).value("clicks").toInt() > clicks);

        auto *launcherButton = findItem(dock->contentItem(), "launcherButton");
        QVERIFY(launcherButton);
        const auto dockPoint = launcherButton->mapToScene(
            QPointF(launcherButton->width() / 2, launcherButton->height() / 2));
        input.click(QPoint(qRound(dockPoint.x()),
                           screen.height() - dock->height() + qRound(dockPoint.y())));
        auto *launcher = root->findChild<QObject *>("launcher");
        QVERIFY(launcher);
        QTRY_VERIFY(popup->isExposed() && launcher->property("opened").toBool());
        auto *services = engine.singletonInstance<klde::ShellServices *>("KLDE.Backends", "Shell");
        QVERIFY(services);
        for (const auto key : {KEY_T, KEY_E, KEY_R, KEY_M, KEY_I, KEY_N, KEY_A, KEY_L})
            input.key(static_cast<uint32_t>(key));
        QTRY_COMPARE(services->search()->query(), QString("terminal"));
        QTRY_VERIFY(!readObject(statePath).value("active").toBool());
        QTest::qWait(400);
        QVERIFY(capture("native-launcher"));
        input.key(KEY_ESC);
        QTRY_VERIFY(!popup->isVisible());
        QTRY_VERIFY(readObject(statePath).value("active").toBool());

        auto *wifi = findItem(ribbon->contentItem(), "statusModule-network");
        QVERIFY(wifi);
        const auto wifiPoint = wifi->mapToScene(QPointF(wifi->width() / 2, wifi->height() / 2));
        input.click(wifiPoint.toPoint());
        auto *settings = root->findChild<QObject *>("quickSettings");
        QVERIFY(settings);
        QTRY_VERIFY(settings->property("opened").toBool() && popup->isExposed());
        QTest::qWait(400);
        QVERIFY(capture("native-quick-settings"));
        input.click(QPoint(screen.width() / 2, screen.height() / 2));
        QTRY_VERIFY(!popup->isVisible());
        QTRY_VERIFY(readObject(statePath).value("active").toBool());

        QVERIFY(snapshot("place"));
        QTest::qWait(300);
        QVERIFY(snapshot());
        geometry = client().value("geometry").toObject();
        const QPoint original(geometry.value("x").toInt(), geometry.value("y").toInt());
        int gap = -1;
        for (int x = original.x() + 20; x < original.x() + 400; ++x) {
            if (!ribbon->mask().contains(QPoint(x, 40))) {
                gap = x;
                break;
            }
        }
        QVERIFY(gap >= 0);
        clicks = readObject(statePath).value("clicks").toInt();
        input.click(QPoint(gap, 40));
        QTRY_VERIFY(readObject(statePath).value("clicks").toInt() > clicks);
        // A normal modifier-drag goes through KWin input, not a synthetic move
        // on the Qt client. The runner configures Meta+left only in its own rc.
        const QPoint start(original.x() + 200, std::max(160, original.y() + 200));
        input.move(start);
        input.key(KEY_LEFTMETA, true);
        input.button(true);
        input.move(start + QPoint(80, 70));
        QTest::qWait(100);
        input.button(false);
        input.key(KEY_LEFTMETA, false);
        QTest::qWait(300);
        QVERIFY(snapshot());
        geometry = client().value("geometry").toObject();
        QVERIFY(geometry.value("x").toInt() != original.x() ||
                geometry.value("y").toInt() != original.y());
        QVERIFY(capture("native-floating"));
        // Toggling the ribbon off then on or growing its margin must re-sync
        // the compositor exclusive zone once the window expands back.
        const int baselineHeight = ribbon->height();
        QVERIFY(baselineHeight >= 80);
        QCOMPARE(services->surface()->exclusiveZone(ribbon), baselineHeight);
        services->ribbon()->setEnabled(false);
        QTRY_VERIFY(!ribbon->isVisible());
        QCOMPARE(services->surface()->exclusiveZone(ribbon), 0);
        QVERIFY(snapshot("maximize"));
        QTRY_VERIFY(snapshot() &&
                    client().value("geometry").toObject().value("width").toInt() ==
                        screen.width() &&
                    client().value("geometry").toObject().value("y").toInt() == 0);
        services->ribbon()->setEnabled(true);
        QTRY_VERIFY(ribbon->isExposed());
        QTRY_COMPARE(ribbon->height(), baselineHeight);
        QTRY_COMPARE(services->surface()->exclusiveZone(ribbon), baselineHeight);
        QTRY_VERIFY(snapshot() &&
                    client().value("geometry").toObject().value("y").toInt() >= baselineHeight);
        const int previousMargin = services->ribbon()->margin();
        services->ribbon()->setMargin(previousMargin + 8);
        QTRY_COMPARE(ribbon->height(), baselineHeight + 16);
        QTRY_COMPARE(services->surface()->exclusiveZone(ribbon), ribbon->height());
        QTRY_VERIFY(snapshot() &&
                    client().value("geometry").toObject().value("y").toInt() >= ribbon->height());
        services->ribbon()->setMargin(previousMargin);
        QTRY_COMPARE(ribbon->height(), baselineHeight);
        QTRY_COMPARE(services->surface()->exclusiveZone(ribbon), baselineHeight);
        QVERIFY(snapshot("close"));
        QTRY_COMPARE(application.state(), QProcess::NotRunning);
        QCOMPARE(application.exitStatus(), QProcess::NormalExit);
        QCOMPARE(application.exitCode(), 0);
        QVERIFY(wallpaper->isVisible() && dock->isVisible() && ribbon->isVisible());
        QVERIFY(capture("native-after-client-close"));
        QCOMPARE(warnings.count(), 0);
        bus.unregisterObject("/Audit");
        bus.unregisterService("org.owode.NativeAudit");
    }
    void popupBackgroundTracksItsRoundedPanel() {
        QJsonArray records;
        for (const auto &theme : {QString("light"), QString("dark")}) {
            for (const auto &view :
                 {QString("tray"), QString("quick-settings"), QString("notifications")}) {
                QQmlApplicationEngine engine;
                engine.setProperty("owodeSystemApplications", true);
                engine.setProperty("owodeNativeWindowManager", true);
                engine.setInitialProperties(
                    {{"nativeSurfaceMode", true}, {"initialLocale", "en"}, {"initialView", view}});
                engine.loadFromModule("KLDE.Shell", "Main");
                QCOMPARE(engine.rootObjects().size(), 1);
                auto *root = qobject_cast<QQuickWindow *>(engine.rootObjects().first());
                auto *services =
                    engine.singletonInstance<klde::ShellServices *>("KLDE.Backends", "Shell");
                auto *host = findWindow("nativePopupSurface");
                QVERIFY(root && services && host);
                QVERIFY(services->scenes()->customize("motion", 0));
                QVERIFY(services->scenes()->customize("theme", theme));
                const auto objectName = view == "tray"             ? "trayPopup"
                                        : view == "quick-settings" ? "quickSettings"
                                                                   : "notificationCenter";
                auto *panel = root->findChild<QObject *>(objectName);
                QVERIFY(panel);
                QTRY_VERIFY(host->isExposed() && panel->property("opened").toBool());
                // main.cpp publishes the actual scene-graph capability. The
                // embedded-engine test must exercise that same material path.
                QTRY_COMPARE(host->rendererInterface()->graphicsApi(),
                             QSGRendererInterface::OpenGL);
                services->setGraphicsAvailable(true);
                auto *background = panel->property("background").value<QQuickItem *>();
                QVERIFY(background);
                const auto originalHeight = panel->property("height").toReal();
                for (const auto height : {originalHeight, 460.0, 180.0, originalHeight}) {
                    QVERIFY(panel->setProperty("height", height));
                    QTRY_COMPARE(background->height(), height);
                    QTest::qWait(120);
                    const auto bounds = background->mapRectToScene(background->boundingRect());
                    const auto image = host->grabWindow();
                    QVERIFY(!image.isNull() && image.hasAlphaChannel());
                    const auto dpr = image.width() / double(host->width());
                    const auto alpha = [&](qreal x, qreal y) {
                        return image
                            .pixelColor(qBound(0, qRound(x * dpr), image.width() - 1),
                                        qBound(0, qRound(y * dpr), image.height() - 1))
                            .alphaF();
                    };
                    const auto below = alpha(bounds.center().x(), bounds.bottom() + 8);
                    const auto corner = alpha(bounds.left() + 2, bounds.top() + 2);
                    const auto far =
                        alpha(bounds.center().x() < host->width() / 2.0 ? host->width() - 10 : 10,
                              host->height() / 2.0);
                    QJsonArray children;
                    for (const auto *item : background->findChildren<QQuickItem *>()) {
                        const auto rectangle = item->mapRectToScene(item->boundingRect());
                        children.append(QJsonObject{{"type", item->metaObject()->className()},
                                                    {"name", item->objectName()},
                                                    {"x", rectangle.x()},
                                                    {"y", rectangle.y()},
                                                    {"width", rectangle.width()},
                                                    {"height", rectangle.height()},
                                                    {"visible", item->isVisible()}});
                    }
                    records.append(QJsonObject{{"theme", theme},
                                               {"view", view},
                                               {"height", height},
                                               {"panelBottom", bounds.bottom()},
                                               {"belowAlpha", below},
                                               {"cornerAlpha", corner},
                                               {"farAlpha", far},
                                               {"children", children}});
                    QFile report(m_output + "/popup-alpha-geometry.json");
                    QVERIFY(report.open(QIODevice::WriteOnly));
                    report.write(QJsonDocument(records).toJson());
                    report.close();
                    QVERIFY(image.save(m_output + "/popup-alpha-" + theme + "-" + view + ".png"));
                    QVERIFY2(below < 0.6,
                             qPrintable(view + " has an opaque rectangle below its panel"));
                    QVERIFY2(corner < 0.6, qPrintable(view + " has an opaque outer corner"));
                    QVERIFY2(far < 0.02, qPrintable(view + " paints outside its shadow extent"));
                    QCOMPARE(host->color().alpha(), 0);
                    QCOMPARE(host->size(), host->screen()->geometry().size());
                }
                QVERIFY(capture("popup-background-" + theme + "-" + view));
                // The full-screen transparent host keeps outside-click dismissal.
                // Enter the remapped host before clicking outside. Reusing an
                // unchanged absolute pointer position can miss a new enter.
                m_input->move(
                    background->mapToScene(QPointF(background->width() / 2, 12)).toPoint());
                QTest::qWait(80);
                m_input->move(QPoint(20, host->height() - 20));
                QTest::qWait(80);
                m_input->click(QPoint(20, host->height() - 20));
                QTRY_VERIFY(!panel->property("visible").toBool());
                QTRY_VERIFY(!host->isVisible() && !host->isExposed());
                // Finish the Wayland unmap before opening the next panel.
                QTest::qWait(150);
            }
        }
    }
    void nativeGlassUsesCompositorOrSharedWallpaper() {
        auto bus = QDBusConnection::sessionBus();
        QVERIFY(bus.registerService("org.owode.NativeAudit"));
        QVERIFY(bus.registerObject("/Audit", this, QDBusConnection::ExportAllSlots));
        auto unregister = qScopeGuard([&] {
            bus.unregisterObject("/Audit");
            bus.unregisterService("org.owode.NativeAudit");
        });
        QQmlApplicationEngine engine;
        engine.setProperty("owodeSystemApplications", true);
        engine.setInitialProperties(
            {{"nativeSurfaceMode", true}, {"initialLocale", "en"}, {"initialView", "tray"}});
        engine.loadFromModule("KLDE.Shell", "Main");
        QCOMPARE(engine.rootObjects().size(), 1);
        auto *services = engine.singletonInstance<klde::ShellServices *>("KLDE.Backends", "Shell");
        auto *root = engine.rootObjects().first();
        auto *host = findWindow("nativePopupSurface");
        auto *panel = root->findChild<QObject *>("trayPopup");
        QVERIFY(services && host && panel);
        QVERIFY(services->scenes()->customize("motion", 0));
        QVERIFY(services->scenes()->customize("theme", "dark"));
        QTRY_VERIFY(host->isExposed());
        QTRY_COMPARE(host->rendererInterface()->graphicsApi(), QSGRendererInterface::OpenGL);
        services->setGraphicsAvailable(true);
        auto *background = panel->property("background").value<QQuickItem *>();
        QVERIFY(background);
        QTRY_VERIFY(background->property("backgroundMode").toString() != "opaque");
        const auto mode = background->property("backgroundMode").toString();
        QVERIFY(mode == "compositor" || mode == "wallpaper");
        QJsonObject report{{"mode", mode},
                           {"nativeAvailable", services->blur()->nativeAvailable()}};
        if (qEnvironmentVariable("OWODE_EXPECT_COMPOSITOR_BLUR") == "1")
            QCOMPARE(mode, QString("compositor"));
        if (mode == "compositor") {
            QProcess application;
            auto environment = QProcessEnvironment::systemEnvironment();
            environment.insert("OWODE_NATIVE_BLUR_CHECKER", "1");
            application.setProcessEnvironment(environment);
            application.start(QCoreApplication::applicationDirPath() + "/owode-native-test-client",
                              {"--state", m_output + "/glass-client.json"});
            QVERIFY(application.waitForStarted());
            QTRY_VERIFY(snapshot() && client().value("normal").toBool());
            QVERIFY(snapshot("maximize"));
            QTRY_VERIFY(snapshot() &&
                        client().value("geometry").toObject().value("width").toInt() ==
                            host->width());
            QVERIFY(panel->setProperty("height", 460));
            auto *region = background->findChild<klde::NativeBlurRegion *>();
            QVERIFY(region && region->available());
            const auto bounds = background->mapRectToScene(background->boundingRect());
            const auto crop =
                QRect(qRound(bounds.left() + 50), qRound(bounds.bottom() - 100), 140, 60);
            const auto energy = [&](const QImage &image) {
                double sum = 0;
                const auto dpr = image.width() / double(host->width());
                const auto roi = QRect(qRound(crop.x() * dpr), qRound(crop.y() * dpr),
                                       qRound(crop.width() * dpr), qRound(crop.height() * dpr));
                for (int y = roi.top(); y < roi.bottom(); ++y)
                    for (int x = roi.left(); x < roi.right(); ++x) {
                        const auto a = image.pixelColor(x, y), b = image.pixelColor(x + 1, y);
                        sum += qAbs(a.red() - b.red()) + qAbs(a.green() - b.green()) +
                               qAbs(a.blue() - b.blue());
                    }
                return sum / double(roi.width() * roi.height());
            };
            region->setEnabled(false); // Same actual panel/tint; only protocol blur changes.
            QTest::qWait(350);
            QVERIFY(capture("native-glass-sharp"));
            const QImage sharp(m_output + "/native-glass-sharp.png");
            region->setEnabled(true);
            QTest::qWait(450);
            QVERIFY(capture("native-glass-blurred"));
            const QImage blurred(m_output + "/native-glass-blurred.png");
            QVERIFY(!sharp.isNull() && !blurred.isNull());
            const auto before = energy(sharp), after = energy(blurred);
            report.insert("sharpEdgeEnergy", before);
            report.insert("blurredEdgeEnergy", after);
            QFile file(m_output + "/native-glass.json");
            QVERIFY(file.open(QIODevice::WriteOnly));
            file.write(QJsonDocument(report).toJson());
            file.close();
            QVERIFY2(before > 1.0 && after < before * 0.65,
                     "Compositor blur must soften the real client behind the panel");
            QVERIFY(snapshot("close"));
            QTRY_COMPARE(application.state(), QProcess::NotRunning);
        } else {
            QVERIFY(capture("native-glass-wallpaper"));
            report.insert("wallpaperReady", background->property("wallpaperBlurActive").toBool());
            QVERIFY(background->property("wallpaperBlurActive").toBool());
        }
        QVERIFY(services->scenes()->customize("blurEnabled", false));
        QTRY_COMPARE(background->property("backgroundMode").toString(), QString("opaque"));
        QTest::qWait(150);
        const auto bounds = background->mapRectToScene(background->boundingRect());
        const auto image = host->grabWindow();
        QVERIFY(!image.isNull());
        const auto pixel =
            image.pixelColor(qRound(bounds.center().x()), qRound(bounds.bottom() - 30));
        QVERIFY(pixel.alphaF() > 0.99);
        report.insert("offIsOpaque", true);
        QVERIFY(services->scenes()->customize("blurEnabled", true));
        QTRY_COMPARE(background->property("backgroundMode").toString(), mode);
        QFile file(m_output + "/native-glass.json");
        QVERIFY(file.open(QIODevice::WriteOnly));
        file.write(QJsonDocument(report).toJson());
    }
    void nativeLauncherDiscoversPinsAndStartsWaylandApplication() {
        QVERIFY2(qEnvironmentVariable("OWODE_NATIVE_TEST_ISOLATED") == "1" &&
                     qEnvironmentVariable("WAYLAND_DISPLAY") == "owode-ci" &&
                     qEnvironmentVariable("XDG_RUNTIME_DIR")
                         .startsWith(QDir::tempPath() + "/owode-native-ci-"),
                 "Run only in the private cloud KWin session");
        QVERIFY(klde::DesktopApplicationBackend::available());
        auto &input = *m_input;
        m_output = qEnvironmentVariable("OWODE_NATIVE_EVIDENCE");
        QVERIFY(!m_output.isEmpty());
        const auto fixture =
            qEnvironmentVariable("XDG_DATA_HOME") + "/applications/owode-launch-fixture.desktop";
        const auto state = m_output + "/catalog-client-state.json";
        QFile desktop(fixture);
        QVERIFY(desktop.open(QIODevice::WriteOnly));
        const auto command = QStringLiteral("\"%1/owode-native-test-client\" --state \"%2\" "
                                            "--desktop-file owode-launch-fixture")
                                 .arg(QCoreApplication::applicationDirPath(), state);
        desktop.write(("[Desktop Entry]\nType=Application\nName=Catalog Launch Fixture\nExec=" +
                       command + "\nIcon=utilities-terminal\nStartupNotify=true\n")
                          .toUtf8());
        desktop.close();
        auto bus = QDBusConnection::sessionBus();
        QVERIFY(bus.registerService("org.owode.NativeAudit"));
        QVERIFY(bus.registerObject("/Audit", this, QDBusConnection::ExportAllSlots));
        QQmlApplicationEngine engine;
        const auto cleanup = qScopeGuard([&] {
            snapshot("close-all");
            QFile::remove(fixture);
            bus.unregisterObject("/Audit");
            bus.unregisterService("org.owode.NativeAudit");
        });
        const QSignalSpy warnings(&engine, &QQmlApplicationEngine::warnings);
        engine.setProperty("owodeSystemApplications", true);
        engine.setProperty("owodeNativeWindowManager", true);
        engine.setInitialProperties({{"nativeSurfaceMode", true}, {"initialLocale", "en"}});
        engine.loadFromModule("KLDE.Shell", "Main");
        QCOMPARE(engine.rootObjects().size(), 1);
        auto *root = qobject_cast<QQuickWindow *>(engine.rootObjects().first());
        auto *services = engine.singletonInstance<klde::ShellServices *>("KLDE.Backends", "Shell");
        QVERIFY(root && services);
        const auto importedSource = m_output + "/wallpaper-import-source.png";
        QImage wallpaperImage(32, 32, QImage::Format_RGB32);
        wallpaperImage.fill(QColor("#2e6b77"));
        QVERIFY(wallpaperImage.save(importedSource));
        QVERIFY(services->importWallpaper(QUrl::fromLocalFile(importedSource)));
        QTRY_COMPARE(services->state()->value("appearance.wallpaper").toString(),
                     QString("custom"));
        const auto ownedWallpaper =
            QUrl(services->settings()->value("appearance.wallpaperFile").toString());
        QVERIFY(ownedWallpaper.isLocalFile());
        QVERIFY(ownedWallpaper.toLocalFile() != importedSource);
        QVERIFY(QFile::remove(importedSource));
        QVERIFY(QFile::exists(ownedWallpaper.toLocalFile()));
        QVERIFY(services->state()->requestValue("appearance.wallpaper", QStringLiteral("snow")));
        auto *manager = services->windowManager();
        QTRY_VERIFY_WITH_TIMEOUT(manager->capabilities().value("available").toBool(), 15000);
        QVERIFY(!manager->capabilities().value("mock").toBool());
        QCOMPARE(manager->workspaces().size(), 2);
        QVERIFY(manager->createWorkspace("owoDE workspace test"));
        QTRY_COMPARE(manager->workspaces().size(), 3);
        const auto createdWorkspace = manager->workspaces().last().toMap().value("id").toString();
        QCOMPARE(manager->workspaces().last().toMap().value("layout").toInt(),
                 int(klde::WindowManagerBackend::Floating));
        QVERIFY(manager->renameWorkspace(createdWorkspace, "Renamed workspace"));
        QTRY_COMPARE(manager->workspaces().last().toMap().value("displayName").toString(),
                     QString("Renamed workspace"));
        QVERIFY(manager->removeWorkspace(createdWorkspace));
        QTRY_COMPARE(manager->workspaces().size(), 2);
        QVERIFY(!manager->removeWorkspace("not-a-desktop"));
        QVERIFY(manager->windows().isEmpty());
        const auto confirmedWindow = [manager](const QString &id) {
            for (const auto &item : manager->windows())
                if (item.toMap().value("id") == id)
                    return item.toMap();
            return QVariantMap{};
        };
        QTRY_VERIFY(services->desktopApplications()->ready());
        QVERIFY(!services->applications()->preview());
        QVERIFY(!services->applications()->nameFor("owode-launch-fixture.desktop").isEmpty());
        auto *dock = findWindow("nativeDockSurface");
        auto *wallpaper = findWindow("nativeWallpaperSurface");
        auto *popup = findWindow("nativePopupSurface");
        QVERIFY(dock && wallpaper && popup);
        QTRY_VERIFY(dock->isExposed() && wallpaper->isExposed());
        auto *button = findItem(dock->contentItem(), "launcherButton");
        QVERIFY(button);
        QTRY_VERIFY(!dock->mask().isEmpty());
        QTRY_VERIFY(dock->mask().contains(
            button->mapToScene(QPointF(button->width() / 2, button->height() / 2)).toPoint()));
        // Exposed precedes the first committed input mask. Wait for a frame after
        // that mask is installed, then inject exactly one click (no click retry).
        QSignalSpy committed(dock, &QQuickWindow::frameSwapped);
        dock->update();
        QTRY_VERIFY(!committed.isEmpty());
        QVERIFY(capture("native-catalog-background"));
        const auto point = button->mapToScene(QPointF(button->width() / 2, button->height() / 2));
        input.move(
            QPoint(qRound(point.x()), wallpaper->height() - dock->height() + qRound(point.y())));
        QTRY_VERIFY(button->property("hovered").toBool());
        input.button(true);
        input.button(false);
        auto *launcher = root->findChild<QObject *>("launcher");
        QVERIFY(launcher);
        QTRY_VERIFY(popup->isExposed() && launcher->property("opened").toBool());
        for (const auto key : {KEY_F, KEY_I, KEY_X, KEY_T, KEY_U, KEY_R, KEY_E})
            input.key(static_cast<uint32_t>(key));
        QTRY_COMPARE(services->search()->query(), QString("fixture"));
        QTRY_COMPARE(services->search()->count(), 1);
        QCOMPARE(services->search()->idAt(0), QString("owode-launch-fixture.desktop"));
        input.key(KEY_LEFTSHIFT, true);
        input.key(KEY_F10);
        input.key(KEY_LEFTSHIFT, false);
        auto *menu = root->findChild<QObject *>("applicationContextMenu");
        QVERIFY(menu);
        QTRY_VERIFY(menu->property("visible").toBool());
        input.key(KEY_DOWN);
        input.key(KEY_ENTER);
        QTRY_VERIFY(services->applications()->isPinned("owode-launch-fixture.desktop"));
        QTRY_VERIFY(!menu->property("visible").toBool());
        auto *search = findItem(popup->contentItem(), "launcherSearch");
        QVERIFY(search);
        QTRY_VERIFY(search->hasActiveFocus());
        QCOMPARE(services->dockApplications()->rowCount(), 1);
        QVERIFY(capture("native-catalog-launcher"));
        QSignalSpy launched(services->desktopApplications(),
                            &klde::DesktopApplicationBackend::launchFinished);
        input.key(KEY_ENTER);
        QTRY_COMPARE(launched.count(), 1);
        QVERIFY2(launched.first().at(1).toBool(), qPrintable(launched.first().at(2).toString()));
        QTRY_VERIFY(!popup->isVisible());
        QTRY_VERIFY(snapshot() && client().value("normal").toBool());
        // No click or script activation: focus must result from the real launcher request.
        QCOMPARE(client().value("resourceClass").toString(), QString("owode-launch-fixture"));
        QTRY_VERIFY(readObject(state).value("active").toBool());
        QCOMPARE(readObject(state).value("platform").toString(), QString("wayland"));
        QVERIFY(capture("native-catalog-application"));
        QTRY_COMPARE(manager->windows().size(), 1);
        auto *autoHide = findItem(dock->contentItem(), "autoHideDock");
        QVERIFY(autoHide);
        input.move(QPoint(500, 400));
        QVERIFY(snapshot("maximize"));
        QTRY_VERIFY(autoHide->property("covered").toBool());
        QTRY_VERIFY(autoHide->property("reveal").toReal() < 0.01);
        QVERIFY(snapshot("place"));
        QTRY_VERIFY(!autoHide->property("covered").toBool());
        QTRY_VERIFY(autoHide->property("reveal").toReal() > 0.99);
        const auto firstId = manager->windows().first().toMap().value("id").toString();
        QTRY_COMPARE(services->applications()->activeId(), QString("owode-launch-fixture.desktop"));
        QTRY_COMPARE(services->applications()->activeName(), QString("Catalog Launch Fixture"));
        auto *ribbon = findWindow("nativeRibbonSurface");
        QVERIFY(ribbon);
        auto *context = findItem(ribbon->contentItem(), "statusModule-context");
        QVERIFY(context);
        QTRY_COMPARE(context->property("valueText").toString(), QString("Catalog Launch Fixture"));
        auto *ribbonRoot = ribbon->contentItem();
        const QStringList groups = {"ribbonGroup-workspaces",   "ribbonGroup-notifications",
                                    "ribbonGroup-context",      "ribbonCenter",
                                    "ribbonGroup-input",        "ribbonGroup-telemetry",
                                    "ribbonGroup-connectivity", "ribbonGroup-power"};
        const auto groupsInOrder = [&] {
            qreal previous = -1;
            for (const auto &name : groups) {
                auto *item = findItem(ribbonRoot, name);
                if (!item || !item->isVisible())
                    return false;
                const auto x = item->mapToScene({0, 0}).x();
                if (x <= previous)
                    return false;
                previous = x;
            }
            return true;
        };
        QTRY_VERIFY(groupsInOrder());
        auto *center = findItem(ribbonRoot, "ribbonCenter");
        QVERIFY(qAbs(center->mapToScene({center->width() / 2, 0}).x() - ribbon->width() / 2.0) < 1);
        auto *marker = findItem(ribbonRoot, "workspaceMarker-1");
        QVERIFY(marker);
        QCOMPARE(marker->property("text").toString(), QString("1F"));
        auto *ribbonPopup = findWindow("nativePopupSurface");
        QVERIFY(ribbonPopup);

        const auto tapRibbon = [&](QQuickItem *button) {
            // Move separately so KWin can route the pointer to the ribbon
            // after the previous full-output popup surface has unmapped.
            input.move(button->mapToScene({button->width() / 2, button->height() / 2}).toPoint());
            QTest::qWait(80);
            input.button(true);
            input.button(false);
        };
        const auto openAndClose = [&](const QString &control, const QString &panel) {
            auto *button = findItem(ribbonRoot, control);
            auto *target = root->findChild<QObject *>(panel);
            if (!button || !button->isVisible() || !target)
                return false;
            tapRibbon(button);
            if (!QTest::qWaitFor(
                    [&] { return target->property("opened").toBool() && ribbonPopup->isExposed(); },
                    3500)) {
                qWarning() << "Ribbon control did not open panel:" << control << panel;
                return false;
            }
            // Wait for KWin to commit the input region. The expanded calendar
            // can occupy the middle of the output almost to its bottom edge.
            QTest::qWait(120);
            input.click(QPoint(8, wallpaper->height() / 2));
            const bool closed = QTest::qWaitFor([&] { return !ribbonPopup->isVisible(); }, 3500);
            if (!closed)
                qWarning() << "Ribbon panel did not close outside:" << panel;
            return closed;
        };
        QVERIFY(openAndClose("statusModule-notifications", "notificationCenter"));
        QVERIFY(openAndClose("statusModule-context", "windowOverview"));
        QVERIFY(openAndClose("ribbonCenter", "temporalDetail"));
        QVERIFY(openAndClose("statusModule-input", "inputPopup"));
        QVERIFY(openAndClose("telemetryCell-cpu", "statusDashboard"));
        QVERIFY(openAndClose("statusModule-network", "quickSettings"));
        {
            const auto previousManaged = qgetenv("OWODE_MANAGED_SESSION");
            const auto restore = qScopeGuard([&] {
                if (previousManaged.isNull())
                    qunsetenv("OWODE_MANAGED_SESSION");
                else
                    qputenv("OWODE_MANAGED_SESSION", previousManaged);
            });
            qputenv("OWODE_MANAGED_SESSION", "1");
            QVERIFY(services->session()->enableManagedSession());
            QVERIFY(openAndClose("statusModule-power", "sessionMenu"));
        }
        QVERIFY(services->dockApplications()
                    ->data(services->dockApplications()->index(0, 0),
                           klde::ApplicationModel::RunningRole)
                    .toBool());
        QVERIFY(!manager->activateWorkspace("workspace-5"));
        QVERIFY(!manager->setWorkspaceLayout("not-a-workspace",
                                             klde::WindowManagerBackend::ClassicTiling));
        QVERIFY(!manager->activateWindow("not-a-real-window"));
        // A genuine second instance must still form one application group.
        QVERIFY(services->desktopApplications()->launch("owode-launch-fixture.desktop"));
        QTRY_COMPARE(launched.count(), 2);
        QTRY_COMPARE(manager->windows().size(), 2);
        QCOMPARE(services->dockApplications()->rowCount(), 1);
        const auto secondId = manager->windows().last().toMap().value("id").toString();
        QVERIFY(secondId != firstId);
        // Both real clients follow manual workspace modes; changing focus does
        // not silently change the workspace layout or lose original geometry.
        const auto workspaceId = manager->activeWorkspace();
        const auto originalFrame = confirmedWindow(firstId).value("geometry").toRectF();
        QVERIFY(
            manager->setWorkspaceLayout(workspaceId, klde::WindowManagerBackend::ClassicTiling));
        QTRY_COMPARE(confirmedWindow(firstId).value("layout").toInt(),
                     int(klde::WindowManagerBackend::ClassicTiling));
        QTRY_VERIFY(!confirmedWindow(firstId).value("floating").toBool());
        QTRY_VERIFY(!confirmedWindow(firstId)
                         .value("geometry")
                         .toRectF()
                         .intersects(confirmedWindow(secondId).value("geometry").toRectF()));
        QVERIFY(capture("native-classic-tiling"));
        // Client maximization survives both immediate and coalesced tiling
        // reflows, including the Wine/Word case.
        QTRY_VERIFY([&] {
            auto *workspace = findItem(ribbonRoot, "workspaceMarker-1");
            return workspace && workspace->property("text").toString().remove(' ') == "1T";
        }());
        QVERIFY(snapshot("maximize", firstId));
        QTRY_VERIFY(snapshot() && client().value("maximizeMode").toInt() == 3);
        QVERIFY(manager->activateWindow(firstId));
        QTRY_VERIFY(confirmedWindow(firstId).value("active").toBool());
        QTest::qWait(550); // Include the 150ms geometry coalescer.
        QVERIFY(snapshot());
        const auto maximized = std::find_if(m_windows.cbegin(), m_windows.cend(),
            [&firstId](const QJsonValue &w) { return w.toObject().value("id") == firstId; });
        QVERIFY(maximized != m_windows.cend());
        QCOMPARE(maximized->toObject().value("maximizeMode").toInt(), 3);
        QVERIFY(confirmedWindow(firstId).value("geometry").toRectF().width() > wallpaper->width() * 0.95);
        QVERIFY(capture("native-classic-maximized"));
        QVERIFY(snapshot("restore", firstId));
        QTRY_VERIFY(confirmedWindow(firstId).value("geometry").toRectF().width() < wallpaper->width() * 0.9);
        const auto left = workspaceId;
        const auto middle = manager->workspaces().at(1).toMap().value("id").toString();
        QVERIFY(manager->createWorkspace("Right floating target"));
        QTRY_COMPARE(manager->workspaces().size(), 3);
        const auto right = manager->workspaces().last().toMap().value("id").toString();
        QVERIFY(manager->setWorkspaceLayout(right, klde::WindowManagerBackend::ClassicTiling));
        QVERIFY(manager->setWorkspaceLayout(middle, klde::WindowManagerBackend::ClassicTiling));
        QTRY_COMPARE(manager->workspaces().at(1).toMap().value("layout").toInt(),
                     int(klde::WindowManagerBackend::ClassicTiling));
        QTRY_COMPARE(manager->workspaces().last().toMap().value("layout").toInt(),
                     int(klde::WindowManagerBackend::ClassicTiling));
        QVERIFY(manager->moveWindow(firstId, middle));
        QTRY_COMPARE(confirmedWindow(firstId).value("workspaceId").toString(), middle);
        QVERIFY(manager->activateWindow(firstId));
        QTRY_COMPARE(manager->activeWorkspace(), middle);
        QTRY_VERIFY(confirmedWindow(firstId).value("active").toBool());
        QVERIFY(confirmedWindow(firstId).value("canMigrate").toBool());
        QVERIFY(!manager->capabilities().value("perWindowFloating").toBool());
        QSignalSpy migrations(manager, &klde::WindowManagerBackend::windowMigrated);
        QSignalSpy offers(manager, &klde::WindowManagerBackend::migrationNeedsWorkspace);
        auto *overview = root->findChild<QObject *>("windowOverview");
        QVERIFY(overview);
        QVERIFY(QMetaObject::invokeMethod(root, "showView", Q_ARG(QString, QString("overview"))));
        QTRY_VERIFY(popup->isExposed() && overview->property("opened").toBool());
        auto *moveF = findItem(popup->contentItem(), "windowMigration-F");
        const auto hoverItem = [&input](QQuickItem *item) {
            input.move(item->mapToScene(QPointF(item->width() / 2, item->height() / 2)).toPoint());
        };
        const auto click = [&input] { input.button(true); input.button(false); };
        QVERIFY(moveF && moveF->isVisible());
        hoverItem(moveF);
        QTRY_VERIFY(moveF->property("hovered").toBool());
        QVERIFY(capture("native-workspace-migration-controls"));
        click();
        QTRY_COMPARE(offers.count(), 1);
        QCOMPARE(confirmedWindow(firstId).value("workspaceId").toString(), middle);
        QCOMPARE(migrations.count(), 0);
        QCOMPARE(offers.first().at(0).toString(), firstId);
        QCOMPARE(offers.first().at(1).toString(), middle);
        QCOMPARE(manager->workspaces().size(), 3);
        auto *cancelCreate = findItem(popup->contentItem(), "cancelWorkspaceMigration");
        QTRY_VERIFY(cancelCreate && cancelCreate->isVisible());
        QTRY_VERIFY(cancelCreate->hasActiveFocus());
        QTest::qWait(200); // Wait for the new row to reach the compositor.
        QVERIFY(capture("native-workspace-migration-confirmation"));
        input.key(KEY_SPACE);
        QTRY_VERIFY(overview->property("opened").toBool());
        QTRY_VERIFY(moveF->isVisible());
        QCOMPARE(manager->workspaces().size(), 3);
        QVERIFY(!manager->createWorkspaceAndMigrate(firstId, left, klde::WindowManagerBackend::Floating));
        QCOMPARE(manager->workspaces().size(), 3);
        QTRY_VERIFY(moveF->isEnabled());
        // Keyboard cancellation leaves the pointer at the previous button position.
        // Move out and back to exercise a real pointer enter.
        input.move(QPoint(24, popup->height() / 2));
        QTest::qWait(40);
        hoverItem(moveF);
        QTRY_VERIFY(moveF->property("hovered").toBool());
        click();
        QTRY_COMPARE(offers.count(), 2);
        auto *createAndMove = findItem(popup->contentItem(), "createWorkspaceAndMigrate");
        QTRY_VERIFY(createAndMove && createAndMove->isVisible());
        QTest::qWait(200);
        hoverItem(createAndMove);
        QTRY_VERIFY(createAndMove->property("hovered").toBool());
        click();
        QTRY_COMPARE(migrations.count(), 1);
        QTRY_VERIFY(!overview->property("opened").toBool());
        QTRY_COMPARE(manager->workspaces().size(), 4);
        const auto created = manager->workspaces().last().toMap();
        QCOMPARE(created.value("layout").toInt(), int(klde::WindowManagerBackend::Floating));
        QCOMPARE(confirmedWindow(firstId).value("workspaceId"), created.value("id"));
        QCOMPARE(confirmedWindow(secondId).value("workspaceId").toString(), left);
        QVERIFY(manager->moveWindow(firstId, middle));
        QTRY_COMPARE(confirmedWindow(firstId).value("workspaceId").toString(), middle);
        QVERIFY(manager->activateWindow(firstId));
        QTRY_COMPARE(manager->activeWorkspace(), middle);
        QTRY_VERIFY(confirmedWindow(firstId).value("active").toBool());
        QVERIFY(manager->removeWorkspace(created.value("id").toString()));
        QTRY_COMPARE(manager->workspaces().size(), 3);
        QVERIFY(manager->setWorkspaceLayout(left, klde::WindowManagerBackend::Floating));
        QVERIFY(manager->setWorkspaceLayout(right, klde::WindowManagerBackend::Floating));
        QTRY_VERIFY(confirmedWindow(secondId).value("floating").toBool());
        QVERIFY(manager->setWindowFloating(firstId, true));
        QTRY_COMPARE(migrations.count(), 2);
        QTRY_COMPARE(manager->activeWorkspace(), right);
        QTRY_VERIFY(confirmedWindow(firstId).value("active").toBool());
        QCOMPARE(confirmedWindow(firstId).value("workspaceId").toString(), right);
        QCOMPARE(confirmedWindow(secondId).value("workspaceId").toString(), left);
        QCOMPARE(manager->workspaces().at(1).toMap().value("layout").toInt(),
                 int(klde::WindowManagerBackend::ClassicTiling));
        QTRY_VERIFY(confirmedWindow(firstId).value("floating").toBool());
        QTRY_COMPARE(confirmedWindow(firstId).value("geometry").toRectF().width(),
                     originalFrame.width());
        auto *feedback = findItem(ribbon->contentItem(), "temporalMigrationFeedback");
        QTRY_VERIFY(feedback && feedback->isVisible());
        QTest::qWait(200);
        QVERIFY(capture("native-workspace-migrated"));
        // A minimized window can migrate without changing desktop or focus.
        QVERIFY(snapshot("minimize", firstId));
        QTRY_VERIFY(confirmedWindow(firstId).value("minimized").toBool());
        QVERIFY(manager->migrateWindowToLayout(firstId, klde::WindowManagerBackend::ClassicTiling));
        QTRY_COMPARE(migrations.count(), 3);
        QCOMPARE(confirmedWindow(firstId).value("workspaceId").toString(), middle);
        QVERIFY(confirmedWindow(firstId).value("minimized").toBool());
        QCOMPARE(manager->activeWorkspace(), right);
        QVERIFY(snapshot("all-workspaces", firstId));
        QTRY_VERIFY(confirmedWindow(firstId).value("onAllWorkspaces").toBool());
        QVERIFY(!manager->migrateWindowToLayout(firstId, klde::WindowManagerBackend::Floating));
        QCOMPARE(migrations.count(), 3);
        QVERIFY(confirmedWindow(firstId).value("onAllWorkspaces").toBool());
        QVERIFY(manager->moveWindow(firstId, left));
        QTRY_COMPARE(confirmedWindow(firstId).value("workspaceId").toString(), left);
        QVERIFY(manager->activateWindow(firstId));
        QTRY_VERIFY(confirmedWindow(firstId).value("active").toBool());
        QVERIFY(manager->removeWorkspace(right));
        QTRY_COMPARE(manager->workspaces().size(), 2);
        QVERIFY(manager->setWorkspaceLayout(middle, klde::WindowManagerBackend::Floating));
        QTRY_COMPARE(manager->workspaces().last().toMap().value("layout").toInt(),
                     int(klde::WindowManagerBackend::Floating));
        QTRY_VERIFY_WITH_TIMEOUT(!feedback->isVisible(), 4000);
        // Unpinned applications must remain tasks for the entire window life.
        services->applications()->setPinned("owode-launch-fixture.desktop", false);
        QTRY_COMPARE(services->dockApplications()->rowCount(), 1);
        QVERIFY(snapshot("minimize", firstId));
        QTRY_VERIFY(confirmedWindow(firstId).value("minimized").toBool());
        QVERIFY(manager->activateWindow(firstId));
        QTRY_VERIFY(confirmedWindow(firstId).value("active").toBool());
        QTRY_VERIFY(!confirmedWindow(firstId).value("minimized").toBool());
        QTRY_COMPARE(manager->pendingRequests(), 0);
        const auto destination = manager->workspaces().last().toMap().value("id").toString();
        QVERIFY(manager->moveWindow(firstId, destination));
        QTRY_COMPARE(confirmedWindow(firstId).value("workspaceId").toString(), destination);
        QVERIFY(manager->activateWorkspace(destination));
        QTRY_COMPARE(manager->activeWorkspace(), destination);
        QVERIFY(manager->activateWindow(firstId));
        QTRY_VERIFY(confirmedWindow(firstId).value("active").toBool());
        QTRY_COMPARE(manager->pendingRequests(), 0);
        // Exercise the actual shared Dock delegate and Wayland input path,
        // rather than only invoking Shell.launch directly from this test.
        QVERIFY(snapshot("minimize", firstId));
        QTRY_VERIFY(confirmedWindow(firstId).value("minimized").toBool());
        QVERIFY(snapshot("minimize", secondId));
        QTRY_VERIFY(confirmedWindow(secondId).value("minimized").toBool());
        QTRY_COMPARE(services->dockApplications()->rowCount(), 1);
        QTRY_COMPARE(services->windowsForApplication("owode-launch-fixture.desktop").size(), 2);
        auto *applicationButton =
            findApplicationItem(dock->contentItem(), "owode-launch-fixture.desktop");
        QVERIFY(applicationButton);
        const auto applicationPoint = applicationButton->mapToScene(
            QPointF(applicationButton->width() / 2, applicationButton->height() / 2));
        QTRY_VERIFY(dock->mask().contains(applicationPoint.toPoint()));
        input.move(QPoint(qRound(applicationPoint.x()),
                          wallpaper->height() - dock->height() + qRound(applicationPoint.y())));
        QTRY_VERIFY(applicationButton->property("hovered").toBool());
        input.button(true);
        input.button(false);
        auto *choices = root->findChild<QObject *>("dockWindowList");
        QVERIFY(choices);
        QTRY_VERIFY(popup->isExposed() && choices->property("opened").toBool());
        QCOMPARE(choices->property("applicationId").toString(),
                 QString("owode-launch-fixture.desktop"));
        QQuickItem *firstChoice = nullptr;
        QTRY_VERIFY((firstChoice = findItem(popup->contentItem(), "dockWindowChoice-" + firstId)));
        QVERIFY(findItem(popup->contentItem(), "dockWindowChoice-" + secondId));
        QVERIFY(choices->property("height").toReal() < 240);
        QTest::qWait(400);
        QVERIFY(capture("native-dock-minimized-windows"));
        const auto choicePoint =
            firstChoice->mapToScene(QPointF(firstChoice->width() / 2, firstChoice->height() / 2));
        auto *taskMenu = root->findChild<QObject *>("dockWindowMenu");
        QVERIFY(taskMenu);
        input.click(choicePoint.toPoint(), BTN_RIGHT);
        QTRY_VERIFY(taskMenu->property("opened").toBool());
        QQuickItem *activateCommand = nullptr;
        QTRY_VERIFY(
            (activateCommand = findItem(popup->contentItem(), "dockWindowActivateCommand")));
        const auto menuPoint = [&] {
            return activateCommand->mapToScene(activateCommand->boundingRect().center()).toPoint();
        };
        QTest::qWait(350);
        QVERIFY(capture("native-dock-window-menu"));
        input.key(KEY_ESC);
        QTRY_VERIFY(!taskMenu->property("visible").toBool());
        QVERIFY(choices->property("opened").toBool());
        input.click(choicePoint.toPoint(), BTN_RIGHT);
        QTRY_VERIFY(taskMenu->property("opened").toBool());
        QTRY_VERIFY(activateCommand->isVisible() && activateCommand->width() > 0);
        input.click(menuPoint());
        QTRY_VERIFY(!popup->isVisible());
        QTRY_VERIFY(confirmedWindow(firstId).value("active").toBool());
        QTRY_VERIFY(!confirmedWindow(firstId).value("minimized").toBool());
        QVERIFY(confirmedWindow(secondId).value("minimized").toBool());
        services->applications()->setPinned("owode-launch-fixture.desktop", true);
        QCOMPARE(launched.count(), 2);
        QCOMPARE(manager->windows().size(), 2);
        QVERIFY(manager->activateWindow(firstId));
        QTRY_VERIFY(confirmedWindow(firstId).value("active").toBool());
        QTRY_COMPARE(manager->pendingRequests(), 0);
        QTRY_COMPARE(manager->activeWorkspace(), destination);
        // A Dock activation must raise the chosen instance, not only update its
        // active flag. Repeated clicks preserve the focused instance in a group.
        QVERIFY(services->launch("owode-launch-fixture.desktop"));
        QTRY_COMPARE(manager->pendingRequests(), 0);
        QTRY_COMPARE(manager->windows().last().toMap().value("id").toString(), firstId);
        QTRY_VERIFY(confirmedWindow(firstId).value("active").toBool());
        QCOMPARE(launched.count(), 2);
        QFile stateEvidence(m_output + "/live-window-state.json");
        QVERIFY(stateEvidence.open(QIODevice::WriteOnly));
        stateEvidence.write(
            QJsonDocument(
                QJsonObject{{"capabilities", QJsonObject::fromVariantMap(manager->capabilities())},
                            {"workspaces", QJsonArray::fromVariantList(manager->workspaces())},
                            {"windows", QJsonArray::fromVariantList(manager->windows())},
                            {"activeWorkspace", manager->activeWorkspace()},
                            {"pendingRequests", manager->pendingRequests()},
                            {"dockCount", services->dockApplications()->rowCount()}})
                .toJson());
        stateEvidence.close();
        QVERIFY(capture("native-live-workspace"));
        const auto firstDesktop = manager->workspaces().first().toMap().value("id").toString();
        QVERIFY(services->previewAction("move.1"));
        QTRY_COMPARE(confirmedWindow(firstId).value("workspaceId").toString(), firstDesktop);
        QVERIFY(services->previewAction("workspace.1"));
        QTRY_COMPARE(manager->activeWorkspace(), firstDesktop);
        QVERIFY(!services->previewAction("workspace.5"));
        QVERIFY(!services->previewAction("window.float")); // Already on an F workspace.
        QVERIFY(manager->activateWindow(firstId));
        QTRY_VERIFY(confirmedWindow(firstId).value("active").toBool());
        QTRY_VERIFY(autoHide->property("reveal").toReal() > 0.99);
        input.click(QPoint(qRound(applicationPoint.x()),
                           wallpaper->height() - dock->height() + qRound(applicationPoint.y())));
        QTRY_VERIFY(popup->isExposed() && choices->property("opened").toBool());
        QTRY_VERIFY((firstChoice = findItem(popup->contentItem(), "dockWindowChoice-" + firstId)));
        input.move(firstChoice->mapToScene(firstChoice->boundingRect().center()).toPoint());
        auto *closeChoice = findItem(popup->contentItem(), "dockWindowClose-" + firstId);
        QVERIFY(closeChoice);
        QTRY_VERIFY(closeChoice->isEnabled());
        input.click(closeChoice->mapToScene(closeChoice->boundingRect().center()).toPoint());
        QTRY_COMPARE(manager->windows().size(), 1);
        input.key(KEY_ESC);
        QTRY_VERIFY(!popup->isVisible());
        QVERIFY(services->dockApplications()
                    ->data(services->dockApplications()->index(0, 0),
                           klde::ApplicationModel::RunningRole)
                    .toBool());
        // With one remaining minimized window the same Dock button restores it
        // immediately, without opening a chooser or launching another process.
        QTRY_VERIFY(confirmedWindow(secondId).value("minimized").toBool());
        QTRY_VERIFY(autoHide->property("reveal").toReal() > 0.99);
        applicationButton =
            findApplicationItem(dock->contentItem(), "owode-launch-fixture.desktop");
        QVERIFY(applicationButton);
        const auto singlePoint = applicationButton->mapToScene(
            QPointF(applicationButton->width() / 2, applicationButton->height() / 2));
        input.click(QPoint(qRound(singlePoint.x()),
                           wallpaper->height() - dock->height() + qRound(singlePoint.y())));
        QTRY_VERIFY(confirmedWindow(secondId).value("active").toBool());
        QTRY_VERIFY(!confirmedWindow(secondId).value("minimized").toBool());
        QVERIFY(!choices->property("opened").toBool());
        QCOMPARE(launched.count(), 2);
        QVERIFY(manager->closeWindow(secondId));
        QTRY_VERIFY(manager->windows().isEmpty());
        QTRY_COMPARE(manager->pendingRequests(), 0);
        QTRY_VERIFY(!services->dockApplications()
                         ->data(services->dockApplications()->index(0, 0),
                                klde::ApplicationModel::RunningRole)
                         .toBool());
        services->applications()->setPinned("owode-launch-fixture.desktop", false);
        QTRY_COMPARE(services->dockApplications()->rowCount(), 0);
        QTRY_VERIFY(snapshot() && client().isEmpty());
        // A real normal window without catalog metadata still needs a Dock
        // entry, but must not become a persistently pinned fictional app.
        QProcess uncatalogued;
        uncatalogued.setProcessChannelMode(QProcess::ForwardedChannels);
        uncatalogued.start(QCoreApplication::applicationDirPath() + "/owode-native-test-client",
                           {"--state", m_output + "/uncatalogued-client.json", "--desktop-file",
                            "org.owode.UncataloguedFixture"});
        QVERIFY(uncatalogued.waitForStarted());
        QTRY_COMPARE(manager->windows().size(), 1);
        QTRY_COMPARE(services->dockApplications()->rowCount(), 1);
        const auto unknownWindow = manager->windows().first().toMap().value("id").toString();
        const auto unknownApp =
            services->dockApplications()
                ->data(services->dockApplications()->index(0, 0), klde::ApplicationModel::AppIdRole)
                .toString();
        QVERIFY(unknownApp.startsWith("class:"));
        QVERIFY(!services->applications()->canPin(unknownApp));
        QVERIFY(services->launch(unknownApp));
        QTRY_VERIFY(confirmedWindow(unknownWindow).value("active").toBool());
        QCOMPARE(launched.count(), 2);
        QVERIFY(manager->closeWindow(unknownWindow));
        QTRY_VERIFY(manager->windows().isEmpty());
        QTRY_COMPARE(services->dockApplications()->rowCount(), 0);
        QTRY_COMPARE(uncatalogued.state(), QProcess::NotRunning);
        QTRY_COMPARE(manager->pendingRequests(), 0);
        // Two accepted asynchronous commands must execute in request order,
        // even when the first requested state is already visible.
        QVERIFY(manager->activateWorkspace(destination));
        QVERIFY(manager->activateWorkspace(firstDesktop));
        QTRY_COMPARE(manager->pendingRequests(), 0);
        QTRY_COMPARE(manager->activeWorkspace(), firstDesktop);
        QVERIFY(wallpaper->isVisible() && dock->isVisible());
        if (qEnvironmentVariable("OWODE_NATIVE_APP_TESTS") == "1") {
            // Exercise shipped application executables and actual Wayland
            // pointer input. No fixed launcher or QWindow-only minimize state.
            const auto builds =
                QFileInfo(QCoreApplication::applicationDirPath() + "/../..").absoluteFilePath();
            for (const auto &name : {QString("files"), QString("calculator")}) {
                QProcess app;
                app.setProcessChannelMode(QProcess::ForwardedChannels);
                const auto binary = QDir::cleanPath(builds + "/" + name + "/bin/owode-" + name);
                QVERIFY2(QFile::exists(binary), qPrintable(binary));
                app.start(binary, name == "files" ? QStringList{m_output} : QStringList{});
                QVERIFY(app.waitForStarted());
                const auto finishApp = qScopeGuard([&] {
                    if (app.state() != QProcess::NotRunning) {
                        app.terminate();
                        app.waitForFinished(3000);
                    }
                });
                QTRY_COMPARE(manager->windows().size(), 1);
                const auto id = manager->windows().first().toMap().value("id").toString();
                QTRY_COMPARE(confirmedWindow(id).value("pid").toLongLong(), app.processId());
                QTRY_VERIFY(confirmedWindow(id).value("active").toBool());
                QTRY_COMPARE(services->dockApplications()->rowCount(), 1);
                const auto appId = services->dockApplications()
                                       ->data(services->dockApplications()->index(0, 0),
                                              klde::ApplicationModel::AppIdRole)
                                       .toString();
                const auto initialFrame = confirmedWindow(id).value("geometry").toRectF();
                const auto clickHeader = [&](int rightInset) {
                    const auto frame = confirmedWindow(id).value("geometry").toRectF();
                    input.click(
                        QPoint(qRound(frame.right() - rightInset), qRound(frame.top() + 26)));
                };
                QTest::qWait(200); // first client buffer and titlebar layout
                clickHeader(120);  // minimize
                QTRY_VERIFY(confirmedWindow(id).value("minimized").toBool());
                QTRY_COMPARE(services->dockApplications()->rowCount(), 1);
                QTRY_VERIFY(autoHide->property("reveal").toReal() > 0.99);
                auto *task = findApplicationItem(dock->contentItem(), appId);
                QVERIFY(task);
                const auto taskPoint =
                    task->mapToScene(QPointF(task->width() / 2, task->height() / 2));
                input.click(QPoint(qRound(taskPoint.x()),
                                   wallpaper->height() - dock->height() + qRound(taskPoint.y())));
                QTRY_VERIFY(confirmedWindow(id).value("active").toBool());
                QTRY_VERIFY(!confirmedWindow(id).value("minimized").toBool());
                QCOMPARE(confirmedWindow(id).value("pid").toLongLong(), app.processId());
                QVERIFY(capture("native-" + name + "-dock-restored"));
                clickHeader(76); // maximize
                QTRY_VERIFY(confirmedWindow(id).value("geometry").toRectF().width() >
                            initialFrame.width() + 100);
                QTest::qWait(100);
                clickHeader(76); // restore
                QTRY_VERIFY(qAbs(confirmedWindow(id).value("geometry").toRectF().width() -
                                 initialFrame.width()) < 3);
                QTest::qWait(100);
                clickHeader(32); // close
                QTRY_COMPARE(app.state(), QProcess::NotRunning);
                QCOMPARE(app.exitCode(), 0);
                QTRY_VERIFY(manager->windows().isEmpty());
                QTRY_COMPARE(services->dockApplications()->rowCount(), 0);
            }
        }
        if (qEnvironmentVariable("OWODE_WALLPAPER_PREVIEWS") == "1") {
            QVERIFY(services->settings()->setValue("appearance.paletteScheme", "expressive"));
            for (const auto &name : {QString("warm"), QString("cool")}) {
                QImage image(640, 400, QImage::Format_RGB32);
                QLinearGradient gradient(0, 0, 640, 400);
                gradient.setColorAt(0, name == "warm" ? QColor("#ffdab3") : QColor("#b9edff"));
                gradient.setColorAt(1, name == "warm" ? QColor("#ba294c") : QColor("#284ac2"));
                QPainter painter(&image);
                painter.fillRect(image.rect(), gradient);
                painter.end();
                const auto path = m_output + "/wallpaper-" + name + ".png";
                QVERIFY(image.save(path));
                QVERIFY(services->importWallpaperAddress(path));
                QTRY_VERIFY_WITH_TIMEOUT(!services->wallpaperTheme()->busy(), 15000);
                QVERIFY(services->wallpaperTheme()->error().isEmpty());
                QTRY_COMPARE(services->state()->value("appearance.wallpaper").toString(),
                             QString("custom"));
                for (const auto &theme : {QString("light"), QString("dark")}) {
                    QVERIFY(services->scenes()->customize("theme", theme));
                    QVERIFY(QMetaObject::invokeMethod(
                        root, "showView", Q_ARG(QString, QString("settings-appearance"))));
                    QTest::qWait(400);
                    QVERIFY(capture("native-wallpaper-" + name + "-" + theme));
                }
            }
        }
        if (qEnvironmentVariable("OWODE_WALLPAPER_PREVIEWS") == "1") {
            services->language()->setLocale("zh_CN");
            QVERIFY(services->state()->requestValue("appearance.wallpaper", "snow"));
            QVERIFY(services->settings()->setValue("appearance.paletteScheme", "auto"));
            QTRY_VERIFY_WITH_TIMEOUT(!services->wallpaperTheme()->busy(), 15000);
            for (const auto &theme : {QString("light"), QString("dark")}) {
                QVERIFY(services->scenes()->customize("theme", theme));
                QVERIFY(QMetaObject::invokeMethod(root, "showView",
                                                  Q_ARG(QString, QString("settings-appearance"))));
                QTest::qWait(400);
                QVERIFY(capture("native-settings-expressive-" + theme));
            }
        }
        QCOMPARE(warnings.count(), 0);
    }
    void manyPinnedApplicationsStayInsideTheNativeDock() {
        m_output = qEnvironmentVariable("OWODE_NATIVE_EVIDENCE");
        QStringList fixtures;
        for (int index = 0; index < 35; ++index) {
            const auto name = QStringLiteral("owode-overflow-%1.desktop").arg(index);
            QFile file(qEnvironmentVariable("XDG_DATA_HOME") + "/applications/" + name);
            QVERIFY(file.open(QIODevice::WriteOnly));
            file.write(QStringLiteral("[Desktop Entry]\nType=Application\nName=Dock App %1\n"
                                      "Exec=%2/owode-native-test-client\nIcon=folder\n")
                           .arg(index)
                           .arg(QCoreApplication::applicationDirPath())
                           .toUtf8());
            fixtures.append(name);
        }
        const auto cleanup = qScopeGuard([&] {
            for (const auto &name : fixtures)
                QFile::remove(qEnvironmentVariable("XDG_DATA_HOME") + "/applications/" + name);
        });
        QQmlApplicationEngine engine;
        engine.setProperty("owodeSystemApplications", true);
        engine.setProperty("owodeNativeWindowManager", true);
        engine.setInitialProperties({{"nativeSurfaceMode", true}, {"initialLocale", "en"}});
        engine.loadFromModule("KLDE.Shell", "Main");
        QCOMPARE(engine.rootObjects().size(), 1);
        auto *services = engine.singletonInstance<klde::ShellServices *>("KLDE.Backends", "Shell");
        QVERIFY(services);
        QTRY_VERIFY(services->desktopApplications()->ready());
        for (const auto &name : fixtures) {
            QTRY_VERIFY(services->applications()->canPin(name));
            services->applications()->setPinned(name, true);
        }
        QTRY_COMPARE(services->dockApplications()->rowCount(), fixtures.size());
        auto *window = findWindow("nativeDockSurface");
        QVERIFY(window);
        auto *dock = findItem(window->contentItem(), "dock");
        auto *viewport = findItem(window->contentItem(), "dockViewport");
        QVERIFY(dock && viewport);
        QTRY_VERIFY(window->isExposed());
        QVERIFY(dock->width() <= window->width() - 32);
        QTRY_VERIFY(viewport->property("contentWidth").toReal() > viewport->width());
        QCOMPARE(viewport->x(), 16.0);
        QCOMPARE(viewport->x() + viewport->width(), dock->width() - 16.0);
        auto *firstItem = findApplicationItem(window->contentItem(), fixtures.first());
        auto *lastItem = findApplicationItem(window->contentItem(), fixtures.last());
        QVERIFY(firstItem && lastItem);
        QTRY_VERIFY(firstItem->opacity() > 0.99 && lastItem->opacity() > 0.99);
        QSignalSpy frame(window, &QQuickWindow::frameSwapped);
        window->update();
        QTRY_VERIFY(!frame.isEmpty());
        QVERIFY(capture("native-dock-overflow"));
        viewport->setProperty("contentX",
                              viewport->property("contentWidth").toReal() - viewport->width());
        frame.clear();
        window->update();
        QTRY_VERIFY(!frame.isEmpty());
        QVERIFY(capture("native-dock-overflow-end"));
        for (const auto &name : fixtures)
            services->applications()->setPinned(name, false);
    }
    void workspaceAndLauncherShortcutsWhileAnotherApplicationHasFocus() {
        const auto previous = qgetenv("OWODE_MANAGED_SESSION");
        qputenv("OWODE_MANAGED_SESSION", "1");
        const auto restore = qScopeGuard([&] {
            if (previous.isNull())
                qunsetenv("OWODE_MANAGED_SESSION");
            else
                qputenv("OWODE_MANAGED_SESSION", previous);
        });
        QQmlApplicationEngine engine;
        engine.setProperty("owodeSystemApplications", true);
        engine.setProperty("owodeNativeWindowManager", true);
        engine.setProperty("owodeManagedSession", true);
        engine.setInitialProperties({{"nativeSurfaceMode", true}, {"initialLocale", "en"}});
        engine.loadFromModule("KLDE.Shell", "Main");
        QCOMPARE(engine.rootObjects().size(), 1);
        auto *services = engine.singletonInstance<klde::ShellServices *>("KLDE.Backends", "Shell");
        QVERIFY(services && services->session()->enableManagedSession());
        auto *manager = services->windowManager();
        QTRY_VERIFY_WITH_TIMEOUT(manager->capabilities().value("available").toBool(), 15000);
        const auto workspaces = manager->workspaces();
        QVERIFY(workspaces.size() >= 2 && workspaces.size() < 9);
        const auto first = workspaces.at(0).toMap().value("id").toString();
        const auto second = workspaces.at(1).toMap().value("id").toString();
        if (manager->activeWorkspace() != first)
            QVERIFY(manager->activateWorkspace(first));
        QTRY_COMPARE(manager->activeWorkspace(), first);
        QProcess application;
        const auto state = m_output + "/super-client.json";
        application.start(QCoreApplication::applicationDirPath() + "/owode-native-test-client",
                          {"--state", state});
        QVERIFY(application.waitForStarted());
        const auto stop = qScopeGuard([&] {
            application.terminate();
            application.waitForFinished(3000);
        });
        QTRY_VERIFY(readObject(state).value("active").toBool());
        auto *launcher = engine.rootObjects().first()->findChild<QObject *>("launcher");
        auto *popup = findWindow("nativePopupSurface");
        QVERIFY(launcher && popup);
        QSignalSpy requested(services, &klde::ShellServices::launcherRequested);
        const auto client = [&] {
            for (const auto &entry : manager->windows()) {
                auto window = entry.toMap();
                if (window.value("pid").toLongLong() == application.processId())
                    return window;
            }
            return QVariantMap{};
        };
        const auto superNumber = [this](uint32_t code, bool shift = false) {
            m_input->key(KEY_LEFTMETA, true);
            if (shift)
                m_input->key(KEY_LEFTSHIFT, true);
            m_input->key(code);
            if (shift)
                m_input->key(KEY_LEFTSHIFT, false);
            m_input->key(KEY_LEFTMETA, false);
        };
        QTRY_VERIFY(client().value("active").toBool());
        superNumber(KEY_2, true);
        QTRY_COMPARE(client().value("workspaceId").toString(), second);
        QCOMPARE(manager->activeWorkspace(), first);
        superNumber(KEY_2);
        QTRY_COMPARE(manager->activeWorkspace(), second);
        QTRY_VERIFY(client().value("active").toBool());
        superNumber(KEY_1);
        QTRY_COMPARE(manager->activeWorkspace(), first);
        superNumber(KEY_2);
        QTRY_COMPARE(manager->activeWorkspace(), second);
        QTRY_VERIFY(client().value("active").toBool());
        superNumber(KEY_9);
        QTest::qWait(100);
        QCOMPARE(manager->activeWorkspace(), second);
        QCOMPARE(client().value("workspaceId").toString(), second);
        QCOMPARE(requested.count(), 0);
        m_input->key(KEY_LEFTMETA, true);
        m_input->key(KEY_A);
        m_input->key(KEY_LEFTMETA, false);
        QTest::qWait(150);
        QCOMPARE(requested.count(), 0);
        QVERIFY(!launcher->property("opened").toBool());
        m_input->key(KEY_LEFTMETA);
        QTRY_VERIFY(launcher->property("opened").toBool() && popup->isExposed());
        QTRY_COMPARE(requested.count(), 1);
        m_input->key(KEY_LEFTMETA);
        QTRY_VERIFY(!launcher->property("opened").toBool() && !popup->isVisible());
        QCOMPARE(requested.count(), 2);
    }
    void classicTilingHonorsUnequalClientMinimumSizes_data() {
        QTest::addColumn<QSize>("firstMinimum");
        QTest::addColumn<QSize>("secondMinimum");
        QTest::addColumn<bool>("sideBySide");
        QTest::addColumn<bool>("xwayland");
        QTest::newRow("unequal-widths") << QSize(1050, 580) << QSize(320, 580) << true << false;
        QTest::newRow("unequal-heights") << QSize(900, 620) << QSize(900, 240) << false << false;
        if (!qEnvironmentVariableIsEmpty("OWODE_NATIVE_XWAYLAND_DISPLAY"))
            QTest::newRow("xwayland-and-wayland")
                << QSize(1050, 580) << QSize(320, 580) << true << true;
    }
    void classicTilingHonorsUnequalClientMinimumSizes() {
        QFETCH(QSize, firstMinimum);
        QFETCH(QSize, secondMinimum);
        QFETCH(bool, sideBySide);
        QFETCH(bool, xwayland);
        klde::KWinWindowManagerBackend manager;
        manager.start();
        QTRY_VERIFY(manager.capabilities().value("available").toBool());
        const auto workspace = manager.activeWorkspace();
        QVERIFY(manager.setWorkspaceLayout(workspace, klde::WindowManagerBackend::Floating));

        const auto executable =
            QCoreApplication::applicationDirPath() + "/owode-native-test-client";
        QProcess first;
        QProcess second;
        const auto cleanup = qScopeGuard([&] {
            manager.setWorkspaceLayout(workspace, klde::WindowManagerBackend::Floating);
            for (auto *process : {&first, &second}) {
                if (process->state() != QProcess::NotRunning) {
                    process->terminate();
                    if (!process->waitForFinished(2000)) {
                        process->kill();
                        process->waitForFinished(2000);
                    }
                }
            }
        });
        const QString scenario = QString::fromLatin1(QTest::currentDataTag());
        const auto firstState = m_output + "/" + scenario + "-first.json";
        const auto secondState = m_output + "/" + scenario + "-second.json";
        QFile::remove(firstState);
        QFile::remove(secondState);
        if (xwayland) {
            auto env = QProcessEnvironment::systemEnvironment();
            env.insert("QT_QPA_PLATFORM", "xcb");
            env.insert("DISPLAY", qEnvironmentVariable("OWODE_NATIVE_XWAYLAND_DISPLAY"));
            env.insert("XAUTHORITY", qEnvironmentVariable("OWODE_NATIVE_XWAYLAND_XAUTHORITY"));
            first.setProcessEnvironment(env);
        }
        const auto startClient = [&](QProcess &process, const QString &state,
                                     const QSize &minimum) {
            process.start(executable,
                          {"--state", state, "--minimum-size",
                           QStringLiteral("%1x%2").arg(minimum.width()).arg(minimum.height())});
            return process.waitForStarted();
        };
        QVERIFY(startClient(first, firstState, firstMinimum));
        QVERIFY(startClient(second, secondState, secondMinimum));
        QTRY_COMPARE(readObject(firstState).value("platform").toString(),
                     xwayland ? QStringLiteral("xcb") : QStringLiteral("wayland"));
        QTRY_COMPARE(readObject(secondState).value("platform").toString(),
                     QStringLiteral("wayland"));
        if (xwayland)
            QCOMPARE(readObject(firstState).value("x11Display").toString(),
                     qEnvironmentVariable("OWODE_NATIVE_XWAYLAND_DISPLAY"));

        const auto window = [&manager](qint64 pid) -> QVariantMap {
            for (const auto &entry : manager.windows()) {
                const auto data = entry.toMap();
                if (data.value("pid").toLongLong() == pid)
                    return data;
            }
            return {};
        };
        QTRY_VERIFY(!window(first.processId()).isEmpty() && !window(second.processId()).isEmpty());
        const auto frame = [&window](const QProcess &process) {
            return window(process.processId()).value("geometry").toRectF();
        };
        const auto firstId = window(first.processId()).value("id").toString();
        QVERIFY(manager.activateWindow(firstId));
        QTRY_VERIFY(window(first.processId()).value("active").toBool());
        const auto initialFirst = frame(first);
        const auto initialSecond = frame(second);
        QVERIFY(manager.setWorkspaceLayout(workspace, klde::WindowManagerBackend::ClassicTiling));
        QTRY_COMPARE(window(first.processId()).value("layout").toInt(),
                     int(klde::WindowManagerBackend::ClassicTiling));
        QTRY_COMPARE(window(second.processId()).value("layout").toInt(),
                     int(klde::WindowManagerBackend::ClassicTiling));
        QTRY_VERIFY([&] {
            const auto one = frame(first);
            const auto two = frame(second);
            return !one.intersects(two) &&
                   (sideBySide ? one.top() == two.top() && one.height() == two.height()
                               : one.left() == two.left() && one.width() == two.width());
        }());
        const QRectF output(QGuiApplication::primaryScreen()->geometry());
        QVERIFY(output.contains(frame(first)) && output.contains(frame(second)));
        QVERIFY(frame(first).width() >= firstMinimum.width());
        QVERIFY(frame(first).height() >= firstMinimum.height());
        QVERIFY(frame(second).width() >= secondMinimum.width());
        QVERIFY(frame(second).height() >= secondMinimum.height());
        QCOMPARE(window(first.processId()).value("workspaceId").toString(), workspace);
        QCOMPARE(window(second.processId()).value("workspaceId").toString(), workspace);
        QVERIFY(window(first.processId()).value("active").toBool());
        QVERIFY(capture("native-classic-" + scenario));
        if (xwayland) {
            auto bus = QDBusConnection::sessionBus();
            QVERIFY(bus.registerService("org.owode.NativeAudit"));
            const auto audit = qScopeGuard([&] {
                bus.unregisterObject("/Audit");
                bus.unregisterService("org.owode.NativeAudit");
            });
            QVERIFY(bus.registerObject("/Audit", this, QDBusConnection::ExportAllSlots));
            const auto tiledFrame = frame(first);
            QVERIFY(snapshot("maximize", firstId));
            QTRY_VERIFY(frame(first).width() > output.width() * 0.95);
            QTest::qWait(400); // Let the queued geometry reflow finish.
            QVERIFY(frame(first).width() > output.width() * 0.95);
            QVERIFY(window(first.processId()).value("active").toBool());
            QVERIFY(capture("native-classic-xwayland-maximized"));
            QVERIFY(snapshot("restore", firstId));
            QTRY_COMPARE(frame(first), tiledFrame);
        }
        QVERIFY(manager.setWorkspaceLayout(workspace, klde::WindowManagerBackend::Floating));
        QTRY_COMPARE(window(first.processId()).value("layout").toInt(),
                     int(klde::WindowManagerBackend::Floating));
        QTRY_COMPARE(frame(first), initialFirst);
        QTRY_COMPARE(frame(second), initialSecond);
        QVERIFY(window(first.processId()).value("active").toBool());
        QCOMPARE(window(first.processId()).value("workspaceId").toString(), workspace);
        QCOMPARE(window(second.processId()).value("workspaceId").toString(), workspace);
        if (xwayland) {
            QVERIFY(manager.closeWindow(firstId));
            QTRY_COMPARE(first.state(), QProcess::NotRunning);
            QVERIFY(second.state() == QProcess::Running);
        }
    }
    void mixedScaleTracksExternalChanges() {
        if (qEnvironmentVariable("OWODE_NATIVE_SCALE_AUDIT") != "1")
            QSKIP("Run with OWODE_NATIVE_SCALE_AUDIT=1 for two real nested outputs");
        QVERIFY(!qEnvironmentVariableIsEmpty("OWODE_NATIVE_XWAYLAND_DISPLAY"));
        QCOMPARE(qEnvironmentVariable("DISPLAY"),
                 qEnvironmentVariable("OWODE_NATIVE_XWAYLAND_DISPLAY"));
        QCOMPARE(QGuiApplication::screens().size(), 2);

        QQmlApplicationEngine engine;
        engine.setProperty("owodeSystemApplications", true);
        engine.setProperty("owodeNativeWindowManager", true);
        engine.setInitialProperties({{"nativeSurfaceMode", true}, {"initialLocale", "en"}});
        engine.loadFromModule("KLDE.Shell", "Main");
        QCOMPARE(engine.rootObjects().size(), 1);
        auto *services = engine.singletonInstance<klde::ShellServices *>("KLDE.Backends", "Shell");
        QVERIFY(services);
        auto *scaling = services->displayScale();
        QTRY_VERIFY(scaling->available() && !scaling->busy());
        const auto outputs = scaling->outputs();
        QCOMPARE(outputs.size(), 2);
        const auto changed = outputs.last().toMap();
        const auto target = changed.value("name").toString();
        const auto other = outputs.first().toMap().value("name").toString();
        QCOMPARE(scaling->scaleFor(target), 1.0);
        QCOMPARE(scaling->scaleFor(other), 1.0);
        QScreen *targetScreen = nullptr;
        QScreen *otherScreen = nullptr;
        for (auto *screen : QGuiApplication::screens()) {
            if (screen->name() == target)
                targetScreen = screen;
            else if (screen->name() == other)
                otherScreen = screen;
        }
        QVERIFY(targetScreen && otherScreen);
        const auto originalWidth = targetScreen->geometry().width();

        const auto readLegacyDpi = [] {
            QProcess query;
            query.start("xrdb", {"-query"});
            if (!query.waitForFinished(2000) || query.exitCode() != 0)
                return -1;
            const QRegularExpression field(QStringLiteral(R"((?:^|\n)Xft\.dpi:\s*(\d+))"));
            const auto matched = field.match(QString::fromUtf8(query.readAllStandardOutput()));
            return matched.hasMatch() ? matched.captured(1).toInt() : -1;
        };
        QTRY_COMPARE(readLegacyDpi(), 96);

        const auto id = changed.value("id").toInt();
        const auto applyExternally = [id](const QString &fraction) {
            return QProcess::execute(
                       "kscreen-doctor",
                       {QStringLiteral("output.%1.scale.%2").arg(id).arg(fraction)}) == 0;
        };
        QVERIFY(applyExternally("1.5"));
        QTRY_VERIFY(targetScreen->geometry().width() < originalWidth);
        QTRY_COMPARE(scaling->scaleFor(target), 1.5);
        QCOMPARE(scaling->scaleFor(other), 1.0);
        QTRY_COMPARE(readLegacyDpi(), 144);
        const auto scaledWidth = targetScreen->geometry().width();

        const auto clientState = m_output + "/mixed-scale-client.json";
        QFile::remove(clientState);
        m_input->move(otherScreen->geometry().center());
        QProcess client;
        client.start(QCoreApplication::applicationDirPath() + "/owode-native-test-client",
                     {"--state", clientState});
        QVERIFY(client.waitForStarted());
        const auto cleanup = qScopeGuard([&] {
            client.terminate();
            if (!client.waitForFinished(2000)) {
                client.kill();
                client.waitForFinished(2000);
            }
        });
        const auto window = [&] {
            for (const auto &entry : services->windowManager()->windows()) {
                const auto data = entry.toMap();
                if (data.value("pid").toLongLong() == client.processId())
                    return data;
            }
            return QVariantMap{};
        };
        QTRY_COMPARE(window().value("output").toString(), other);
        QTRY_VERIFY(window().value("active").toBool());
        QTRY_COMPARE(readObject(clientState).value("platform").toString(),
                     QStringLiteral("wayland"));
        QTRY_COMPARE(readObject(clientState).value("devicePixelRatio").toDouble(), 1.0);
        const auto initialFrame = window().value("geometry").toRectF();
        const auto workspace = window().value("workspaceId");
        m_input->move(initialFrame.center().toPoint());
        m_input->key(KEY_LEFTMETA, true);
        m_input->button(true);
        m_input->move(targetScreen->geometry().center());
        QTest::qWait(100); // Allow KWin's interactive move to settle before release.
        m_input->button(false);
        m_input->key(KEY_LEFTMETA, false);
        QTRY_COMPARE(window().value("output").toString(), target);
        QTRY_COMPARE(readObject(clientState).value("devicePixelRatio").toDouble(), 1.5);
        QCOMPARE(window().value("geometry").toRectF().size(), initialFrame.size());
        QCOMPARE(window().value("workspaceId"), workspace);
        QVERIFY(window().value("active").toBool());

        QVERIFY(scaling->apply(target, 125));
        QTRY_VERIFY(scaling->pendingConfirmation() && !scaling->busy());
        QTRY_COMPARE(readLegacyDpi(), 120);
        scaling->revert();
        QTRY_VERIFY(!scaling->pendingConfirmation() && !scaling->busy());
        QCOMPARE(scaling->scaleFor(target), 1.5);
        QTRY_COMPARE(readLegacyDpi(), 144);

        QVERIFY(applyExternally("1"));
        QTRY_COMPARE(targetScreen->geometry().width(), originalWidth);
        QTRY_COMPARE(scaling->scaleFor(target), 1.0);
        QTRY_COMPARE(readLegacyDpi(), 96);
        QCOMPARE(scaling->outputs().size(), 2);
        QFile evidence(m_output + "/mixed-scale.json");
        QVERIFY(evidence.open(QIODevice::WriteOnly));
        evidence.write(
            QJsonDocument(QJsonObject{{"changedOutput", target},
                                      {"otherOutput", other},
                                      {"otherScale", 1.0},
                                      {"outputScales", QJsonArray{1.0, 1.5, 1.25, 1.5, 1.0}},
                                      {"xwaylandDpi", QJsonArray{96, 144, 120, 144, 96}},
                                      {"waylandClientDprAfterMove", 1.5},
                                      {"originalLogicalWidth", originalWidth},
                                      {"scaledLogicalWidth", scaledWidth}})
                .toJson());
    }
    void screenshotShortcutWorksWhileAnotherApplicationHasFocus() {
        klde::KWinWindowManagerBackend manager;
        manager.start();
        QTRY_VERIFY_WITH_TIMEOUT(manager.capabilities().value("available").toBool(), 15000);
        QProcess application;
        application.start(
            QCoreApplication::applicationDirPath() + "/owode-native-test-client",
            {"--state", qEnvironmentVariable("OWODE_NATIVE_EVIDENCE") + "/shortcut-client.json"});
        QVERIFY(application.waitForStarted());
        const auto cleanup = qScopeGuard([&] {
            const QDBusReply<uint> spectacle =
                QDBusConnection::sessionBus().interface()->servicePid("org.kde.Spectacle");
            if (spectacle.isValid() && spectacle.value() > 1)
                ::kill(spectacle.value(), SIGTERM);
            application.terminate();
            application.waitForFinished(3000);
        });
        QTRY_VERIFY(!manager.windows().isEmpty());
        QTRY_VERIFY(manager.windows().last().toMap().value("active").toBool());
        QSignalSpy shortcut(&manager, &klde::KWinWindowManagerBackend::nativeShortcutActivated);
        const auto executable =
            QFileInfo(QStandardPaths::findExecutable("spectacle")).canonicalFilePath();
        QVERIFY(!executable.isEmpty());
        const auto spectaclePid = [&executable]() -> qint64 {
            for (const auto &entry : QDir("/proc").entryList(QDir::Dirs | QDir::NoDotAndDotDot)) {
                bool numeric = false;
                const auto pid = entry.toLongLong(&numeric);
                if (numeric &&
                    QFileInfo("/proc/" + entry + "/exe").canonicalFilePath() == executable)
                    return pid;
            }
            return 0;
        };
        QVERIFY(spectaclePid() == 0);
        m_input->key(KEY_SYSRQ);
        // The distribution's Spectacle desktop entry owns Print through KGlobalAccel.
        // QPainter cannot export compositor pixels. Observe real execution even
        // if Spectacle exits early for that backend; hardware export is separate.
        QElapsedTimer started;
        started.start();
        qint64 screenshotPid = 0;
        while (screenshotPid == 0 && started.elapsed() < 5000) {
            screenshotPid = spectaclePid();
            QTest::qWait(5);
        }
        QVERIFY(screenshotPid > 1);
        QFile evidence(qEnvironmentVariable("OWODE_NATIVE_EVIDENCE") + "/screenshot-shortcut.json");
        QVERIFY(evidence.open(QIODevice::WriteOnly));
        evidence.write(QJsonDocument(QJsonObject{{"trigger", "Print"},
                                                 {"program", executable},
                                                 {"pid", screenshotPid},
                                                 {"imageExportTested", false}})
                           .toJson());
        evidence.close();
        m_input->key(KEY_LEFTMETA, true);
        m_input->key(KEY_SPACE);
        m_input->key(KEY_LEFTMETA, false);
        QTRY_COMPARE(shortcut.count(), 1);
        QCOMPARE(shortcut.last().first().toString(), QString("launcher"));
    }
};

QTEST_MAIN(NativeSessionTest)
#include "test_native_session.moc"
