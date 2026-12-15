// SPDX-License-Identifier: GPL-3.0-or-later
#include "../apps/common/AppAppearance.h"
#include "settings/ShellSettings.h"
#include "theme/MaterialPalette.h"
#include "theme/WallpaperTheme.h"
#include <QBuffer>
#include <QFile>
#include <QJsonDocument>
#include <QSettings>
#include <QSignalSpy>
#include <QTcpServer>
#include <QTcpSocket>
#include <QTemporaryDir>
#include <QtTest>
#include <cmath>

namespace {
double luminance(const QColor &color) {
    const auto linear = [](double value) {
        return value <= 0.04045 ? value / 12.92 : std::pow((value + 0.055) / 1.055, 2.4);
    };
    return 0.2126 * linear(color.redF()) + 0.7152 * linear(color.greenF()) +
           0.0722 * linear(color.blueF());
}
double contrast(const QString &a, const QString &b) {
    const auto x = luminance(QColor(a)), y = luminance(QColor(b));
    return (std::max(x, y) + 0.05) / (std::min(x, y) + 0.05);
}
QByteArray png(const QColor &color) {
    QImage image(96, 96, QImage::Format_RGB32);
    image.fill(color);
    QByteArray bytes;
    QBuffer buffer(&bytes);
    buffer.open(QIODevice::WriteOnly);
    image.save(&buffer, "PNG");
    return bytes;
}
} // namespace
class WallpaperThemeTest : public QObject {
    Q_OBJECT
  private slots:
    void schemesPreserveTextContrast() {
        for (const auto &variant : klde::MaterialPalette::schemes()) {
            for (QRgb seed :
                 {qRgb(225, 40, 80), qRgb(20, 100, 210), qRgb(10, 150, 60), qRgb(128, 128, 128)}) {
                for (bool dark : {false, true}) {
                    const auto p = klde::MaterialPalette::fromSeed(seed, variant, dark);
                    for (const auto &color : p)
                        QVERIFY(QColor(color.toString()).isValid());
                    QVERIFY2(contrast(p.value("primary").toString(),
                                      p.value("onPrimary").toString()) >= 4.45,
                             qPrintable(variant));
                    QVERIFY2(contrast(p.value("surface").toString(),
                                      p.value("textPrimary").toString()) >= 4.5,
                             qPrintable(variant));
                }
            }
        }
        QImage gray(32, 32, QImage::Format_RGB32);
        gray.fill(Qt::gray);
        QCOMPARE(klde::MaterialPalette::fromImage(gray, "auto").scheme, QString("neutral"));
    }
    void importsAnOwnedCopyAndPublishesToApplications() {
        QTemporaryDir directory;
        const auto original = directory.filePath("original.png");
        QFile input(original);
        QVERIFY(input.open(QIODevice::WriteOnly));
        input.write(png(QColor("#d43b61")));
        input.close();
        klde::WallpaperTheme theme;
        QVERIFY(!theme.importImage(QUrl::fromLocalFile(original), "auto"));
        const auto config = directory.filePath("config");
        theme.configure(config, directory.filePath("images"));
        owode::AppAppearance appearance(nullptr, config);
        QSignalSpy imported(&theme, &klde::WallpaperTheme::imported);
        QVERIFY(theme.importImage(QUrl::fromLocalFile(original), "expressive"));
        QTRY_COMPARE_WITH_TIMEOUT(imported.size(), 1, 15000);
        QVERIFY(!theme.busy());
        QVERIFY(theme.error().isEmpty());
        const auto owned = imported.first().first().toUrl();
        QVERIFY(QFile::exists(owned.toLocalFile()));
        QVERIFY(QFile::remove(original));
        QCOMPARE(theme.effectiveScheme(), QString("expressive"));
        QTRY_COMPARE(appearance.palette().value("primary"), theme.light().value("primary"));
        QSettings lock(config + "/lockscreen.conf", QSettings::IniFormat);
        lock.setValue("Appearance/darkMode", true);
        lock.sync();
        QTRY_COMPARE(appearance.palette().value("primary"), theme.dark().value("primary"));
        QVERIFY(QFile::exists(config + "/theme.json"));
    }
    void onlyLatestImageBecomesCurrent() {
        QTemporaryDir directory;
        const auto a = directory.filePath("blue.png"), b = directory.filePath("red.png");
        for (const auto &entry :
             {qMakePair(a, QColor("#2466d0")), qMakePair(b, QColor("#df3044"))}) {
            QFile file(entry.first);
            QVERIFY(file.open(QIODevice::WriteOnly));
            file.write(png(entry.second));
        }
        klde::WallpaperTheme theme;
        theme.configure(directory.filePath("config"), directory.filePath("images"));
        QSignalSpy imported(&theme, &klde::WallpaperTheme::imported);
        QVERIFY(theme.importImage(QUrl::fromLocalFile(a), "tonal-spot"));
        QVERIFY(theme.importImage(QUrl::fromLocalFile(b), "tonal-spot"));
        QTRY_COMPARE_WITH_TIMEOUT(imported.size(), 1, 15000);
        const QColor seed(theme.seed());
        QVERIFY(seed.red() > 150 && seed.blue() < 130);
    }
    void cancelledDownloadAndInvalidImageKeepCurrentTheme() {
        QTemporaryDir directory;
        const auto original = directory.filePath("original.png");
        QFile file(original);
        QVERIFY(file.open(QIODevice::WriteOnly));
        file.write(png(QColor("#125fac")));
        file.close();
        klde::WallpaperTheme theme;
        theme.configure(directory.filePath("config"), directory.filePath("images"));
        QSignalSpy imported(&theme, &klde::WallpaperTheme::imported);
        QVERIFY(theme.importImage(QUrl::fromLocalFile(original), "tonal-spot"));
        QTRY_COMPARE_WITH_TIMEOUT(imported.size(), 1, 15000);
        const auto previous = theme.light();
        QTcpServer server;
        QVERIFY(server.listen(QHostAddress::LocalHost));
        QVERIFY(theme.importImage(
            QUrl(QString("http://127.0.0.1:%1/hang").arg(server.serverPort())), "auto"));
        QTRY_VERIFY(server.hasPendingConnections());
        auto *socket = server.nextPendingConnection();
        theme.cancel();
        socket->deleteLater();
        QVERIFY(!theme.busy());
        QCOMPARE(imported.size(), 1);
        QCOMPARE(theme.light(), previous);
        QFile invalid(directory.filePath("invalid.png"));
        QVERIFY(invalid.open(QIODevice::WriteOnly));
        invalid.write("not an image");
        invalid.close();
        QVERIFY(theme.importImage(QUrl::fromLocalFile(invalid.fileName()), "auto"));
        QTRY_VERIFY_WITH_TIMEOUT(!theme.busy(), 15000);
        QCOMPARE(theme.error(), QString("unsupported-image"));
        QCOMPARE(theme.light(), previous);
        QCOMPARE(imported.size(), 1);
    }
    void cancelledSelectionCanBeRetried() {
        QTemporaryDir directory;
        const auto original = directory.filePath("original.png");
        QFile file(original);
        QVERIFY(file.open(QIODevice::WriteOnly));
        file.write(png(QColor("#125fac")));
        file.close();
        klde::WallpaperTheme theme;
        theme.configure(directory.filePath("config"), directory.filePath("images"));
        const auto url = QUrl::fromLocalFile(original);
        theme.select("custom", url, "vibrant");
        theme.cancel();
        QVERIFY(!theme.busy());
        theme.select("custom", url, "vibrant");
        QTRY_VERIFY_WITH_TIMEOUT(!theme.busy(), 15000);
        QVERIFY(theme.error().isEmpty());
        QCOMPARE(theme.effectiveScheme(), QString("vibrant"));
    }
    void downloadsOnlyAfterRequestAndKeepsAnOfflineCopy() {
        QTemporaryDir directory;
        QTcpServer server;
        QVERIFY(server.listen(QHostAddress::LocalHost));
        int requests = 0;
        const auto image = png(QColor("#28945a"));
        connect(&server, &QTcpServer::newConnection, this, [&] {
            auto *socket = server.nextPendingConnection();
            connect(socket, &QTcpSocket::readyRead, socket, [&, socket] {
                const auto request = socket->readAll();
                ++requests;
                if (request.startsWith("GET /redirect "))
                    socket->write("HTTP/1.1 302 Found\r\nLocation: /image\r\nContent-Length: "
                                  "0\r\nConnection: close\r\n\r\n");
                else
                    socket->write("HTTP/1.1 200 OK\r\nContent-Type: image/png\r\nContent-Length: " +
                                  QByteArray::number(image.size()) +
                                  "\r\nConnection: close\r\n\r\n" + image);
                socket->disconnectFromHost();
            });
            connect(socket, &QTcpSocket::disconnected, socket, &QObject::deleteLater);
        });
        klde::WallpaperTheme theme;
        const QUrl url(QString("http://127.0.0.1:%1/redirect").arg(server.serverPort()));
        QVERIFY(!theme.importImage(url, "auto"));
        QCOMPARE(requests, 0);
        theme.configure(directory.filePath("config"), directory.filePath("images"));
        QSignalSpy imported(&theme, &klde::WallpaperTheme::imported);
        QVERIFY(theme.importImage(url, "auto"));
        QTRY_COMPARE_WITH_TIMEOUT(imported.size(), 1, 15000);
        QCOMPARE(requests, 2);
        const auto owned = imported.first().first().toUrl();
        QVERIFY(QFile::exists(owned.toLocalFile()));
        theme.select("custom", owned, "neutral");
        QTRY_VERIFY_WITH_TIMEOUT(!theme.busy(), 15000);
        QCOMPARE(requests, 2);
        QCOMPARE(theme.effectiveScheme(), QString("neutral"));
        QVERIFY(!theme.importImage(QUrl("ftp://example.invalid/image.png"), "auto"));
        QCOMPARE(theme.error(), QString("unsupported-address"));
    }
    void discoversExternalThemePacksAndGeneratesPreviewPalettes() {
        const auto packsRoot = QDir(QStringLiteral(KLDE_SOURCE_DIR)).filePath(QStringLiteral("packs"));
        const auto previousDirs = qgetenv("OWODE_DATA_DIRS");
        qputenv("OWODE_DATA_DIRS", packsRoot.toUtf8());
        const auto restore = qScopeGuard([previousDirs] {
            if (previousDirs.isNull())
                qunsetenv("OWODE_DATA_DIRS");
            else
                qputenv("OWODE_DATA_DIRS", previousDirs);
        });

        QVERIFY(klde::WallpaperTheme::installedThemeIds().contains(QStringLiteral("newyear-2027")));
        klde::WallpaperTheme theme;
        QVERIFY(theme.hasThemePack(QStringLiteral("newyear-2027")));
        const auto info = theme.packInfo(QStringLiteral("newyear-2027"));
        QVERIFY(info.value("dayUrl").toString().startsWith(QStringLiteral("file:///")));
        QVERIFY(info.value("nightUrl").toString().startsWith(QStringLiteral("file:///")));
        QVERIFY(info.value("foregroundDayUrl").toString().startsWith(QStringLiteral("file:///")));
        QVERIFY(info.value("foregroundNightUrl").toString().startsWith(QStringLiteral("file:///")));
        theme.selectPreviewPack(QStringLiteral("newyear-2027"), QStringLiteral("auto"));
        QVERIFY(!theme.light().isEmpty());
        QVERIFY(!theme.dark().isEmpty());
        QVERIFY(contrast(theme.light().value("surface").toString(),
                         theme.light().value("textPrimary").toString()) >= 4.5);
        QVERIFY(contrast(theme.dark().value("surface").toString(),
                         theme.dark().value("textPrimary").toString()) >= 4.5);

        klde::ShellSettings settings;
        QVERIFY(settings.setValue("appearance.wallpaper", QStringLiteral("newyear-2027")));
        QVERIFY(!settings.setValue("appearance.wallpaper", QStringLiteral("nonexistent-pack")));
    }
};
QTEST_GUILESS_MAIN(WallpaperThemeTest)
#include "test_wallpaper_theme.moc"
