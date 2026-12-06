// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <QImage>
#include <QStringList>
#include <QVariantMap>

namespace klde {
struct WallpaperPalette {
    QString seed;
    QString scheme;
    QVariantMap light;
    QVariantMap dark;
};
// Image analysis and HCT palette generation are pure worker-thread operations.
class MaterialPalette {
  public:
    static QStringList schemes();
    static WallpaperPalette fromImage(const QImage &image, const QString &scheme);
    static QVariantMap fromSeed(QRgb seed, const QString &scheme, bool dark);
};
} // namespace klde
