// SPDX-License-Identifier: GPL-3.0-or-later
#include "theme/WallpaperMatting.h"
#include <QDir>
#include <QFile>
#include <QImage>
#include <QSignalSpy>
#include <QTcpServer>
#include <QTcpSocket>
#include <QTemporaryDir>
#include <QtTest>
#include <vector>

class WallpaperMattingTest final : public QObject {
    Q_OBJECT

  private slots:
    void composesFeatheredCutoutAndReportsSubjectBounds() {
        QImage source(160, 120, QImage::Format_RGBA8888);
        source.fill(QColor(40, 120, 210, 255));

        const int mw = 32;
        const int mh = 24;
        std::vector<float> logits(static_cast<size_t>(mw) * mh, -6.0f);
        // Place a clear salient object in rows [8..22], cols [10..22] (~25% of frame).
        for (int y = 8; y <= 22; ++y) {
            for (int x = 10; x <= 22; ++x)
                logits[static_cast<size_t>(y) * mw + x] = 6.0f;
        }
        qreal coverage = 0.0;
        qreal topRatio = 1.0;
        const QImage cutout = klde::WallpaperMatting::composeForegroundCutout(
            source, logits.data(), mw, mh, true, coverage, topRatio);
        QVERIFY(!cutout.isNull());
        QCOMPARE(cutout.size(), source.size());
        QVERIFY(coverage > 0.10 && coverage < 0.50);
        QVERIFY(topRatio >= 0.25 && topRatio <= 0.45);
        // Sky top corner is transparent; centered subject pixel is opaque.
        QVERIFY(qAlpha(cutout.pixel(5, 5)) < 16);
        QVERIFY(qAlpha(cutout.pixel(80, 75)) > 235);
    }

    void downloadsAndRemovesLocalModelOverHttpFixture() {
        QTemporaryDir dir;
        const QByteArray payload("ONNX-DUMMY-PAYLOAD-FOR-CACHE-AND-DOWNLOAD-TEST");
        QTcpServer server;
        QVERIFY(server.listen(QHostAddress::LocalHost));
        connect(&server, &QTcpServer::newConnection, this, [&server, &payload] {
            while (auto *sock = server.nextPendingConnection()) {
                connect(sock, &QTcpSocket::readyRead, sock, [sock, &payload] {
                    sock->readAll();
                    sock->write("HTTP/1.1 200 OK\r\nContent-Type: application/octet-stream\r\n"
                                "Content-Length: " +
                                QByteArray::number(payload.size()) + "\r\n\r\n" + payload);
                    sock->disconnectFromHost();
                });
            }
        });

        klde::WallpaperMatting matting;
        matting.configure(dir.filePath("cache"), dir.filePath("models"));
        matting.setCatalogDownloadOverride(
            QStringLiteral("u2netp"),
            QUrl(QStringLiteral("http://127.0.0.1:%1/u2netp.onnx").arg(server.serverPort())));
        QVERIFY(matting.downloadModel(QStringLiteral("u2netp")));
        QTRY_VERIFY_WITH_TIMEOUT(!matting.busy(), 5000);
        QVERIFY(matting.modelInstalled());
        QCOMPARE(matting.activeModel(), QStringLiteral("u2netp"));
        QVERIFY(QFile::exists(dir.filePath("models/u2netp.onnx")));
        QVERIFY(matting.removeModel(QStringLiteral("u2netp")));
        QVERIFY(!matting.modelInstalled());
    }

    void segmentsWallpaperWithInstalledOnnxModel() {
        klde::WallpaperMatting probe;
        if (!probe.available())
            QSKIP("Built without ONNX Runtime");
        QStringList installed;
        for (const auto &entry : probe.models()) {
            const auto map = entry.toMap();
            if (map.value("installed").toBool())
                installed.append(map.value("id").toString());
        }
        if (installed.isEmpty())
            QSKIP("No local ONNX matting model downloaded on this host");

        QTemporaryDir dir;
        const QString imgPath = dir.filePath("subject.png");
        QImage picture(480, 360, QImage::Format_RGBA8888);
        picture.fill(QColor("#a8cbe8"));
        // Paint a high-contrast central foreground figure against bright sky.
        for (int y = 120; y < 360; ++y) {
            for (int x = 160; x < 320; ++x)
                picture.setPixelColor(x, y, QColor("#283447"));
        }
        QVERIFY(picture.save(imgPath, "PNG"));

        klde::WallpaperMatting matting;
        matting.configure(dir.filePath("cache"), QString{});
        for (const QString &modelId : installed) {
            QVERIFY(matting.selectModel(modelId));
            matting.selectSource(QStringLiteral("custom"), imgPath, true, true);
            QTRY_VERIFY_WITH_TIMEOUT(!matting.busy(), 15000);
            QCOMPARE(matting.status(), QStringLiteral("ready"));
            QVERIFY(matting.subjectDetected());
            const auto fgUrl = matting.foregroundAsset();
            QVERIFY(fgUrl.isLocalFile() && QFile::exists(fgUrl.toLocalFile()));
            const QImage out(fgUrl.toLocalFile());
            QCOMPARE(out.size(), picture.size());
            QVERIFY(out.hasAlphaChannel());
        }
        matting.clearCache();
        QVERIFY(matting.foregroundAsset().isEmpty());
    }
};

QTEST_MAIN(WallpaperMattingTest)
#include "test_wallpaper_matting.moc"
