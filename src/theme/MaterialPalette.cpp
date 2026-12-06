// SPDX-License-Identifier: GPL-3.0-or-later
#include "MaterialPalette.h"
#include "cpp/cam/hct.h"
#include "cpp/quantize/celebi.h"
#include "cpp/scheme/scheme_content.h"
#include "cpp/scheme/scheme_expressive.h"
#include "cpp/scheme/scheme_fidelity.h"
#include "cpp/scheme/scheme_fruit_salad.h"
#include "cpp/scheme/scheme_monochrome.h"
#include "cpp/scheme/scheme_neutral.h"
#include "cpp/scheme/scheme_rainbow.h"
#include "cpp/scheme/scheme_tonal_spot.h"
#include "cpp/scheme/scheme_vibrant.h"
#include "cpp/score/score.h"
#include <QColor>
#include <bit>
#include <cmath>
#include <cstddef>
#include <vector>

namespace klde {
namespace {
namespace mcu = material_color_utilities;
mcu::DynamicScheme schemeFor(QRgb seed, const QString &variant, bool dark) {
    const mcu::Hct hct(seed);
    if (variant == "expressive")
        return mcu::SchemeExpressive(hct, dark, 0.0);
    if (variant == "neutral")
        return mcu::SchemeNeutral(hct, dark, 0.0);
    if (variant == "monochrome")
        return mcu::SchemeMonochrome(hct, dark, 0.0);
    if (variant == "vibrant")
        return mcu::SchemeVibrant(hct, dark, 0.0);
    if (variant == "fidelity")
        return mcu::SchemeFidelity(hct, dark, 0.0);
    if (variant == "content")
        return mcu::SchemeContent(hct, dark, 0.0);
    if (variant == "fruit-salad")
        return mcu::SchemeFruitSalad(hct, dark, 0.0);
    if (variant == "rainbow")
        return mcu::SchemeRainbow(hct, dark, 0.0);
    return mcu::SchemeTonalSpot(hct, dark, 0.0);
}
} // namespace
QStringList MaterialPalette::schemes() {
    return {"auto",       "tonal-spot", "expressive", "neutral",     "vibrant",
            "monochrome", "fidelity",   "content",    "fruit-salad", "rainbow"};
}
QVariantMap MaterialPalette::fromSeed(QRgb seed, const QString &variant, bool dark) {
    const auto scheme = schemeFor(seed, variant, dark);
    const auto hex = [](mcu::Argb argb) { return QColor::fromRgba(argb).name(); };
    return {{"primary", hex(scheme.GetPrimary())},
            {"onPrimary", hex(scheme.GetOnPrimary())},
            {"primaryContainer", hex(scheme.GetPrimaryContainer())},
            {"onPrimaryContainer", hex(scheme.GetOnPrimaryContainer())},
            {"secondary", hex(scheme.GetSecondary())},
            {"onSecondary", hex(scheme.GetOnSecondary())},
            {"secondaryContainer", hex(scheme.GetSecondaryContainer())},
            {"onSecondaryContainer", hex(scheme.GetOnSecondaryContainer())},
            {"tertiary", hex(scheme.GetTertiary())},
            {"onTertiary", hex(scheme.GetOnTertiary())},
            {"tertiaryContainer", hex(scheme.GetTertiaryContainer())},
            {"onTertiaryContainer", hex(scheme.GetOnTertiaryContainer())},
            {"background", hex(scheme.GetBackground())},
            {"surface", hex(scheme.GetSurface())},
            {"surfaceContainer", hex(scheme.GetSurfaceContainer())},
            {"surfaceContainerLow", hex(scheme.GetSurfaceContainerLow())},
            {"surfaceContainerHigh", hex(scheme.GetSurfaceContainerHigh())},
            {"surfaceContainerHighest", hex(scheme.GetSurfaceContainerHighest())},
            {"surfaceDim", hex(scheme.GetSurfaceDim())},
            {"surfaceBright", hex(scheme.GetSurfaceBright())},
            {"onSurface", hex(scheme.GetOnSurface())},
            {"onSurfaceVariant", hex(scheme.GetOnSurfaceVariant())},
            {"surfaceElevated", hex(scheme.GetSurfaceContainerHigh())},
            {"surfaceVariant", hex(scheme.GetSurfaceVariant())},
            {"outline", hex(scheme.GetOutline())},
            {"outlineVariant", hex(scheme.GetOutlineVariant())},
            {"textPrimary", hex(scheme.GetOnSurface())},
            {"textSecondary", hex(scheme.GetOnSurfaceVariant())},
            {"textDisabled", hex(scheme.neutral_palette.get(dark ? 60 : 50))},
            {"shadow", hex(scheme.GetShadow())},
            {"error", hex(scheme.GetError())},
            {"onError", hex(scheme.GetOnError())},
            {"errorContainer", hex(scheme.GetErrorContainer())},
            {"onErrorContainer", hex(scheme.GetOnErrorContainer())},
            {"warning", dark ? "#f4c76f" : "#805400"},
            {"success", dark ? "#9dd6ae" : "#2e6d4a"}};
}
WallpaperPalette MaterialPalette::fromImage(const QImage &image, const QString &requested) {
    const auto sample = image.scaled(128, 128, Qt::KeepAspectRatio, Qt::SmoothTransformation)
                            .convertToFormat(QImage::Format_ARGB32);
    std::vector<mcu::Argb> pixels;
    pixels.reserve(static_cast<std::size_t>(sample.width()) *
                   static_cast<std::size_t>(sample.height()));
    double rg = 0, yb = 0, rg2 = 0, yb2 = 0;
    quint64 red = 0, green = 0, blue = 0;
    for (int y = 0; y < sample.height(); ++y) {
        const auto *line = reinterpret_cast<const QRgb *>(sample.constScanLine(y));
        for (int x = 0; x < sample.width(); ++x) {
            if (qAlpha(line[x]) < 128)
                continue;
            const auto pixel = line[x] | 0xff000000u;
            pixels.push_back(pixel);
            const double a = std::abs(qRed(pixel) - qGreen(pixel));
            const double b = std::abs((qRed(pixel) + qGreen(pixel)) * 0.5 - qBlue(pixel));
            rg += a;
            yb += b;
            rg2 += a * a;
            yb2 += b * b;
            red += qRed(pixel);
            green += qGreen(pixel);
            blue += qBlue(pixel);
        }
    }
    const auto count = pixels.size();
    const double n = static_cast<double>(count);
    // end-4's auto policy uses Hasler/Süsstrunk colorfulness at a 128px bound:
    // low colorfulness selects Neutral; otherwise Tonal Spot. Original C++ implementation.
    const double colorfulness = count > 0 ? std::sqrt(std::max(0.0, rg2 / n - rg * rg / (n * n)) +
                                                      std::max(0.0, yb2 / n - yb * yb / (n * n))) +
                                                0.3 * std::hypot(rg / n, yb / n)
                                          : 0.0;
    auto variant = schemes().contains(requested) ? requested : QString("auto");
    if (variant == "auto")
        variant = colorfulness < 40 ? "neutral" : "tonal-spot";
    mcu::ScoreOptions options;
    options.desired = 1;
    const QRgb fallback = count > 0
                              ? qRgb(static_cast<int>(red / count), static_cast<int>(green / count),
                                     static_cast<int>(blue / count))
                              : qRgb(23, 105, 168);
    options.fallback_color_argb = std::bit_cast<int>(fallback);
    if (pixels.empty()) {
        const QRgb seed = options.fallback_color_argb;
        return {QColor::fromRgba(seed).name(), variant, fromSeed(seed, variant, false),
                fromSeed(seed, variant, true)};
    }
    const auto quantized = mcu::QuantizeCelebi(pixels, 128);
    const auto seeds = mcu::RankedSuggestions(quantized.color_to_count, options);
    const QRgb seed = seeds.empty() ? options.fallback_color_argb : seeds.front();
    return {QColor::fromRgba(seed).name(), variant, fromSeed(seed, variant, false),
            fromSeed(seed, variant, true)};
}
} // namespace klde
