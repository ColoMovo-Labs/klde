// SPDX-License-Identifier: GPL-3.0-or-later
#include "../common/IconTheme.h"
#include "FilesController.h"
#include <QApplication>
#include <QCommandLineParser>
#include <QDir>
#include <QIcon>
#include <QImage>
#include <QPainter>
#include <QQmlApplicationEngine>
#include <QQuickImageProvider>
#include <QQuickStyle>
#include <QQuickWindow>
#include <QTimer>
#include <QtQml/QQmlExtensionPlugin>

Q_IMPORT_QML_PLUGIN(OwoFilesPlugin)

class FileIcons final : public QQuickImageProvider {
  public:
    FileIcons() : QQuickImageProvider(QQuickImageProvider::Image) {}
    QImage requestImage(const QString &id, QSize *size, const QSize &requested) override {
        const int extent = qBound(16, requested.width() > 0 ? requested.width() : 32, 128);
        const auto name = QUrl::fromPercentEncoding(id.toUtf8());
        const auto icon = QIcon::fromTheme(name);
        if (!icon.isNull()) {
            const auto image = icon.pixmap(extent, extent).toImage();
            if (size)
                *size = image.size();
            return image;
        }
        QImage image(extent, extent, QImage::Format_ARGB32_Premultiplied);
        image.fill(Qt::transparent);
        QPainter painter(&image);
        painter.setRenderHint(QPainter::Antialiasing);
        painter.setPen(Qt::NoPen);
        const bool folder = name.contains("folder") || name.contains("home");
        painter.setBrush(folder ? QColor("#7ebcde") : QColor("#becbda"));
        painter.drawRoundedRect(QRectF(extent * .12, extent * .2, extent * .76, extent * .68),
                                extent * .08, extent * .08);
        painter.setBrush(QColor("#e6f2fb"));
        painter.drawRoundedRect(QRectF(extent * .24, extent * .34, extent * .48, extent * .08), 1,
                                1);
        if (size)
            *size = image.size();
        return image;
    }
};

int main(int argc, char **argv) {
    QApplication app(argc, argv);
    owode::configureIconTheme();
    app.setApplicationName("owode-files");
    app.setOrganizationName("owoDE");
    app.setDesktopFileName("org.owode.Files");
    QQuickStyle::setStyle("Basic");
    QCommandLineParser parser;
    parser.setApplicationDescription(
        "owoDE Files — Lingmo navigation adaptation with KIO file services");
    parser.addHelpOption();
    parser.addPositionalArgument("folders", "Local folders to open in separate tabs", "[folders…]");
    parser.addOptions(
        {{"dark", "Override with dark appearance"},
         {"light", "Override with light appearance"},
         {"locale", "Override language: en or zh_CN", "locale"},
         {"wallpaper", "Override palette: snow, abstract, quiet or kemono", "wallpaper"},
         {"smoke-test", "Validate the first folder, capture and exit"},
         {"compact", "Use a compact window for the smoke test"},
         {"capture", "Smoke-test PNG destination", "path"}});
    parser.process(app);
    if ((parser.isSet("dark") && parser.isSet("light")) ||
        (parser.isSet("locale") && !QStringList{"en", "zh_CN"}.contains(parser.value("locale"))) ||
        (parser.isSet("wallpaper") &&
         !QStringList{"snow", "abstract", "quiet", "kemono"}.contains(parser.value("wallpaper"))) ||
        ((parser.isSet("capture") || parser.isSet("compact")) && !parser.isSet("smoke-test")))
        return 1;
    if (parser.isSet("dark") || parser.isSet("light"))
        app.setProperty("owodeDark", parser.isSet("dark"));
    if (parser.isSet("locale"))
        app.setProperty("owodeLocale", parser.value("locale"));
    if (parser.isSet("wallpaper"))
        app.setProperty("owodeWallpaper", parser.value("wallpaper"));
    QStringList paths;
    for (const auto &input : parser.positionalArguments()) {
        const auto url =
            owode::FolderPage::resolve(input, QUrl::fromLocalFile(QDir::currentPath()));
        if (url.isEmpty())
            return 1;
        paths.append(url.toString(QUrl::FullyEncoded));
    }
    app.setProperty("owodeFilePaths", paths);
    bool warnings = false;
    QQmlApplicationEngine engine;
    engine.addImageProvider("fileicons", new FileIcons);
    QObject::connect(&engine, &QQmlApplicationEngine::warnings, &app, [&] { warnings = true; });
    engine.loadFromModule("OwoDE.Files", "Main");
    if (engine.rootObjects().size() != 1)
        return 1;
    auto *window = qobject_cast<QQuickWindow *>(engine.rootObjects().first());
    if (!window)
        return 1;
    if (parser.isSet("compact"))
        window->resize(640, 480);
    if (parser.isSet("smoke-test")) {
        auto *controller =
            engine.singletonInstance<owode::FilesController *>("OwoDE.Files", "Files");
        auto *page = controller->currentFolder();
        QTimer capture;
        capture.setSingleShot(true);
        capture.setInterval(250);
        QObject::connect(&capture, &QTimer::timeout, &app, [&] {
            const auto frame = window->grabWindow();
            const auto output = parser.value("capture");
            app.exit(!warnings && !page->loading() && page->error().isEmpty() && !frame.isNull() &&
                             (output.isEmpty() || frame.save(output))
                         ? 0
                         : 1);
        });
        QObject::connect(page, &owode::FolderPage::ready, &capture, [&] { capture.start(); });
        if (!page->loading())
            capture.start();
        QTimer::singleShot(15000, &app, [&] { app.exit(1); });
        return app.exec();
    }
    return app.exec();
}
