// SPDX-License-Identifier: GPL-3.0-or-later
#include "ScreenModel.h"

#include <QGuiApplication>

namespace klde {

namespace {
bool isUsableScreen(const QScreen *screen) {
    if (screen == nullptr)
        return false;
    const auto geometry = screen->geometry();
    if (geometry.width() <= 0 || geometry.height() <= 0)
        return false;
    if (QGuiApplication::platformName().startsWith(QStringLiteral("wayland")) &&
        screen->name().trimmed().isEmpty()) {
        return false;
    }
    return true;
}
} // namespace

ScreenModel::ScreenModel(QObject *parent) : QAbstractListModel(parent) {
    auto *application = qobject_cast<QGuiApplication *>(QCoreApplication::instance());
    if (application == nullptr)
        return;
    for (auto *screen : QGuiApplication::screens())
        track(screen);
    connect(application, &QGuiApplication::screenAdded, this, &ScreenModel::track);
    connect(application, &QGuiApplication::screenRemoved, this, &ScreenModel::untrack);
    connect(application, &QGuiApplication::primaryScreenChanged, this, [this] {
        if (!m_screens.isEmpty())
            emit dataChanged(index(0), index(count() - 1), {PrimaryRole});
        emit primaryChanged();
    });
}

int ScreenModel::rowCount(const QModelIndex &parent) const {
    return parent.isValid() ? 0 : count();
}

QHash<int, QByteArray> ScreenModel::roleNames() const {
    return {{ScreenRole, "output"},
            {NameRole, "name"},
            {PrimaryRole, "primary"},
            {GeometryRole, "geometry"},
            {ScaleRole, "pixelRatio"},
            {RefreshRateRole, "refreshRate"},
            {ManufacturerRole, "manufacturer"},
            {ModelNameRole, "modelName"},
            {PhysicalSizeRole, "physicalSize"}};
}

bool ScreenModel::isPrimaryScreen(int row) const {
    if (row < 0 || row >= count())
        return false;
    auto *primary = QGuiApplication::primaryScreen();
    if (primary != nullptr && m_screens.contains(primary))
        return m_screens.at(row) == primary;
    return row == 0;
}

QVariant ScreenModel::data(const QModelIndex &index, int role) const {
    if (!index.isValid() || index.row() >= count())
        return {};
    QScreen *screen = m_screens.at(index.row()).data();
    if (screen == nullptr)
        return {};
    switch (role) {
    case ScreenRole:
        return QVariant::fromValue(screen);
    case NameRole:
        return screen->name();
    case PrimaryRole:
        return isPrimaryScreen(index.row());
    case GeometryRole:
        return screen->geometry();
    case ScaleRole:
        return screen->devicePixelRatio();
    case RefreshRateRole:
        return screen->refreshRate();
    case ManufacturerRole:
        return screen->manufacturer();
    case ModelNameRole:
        return screen->model();
    case PhysicalSizeRole:
        return screen->physicalSize();
    default:
        return {};
    }
}

QVariantMap ScreenModel::get(int row) const {
    QVariantMap result;
    const auto names = roleNames();
    for (auto role = names.cbegin(); role != names.cend(); ++role)
        result.insert(QString::fromLatin1(role.value()), data(index(row), role.key()));
    return result;
}

QString ScreenModel::primaryName() const {
    auto *primary = QGuiApplication::primaryScreen();
    if (primary != nullptr && m_screens.contains(primary))
        return primary->name();
    if (!m_screens.isEmpty() && m_screens.constFirst() != nullptr)
        return m_screens.constFirst()->name();
    return primary ? primary->name() : QString();
}

void ScreenModel::track(QScreen *screen) {
    if (screen == nullptr || m_tracked.contains(screen))
        return;
    m_tracked.append(screen);
    if (isUsableScreen(screen))
        add(screen);

    const auto changed = [this, screen] { refresh(screen); };
    const auto configured = [this, screen, changed] {
        if (isUsableScreen(screen)) {
            if (!m_screens.contains(screen)) {
                add(screen);
                return;
            }
            changed();
            emit configurationChanged();
        } else if (m_screens.contains(screen)) {
            remove(screen);
        }
    };
    connect(screen, &QScreen::geometryChanged, this, configured);
    connect(screen, &QScreen::availableGeometryChanged, this, configured);
    connect(screen, &QScreen::physicalDotsPerInchChanged, this, [this, screen, changed] {
        if (m_screens.contains(screen)) {
            changed();
            emit configurationChanged();
        }
    });
    connect(screen, &QScreen::logicalDotsPerInchChanged, this, [this, screen, changed] {
        if (m_screens.contains(screen)) {
            changed();
            emit configurationChanged();
        }
    });
    connect(screen, &QScreen::refreshRateChanged, this, changed);
}

void ScreenModel::untrack(QScreen *screen) {
    if (screen == nullptr)
        return;
    m_tracked.removeAll(screen);
    disconnect(screen, nullptr, this, nullptr);
    remove(screen);
}

void ScreenModel::add(QScreen *screen) {
    if (screen == nullptr || m_screens.contains(screen) || !isUsableScreen(screen))
        return;
    const auto row = count();
    beginInsertRows({}, row, row);
    m_screens.append(screen);
    endInsertRows();
    if (count() > 1)
        emit dataChanged(index(0), index(count() - 1), {PrimaryRole});
    emit countChanged();
    emit primaryChanged();
    emit configurationChanged();
}

void ScreenModel::remove(QScreen *screen) {
    const auto row = static_cast<int>(m_screens.indexOf(screen));
    if (row < 0)
        return;
    beginRemoveRows({}, row, row);
    m_screens.removeAt(row);
    endRemoveRows();
    if (!m_screens.isEmpty())
        emit dataChanged(index(0), index(count() - 1), {PrimaryRole});
    emit countChanged();
    emit primaryChanged();
    emit configurationChanged();
}

void ScreenModel::refresh(QScreen *screen) {
    const auto row = static_cast<int>(m_screens.indexOf(screen));
    if (row >= 0)
        emit dataChanged(index(row), index(row));
}

} // namespace klde
