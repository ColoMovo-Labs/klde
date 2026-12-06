// SPDX-License-Identifier: GPL-3.0-or-later
#include "theme/RibbonWallpaperCache.h"
#include <QImage>
#include <QTemporaryDir>
#include <QtTest>
class RibbonCacheTest : public QObject {
    Q_OBJECT
  private slots:
    void ownedPixelsAreBlurredCachedAndInvalidated() {
        QTemporaryDir directory;
        QVERIFY(directory.isValid());
        QImage stripes(400, 250, QImage::Format_RGB32);
        for (int y = 0; y < stripes.height(); ++y)
            for (int x = 0; x < stripes.width(); ++x)
                stripes.setPixel(x, y, x % 4 < 2 ? qRgb(255, 255, 255) : qRgb(0, 0, 0));
        const auto path = directory.filePath("stripes.png");
        QVERIFY(stripes.save(path));
        QVariantMap parameters{{"enabled", true},     {"wallpaper", QUrl::fromLocalFile(path)},
                               {"overlay", QUrl()},   {"overlayOpacity", 0.0},
                               {"outputWidth", 1600}, {"outputHeight", 1000},
                               {"bandHeight", 80},    {"dpr", 1.0},
                               {"quality", 2},        {"baseColor", QColor(Qt::white)}};
        klde::RibbonWallpaperCache cache;
        cache.setParameters(parameters);
        QTRY_VERIFY_WITH_TIMEOUT(cache.ready() && !cache.busy(), 15000);
        QCOMPARE(cache.textureSize(), QSize(640, 32));
        const auto png =
            QByteArray::fromBase64(cache.imageSource().toString().section(',', 1).toLatin1());
        const QImage blurred = QImage::fromData(png);
        QVERIFY(!blurred.isNull());
        int darkest = 255, lightest = 0;
        for (int x = 30; x < blurred.width() - 30; ++x) {
            const auto pixel = blurred.pixelColor(x, 16);
            darkest = std::min(darkest, pixel.red());
            lightest = std::max(lightest, pixel.red());
            QCOMPARE(pixel.alpha(), 255);
        }
        QVERIFY(lightest - darkest < 30); // Real convolution, not a renamed source.
        QCOMPARE(cache.statistics().value("builds").toInt(), 1);
        const auto requests = cache.statistics().value("requests").toInt();
        cache.setParameters(parameters);
        QTest::qWait(100);
        QCOMPARE(cache.statistics().value("requests").toInt(), requests);
        klde::RibbonWallpaperCache shared;
        shared.setParameters(parameters);
        QTRY_VERIFY(shared.ready() && !shared.busy());
        QCOMPARE(shared.statistics().value("hits").toInt(), 1);
        QCOMPARE(shared.imageSource(), cache.imageSource());
        parameters["dpr"] = 1.5;
        cache.setParameters(parameters);
        QTRY_VERIFY(!cache.busy() && cache.textureSize() == QSize(960, 48));
        QVERIFY(cache.statistics().value("lastReasons").toStringList().contains("dpr"));
        parameters["enabled"] = false;
        cache.setParameters(parameters);
        QTRY_VERIFY(!cache.ready());
        QVERIFY(cache.imageSource().isEmpty());
        QVERIFY(cache.textureSize().isEmpty());
    }
    void invalidSourceHasNoTexture() {
        klde::RibbonWallpaperCache cache;
        cache.setParameters({{"enabled", true},
                             {"wallpaper", QUrl("https://invalid.example/image.png")},
                             {"outputWidth", 1600},
                             {"outputHeight", 1000},
                             {"bandHeight", 80},
                             {"dpr", 1.0},
                             {"quality", 1}});
        QTRY_VERIFY_WITH_TIMEOUT(!cache.statistics().value("error").toString().isEmpty(), 10000);
        QVERIFY(!cache.ready());
    }
};
QTEST_GUILESS_MAIN(RibbonCacheTest)
#include "test_ribbon_cache.moc"
