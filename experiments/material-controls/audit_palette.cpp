// SPDX-License-Identifier: GPL-3.0-or-later
#include "audit_palette.h"
#include "theme/MaterialPalette.h"
#include <QColor>

QVariantMap auditPalettes() {
    const QStringList seeds{"#1769a8", "#df3268", "#328367", "#b07835"};
    const auto schemes = klde::MaterialPalette::schemes();
    QVariantList cases;
    for (const auto &seed : seeds) {
        for (const auto &scheme : schemes) {
            for (bool dark : {false, true}) {
                cases.append(QVariantMap{{"seed", seed},
                                         {"scheme", scheme},
                                         {"dark", dark},
                                         {"palette", klde::MaterialPalette::fromSeed(
                                                         QColor(seed).rgb(), scheme, dark)}});
            }
        }
    }
    return {{"seeds", seeds}, {"schemes", schemes}, {"cases", cases}};
}
