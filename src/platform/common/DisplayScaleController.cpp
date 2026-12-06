// SPDX-License-Identifier: GPL-3.0-or-later
#include "DisplayScaleController.h"

#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSet>
#include <QDebug>
#include <QStandardPaths>
#include <cmath>
#include <utility>
#if defined(OWODE_HAVE_KCONFIG)
#include <KConfigGroup>
#include <KSharedConfig>
#endif

namespace klde {
namespace {
constexpr qsizetype maximumOutputBytes = qsizetype{1024} * 1024;
}
DisplayScaleController::DisplayScaleController(QObject *parent)
    : DisplayScaleController(QStandardPaths::findExecutable(QStringLiteral("kscreen-doctor")),
                             parent, QStandardPaths::findExecutable(QStringLiteral("xrdb"))) {}
DisplayScaleController::DisplayScaleController(QString executable, QObject *parent, QString xrdbExecutable)
    : QObject(parent), m_executable(std::move(executable)), m_xrdbExecutable(std::move(xrdbExecutable)) {
    m_xresourcesTimeout.setSingleShot(true);
    m_xresourcesTimeout.setInterval(2000);
    connect(&m_xresourcesTimeout, &QTimer::timeout, &m_xresources, &QProcess::kill);
    connect(&m_xresources, &QProcess::finished, this, [this](int code, QProcess::ExitStatus status) {
        m_xresourcesTimeout.stop();
        m_xresources.readAllStandardOutput();
        m_xresources.readAllStandardError();
        if (code != 0 || status != QProcess::NormalExit) {
            m_publishedLegacyScale = 0;
            qWarning() << "owoDE: XWayland DPI publication failed";
            return;
        }
        publishLegacyScale();
    });
    connect(&m_xresources, &QProcess::errorOccurred, this, [this](QProcess::ProcessError error) {
        if (error == QProcess::FailedToStart) {
            m_xresourcesTimeout.stop();
            m_publishedLegacyScale = 0;
            qWarning() << "owoDE: xrdb unavailable; XWayland DPI could not be published";
        }
    });
    m_timeout.setSingleShot(true);
    m_timeout.setInterval(5000);
    connect(&m_timeout, &QTimer::timeout, &m_process, &QProcess::kill);
    connect(&m_process, &QProcess::readyReadStandardOutput, this, [this] {
        m_buffer += m_process.readAllStandardOutput();
        if (m_buffer.size() > maximumOutputBytes)
            m_process.kill();
    });
    connect(&m_process, &QProcess::readyReadStandardError, this,
            [this] { m_process.readAllStandardError(); });
    connect(&m_process, &QProcess::finished, this, &DisplayScaleController::completed);
    connect(&m_process, &QProcess::errorOccurred, this, [this](QProcess::ProcessError error) {
        if (error == QProcess::FailedToStart)
            failed(QStringLiteral("unavailable"));
    });
    m_countdown.setInterval(1000);
    connect(&m_countdown, &QTimer::timeout, this, [this] {
        --m_seconds;
        emit changed();
        if (m_seconds <= 0)
            revert();
    });
    // KWin may signal geometry, DPI and topology for one output change.
    m_refreshDelay.setSingleShot(true);
    m_refreshDelay.setInterval(200);
    connect(&m_refreshDelay, &QTimer::timeout, this, &DisplayScaleController::refresh);
}
DisplayScaleController::~DisplayScaleController() {
    disconnect(&m_xresources, nullptr, this, nullptr);
    if (m_xresources.state() != QProcess::NotRunning) {
        m_xresources.kill();
        m_xresources.waitForFinished(1000);
    }
    disconnect(&m_process, nullptr, this, nullptr);
    if (m_process.state() != QProcess::NotRunning) {
        m_process.kill();
        m_process.waitForFinished(1000);
    }
}
void DisplayScaleController::setEnabled(bool enabled) {
    if (m_enabled == enabled)
        return;
    m_enabled = enabled;
    if (enabled) {
        refresh();
    } else {
        m_phase = Phase::Idle;
        m_timeout.stop();
        m_process.kill();
        m_refreshDelay.stop();
        m_refreshQueued = false;
        clearPending();
        m_outputs.clear();
        emit changed();
    }
}
void DisplayScaleController::scheduleRefresh() {
    if (!m_enabled)
        return;
    m_refreshQueued = true;
    if (!busy() && !m_pending)
        m_refreshDelay.start();
}
void DisplayScaleController::refresh() {
    if (!m_enabled || busy() || m_pending)
        return;
    m_refreshDelay.stop();
    m_refreshQueued = false;
    m_error.clear();
    run(Phase::Inspect, {QStringLiteral("-j")});
}
QVariantMap DisplayScaleController::output(const QString &name) const {
    for (const auto &item : m_outputs) {
        if (item.toMap().value("name").toString() == name)
            return item.toMap();
    }
    return {};
}
double DisplayScaleController::scaleFor(const QString &name) const {
    return output(name).value("scale", 0).toDouble();
}
bool DisplayScaleController::apply(const QString &name, int percent) {
    if (!available() || busy() || m_pending || output(name).isEmpty() || percent < 75 ||
        percent > 300 || percent % 25 != 0)
        return false;
    m_target = name;
    m_requested = percent / 100.0;
    m_error.clear();
    // Re-read before writing; output IDs can change after a hotplug.
    run(Phase::Prepare, {QStringLiteral("-j")});
    return true;
}
void DisplayScaleController::keep() {
    if (!m_pending || busy())
        return;
    clearPending();
    notifyIdle();
}
void DisplayScaleController::notifyIdle() {
    emit changed();
    if (m_refreshQueued)
        scheduleRefresh();
}
void DisplayScaleController::clearPending() {
    m_countdown.stop();
    m_pending = false;
    m_seconds = 0;
    m_target.clear();
}
void DisplayScaleController::revert() {
    if (!m_pending || busy())
        return;
    m_countdown.stop();
    m_seconds = 0;
    run(Phase::RevertInspect, {QStringLiteral("-j")});
}
void DisplayScaleController::run(Phase phase, const QStringList &arguments) {
    m_phase = phase;
    m_buffer.clear();
    auto environment = QProcessEnvironment::systemEnvironment();
    // Reuse the native backend daemon. An in-process backend loses its output
    // mapping between discovery and writes in the supported libkscreen version.
    environment.remove(QStringLiteral("KSCREEN_BACKEND"));
    environment.remove(QStringLiteral("KSCREEN_BACKEND_INPROCESS"));
    environment.insert(QStringLiteral("QT_QPA_PLATFORM"), QStringLiteral("wayland"));
    m_process.setProcessEnvironment(environment);
    m_process.start(m_executable, arguments);
    m_timeout.start();
    emit changed();
}
bool DisplayScaleController::decode() {
    QJsonParseError error;
    const auto document = QJsonDocument::fromJson(m_buffer, &error);
    if (error.error != QJsonParseError::NoError || !document.isObject() ||
        !document.object().value("outputs").isArray())
        return false;
    QVariantList outputs;
    QSet<QString> names;
    QSet<int> ids;
    for (const auto &entry : document.object().value("outputs").toArray()) {
        const auto data = entry.toObject();
        if (!data.value("connected").toBool() || !data.value("enabled").toBool())
            continue;
        const auto id = data.value("id").toInt(-1);
        const auto name = data.value("name").toString();
        const auto scale = data.value("scale").toDouble(0);
        if (id <= 0 || name.isEmpty() || name.size() > 256 || names.contains(name) ||
            ids.contains(id) || !std::isfinite(scale) || scale < 0.5 || scale > 4 ||
            outputs.size() >= 32)
            return false;
        names.insert(name);
        ids.insert(id);
        outputs.append(QVariantMap{{"id", id}, {"name", name}, {"scale", scale}});
    }
    m_outputs = outputs;
    syncLegacyScale();
    return true;
}
void DisplayScaleController::syncLegacyScale() {
    // Match KWin 6's common XWayland scale (largest connected output). Native
    // Wayland clients continue using per-output scale; never set a global
    // QT_SCALE_FACTOR/GDK_SCALE that would scale those applications twice.
    m_legacyScale = 0;
    for (const auto &entry : std::as_const(m_outputs))
        m_legacyScale = std::max(m_legacyScale, entry.toMap().value("scale").toDouble());
#if defined(OWODE_HAVE_KCONFIG)
    const auto config = KSharedConfig::openConfig(QStringLiteral("kdeglobals"));
    config->reparseConfiguration();
    if (!config->group(QStringLiteral("KScreen")).readEntry("XwaylandClientsScale", true))
        m_legacyScale = 1;
#endif
    publishLegacyScale();
}
void DisplayScaleController::publishLegacyScale() {
    if (!m_enabled || m_xrdbExecutable.isEmpty() || m_legacyScale <= 0 ||
        m_xresources.state() != QProcess::NotRunning ||
        qFuzzyCompare(m_legacyScale, m_publishedLegacyScale))
        return;
    m_publishedLegacyScale = m_legacyScale;
    // xrdb merges only Xft.dpi, preserving cursor/font/colour resources. It
    // notifies X11 clients through RESOURCE_MANAGER, including Electron builds
    // that do not consume Wayland output scale. No shell expansion or polling.
    m_xresources.start(m_xrdbExecutable, {QStringLiteral("-merge"), QStringLiteral("-nocpp")});
    m_xresources.write("Xft.dpi: " + QByteArray::number(qRound(96 * m_legacyScale)) + '\n');
    m_xresources.closeWriteChannel();
    m_xresourcesTimeout.start();
}
void DisplayScaleController::writeScale(Phase phase, double scale) {
    const auto id = output(m_target).value("id").toInt();
    run(phase, {QStringLiteral("output.%1.scale.%2").arg(id).arg(scale, 0, 'g', 17)});
}
void DisplayScaleController::failed(const QString &error) {
    const auto phase = m_phase;
    m_timeout.stop();
    m_phase = Phase::Idle;
    m_error = error;
    if (phase == Phase::Apply || phase == Phase::Verify) {
        m_pending = true;
        revert();
        return;
    }
    if (phase == Phase::RevertInspect || phase == Phase::RevertApply ||
        phase == Phase::RevertVerify) {
        // Retain a retryable Revert action rather than reporting success.
        m_error = QStringLiteral("restore-failed");
    } else {
        m_outputs.clear();
    }
    notifyIdle();
}
void DisplayScaleController::completed(int exitCode, QProcess::ExitStatus status) {
    m_timeout.stop();
    if (m_phase == Phase::Idle)
        return;
    if (exitCode != 0 || status != QProcess::NormalExit || m_buffer.size() > maximumOutputBytes) {
        failed(QStringLiteral("failed"));
        return;
    }
    const auto phase = m_phase;
    if (phase == Phase::Apply || phase == Phase::RevertApply) {
        run(phase == Phase::Apply ? Phase::Verify : Phase::RevertVerify, {QStringLiteral("-j")});
        return;
    }
    if (!decode()) {
        failed(QStringLiteral("failed"));
        return;
    }
    const auto selected = output(m_target);
    if (phase == Phase::Prepare) {
        if (selected.isEmpty()) {
            failed(QStringLiteral("changed"));
            return;
        }
        m_previous = selected.value("scale").toDouble();
        if (qFuzzyCompare(m_previous, m_requested)) {
            m_phase = Phase::Idle;
            m_target.clear();
            notifyIdle();
            return;
        }
        writeScale(Phase::Apply, m_requested);
        return;
    }
    if (phase == Phase::RevertInspect) {
        if (selected.isEmpty() || !qFuzzyCompare(selected.value("scale").toDouble(), m_requested)) {
            // Do not undo a newer choice made in another display settings app.
            m_error = QStringLiteral("changed");
            clearPending();
        } else {
            writeScale(Phase::RevertApply, m_previous);
            return;
        }
    } else if (phase == Phase::Verify) {
        if (selected.isEmpty() || !qFuzzyCompare(selected.value("scale").toDouble(), m_requested)) {
            failed(QStringLiteral("failed"));
            return;
        }
        m_pending = true;
        m_seconds = 15;
        m_countdown.start();
    } else if (phase == Phase::RevertVerify) {
        if (selected.isEmpty() || !qFuzzyCompare(selected.value("scale").toDouble(), m_previous)) {
            failed(QStringLiteral("restore-failed"));
            return;
        }
        clearPending();
    }
    m_phase = Phase::Idle;
    notifyIdle();
}
} // namespace klde
