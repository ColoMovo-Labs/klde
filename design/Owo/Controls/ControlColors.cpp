// SPDX-License-Identifier: GPL-3.0-or-later
#include "ControlColors.h"
#include "cpp/cam/hct.h"
#include "cpp/dynamiccolor/dynamic_color.h"
#include <algorithm>
#include <cmath>

namespace {
double luminance(const QColor &color) {
    const auto linear = [](double value) {
        return value <= 0.04045 ? value / 12.92 : std::pow((value + 0.055) / 1.055, 2.4);
    };
    return 0.2126 * linear(color.redF()) + 0.7152 * linear(color.greenF()) +
           0.0722 * linear(color.blueF());
}
double contrast(const QColor &a, const QColor &b) {
    const auto x = luminance(a), y = luminance(b);
    return (std::max(x, y) + 0.05) / (std::min(x, y) + 0.05);
}
} // namespace
QColor ControlColors::readableOn(const QColor &foreground, const QColor &background) const {
    if (!foreground.isValid() || !background.isValid())
        return foreground;
    constexpr float alpha = 0.10f;
    constexpr double minimum = 4.5;
    const auto composed =
        QColor::fromRgbF(foreground.redF() * alpha + background.redF() * (1.0f - alpha),
                         foreground.greenF() * alpha + background.greenF() * (1.0f - alpha),
                         foreground.blueF() * alpha + background.blueF() * (1.0f - alpha));
    if (contrast(foreground, composed) >= minimum)
        return foreground;
    // The MCU Fidelity/Content on-container role can sit at the minimum in its
    // resting state. A state layer then lowers it. Preserve hue/chroma and use
    // MCU's foreground-tone solver only for the role that needs more headroom.
    namespace mcu = material_color_utilities;
    const mcu::Hct source(foreground.rgba()), backdrop(background.rgba());
    return QColor::fromRgba(mcu::Hct(source.get_hue(), source.get_chroma(),
                                     mcu::ForegroundTone(backdrop.get_tone(), 7.0))
                                .ToInt());
}
