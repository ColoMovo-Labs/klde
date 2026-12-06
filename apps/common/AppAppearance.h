// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <QFileSystemWatcher>
#include <QObject>
#include <QTimer>
#include <QVariantMap>

namespace owode {
// Read-only bridge to the shell's published appearance and persisted language.
// Watch parent directories too: QSettings replaces its files atomically.
class AppAppearance final : public QObject {
    Q_OBJECT
  public:
    explicit AppAppearance(QObject *parent = nullptr, const QString &directory = {});
    bool dark() const { return m_dark; }
    bool chinese() const { return m_chinese; }
    QString wallpaper() const { return m_wallpaper; }
    QString accentChoice() const { return m_accentChoice; }
    QVariantMap palette() const { return m_dark ? m_darkPalette : m_lightPalette; }
    bool floating() const { return m_floating; }
    bool reducedMotion() const { return m_reducedMotion; }
  signals:
    void changed();

  private:
    void reload();
    QString m_directory;
    QFileSystemWatcher m_watcher;
    QTimer m_timer;
    QString m_wallpaper;
    QString m_accentChoice = "auto";
    QVariantMap m_lightPalette, m_darkPalette;
    bool m_dark = false, m_chinese = false;
    bool m_floating = true, m_reducedMotion = false;
};
} // namespace owode
