// SPDX-License-Identifier: GPL-3.0-or-later
#include "OwoStyle.h"

#include <QStylePlugin>

namespace {

class OwoStylePlugin final : public QStylePlugin {
    Q_OBJECT
    Q_PLUGIN_METADATA(IID QStyleFactoryInterface_iid FILE "owostyle.json")

  public:
    QStyle *create(const QString &key) override {
        if (key.compare(QStringLiteral("owode"), Qt::CaseInsensitive) == 0 ||
            key.compare(QStringLiteral("OwoStyle"), Qt::CaseInsensitive) == 0) {
            return new owode::OwoStyle();
        }
        return nullptr;
    }
};

} // namespace

#include "OwoStylePlugin.moc"
