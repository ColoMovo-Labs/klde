// SPDX-License-Identifier: GPL-3.0-or-later
#include "ShortcutRegistry.h"

#include <QKeySequence>

namespace klde {
namespace {
bool workspaceAction(const QString &id) {
    return id.startsWith(QLatin1StringView("workspace.")) || id.startsWith(QLatin1StringView("move."));
}
} // namespace
ShortcutRegistry::ShortcutRegistry(QObject *parent) : QObject(parent) {
    m_actions = {
        {QStringLiteral("shell.launcher"), tr("Launcher"), QStringLiteral("Ctrl+Alt+Space"), {}},
        {QStringLiteral("shell.quick-settings"), tr("Quick Settings"), QStringLiteral("F2"), {}},
        {QStringLiteral("preview.blur-lab"),
         tr("Blur laboratory"),
         QStringLiteral("Ctrl+Alt+B"),
         {}},
        {QStringLiteral("effects.reduced-motion"),
         tr("Reduced motion"),
         QStringLiteral("Ctrl+Alt+R"),
         {}},
    };
    m_actions.append({"shell.super-launcher", tr("Launcher (Super+Space)"), "Meta+Space", {}});
    m_actions.append({"shell.mock-lab", tr("Mock Lab"), "Ctrl+Alt+M", {}});
    m_actions.append({"shell.notifications", tr("Notifications"), "Meta+N", {}});
    m_actions.append({"shell.media", tr("Media playback"), "Meta+M", {}});
    m_actions.append({"shell.scratchpad", tr("Scratchpad preview"), "Meta+Shift+S", {}});
    m_actions.append({"window.float", tr("Toggle floating preview"), "Meta+V", {}});
    m_actions.append({"window.close", tr("Close preview window"), "Meta+Q", {}});
    for (int i = 1; i <= 9; ++i) {
        m_actions.append({QStringLiteral("workspace.%1").arg(i),
                          tr("Workspace %1").arg(i),
                          QStringLiteral("Meta+%1").arg(i),
                          {}});
        m_actions.append({QStringLiteral("move.%1").arg(i),
                          tr("Move to workspace %1").arg(i),
                          QStringLiteral("Meta+Shift+%1").arg(i),
                          {}});
    }
    resetDefaults();
}

QVariantList ShortcutRegistry::actions() const {
    QVariantList result;
    for (const auto &action : m_actions) {
        const auto scope = m_compositorWorkspaceShortcuts && workspaceAction(action.id)
                               ? QStringLiteral("compositor")
                               : QStringLiteral("application");
        result.append(QVariantMap{{QStringLiteral("id"), action.id},
                                  {QStringLiteral("label"), action.label},
                                  {QStringLiteral("sequence"), action.sequence},
                                  {QStringLiteral("defaultSequence"), action.defaultSequence},
                                  {QStringLiteral("scope"), scope}});
    }
    return result;
}

QVariantList ShortcutRegistry::workspaceBindings() const {
    QVariantList result;
    // KWin consumes Shift when it produces punctuation. Register the resulting
    // US-layout symbols for the default move chords, using the same editable IDs.
    const auto shiftedUsDigits = QStringLiteral("!@#$%^&*(");
    for (const auto &action : m_actions) {
        if (!workspaceAction(action.id))
            continue;
        const auto sequence = action.id.startsWith(QLatin1StringView("move."))
                                  ? QStringLiteral("Meta+%1").arg(
                                        shiftedUsDigits.at(action.id.back().digitValue() - 1))
                                  : action.defaultSequence;
        result.append(QVariantMap{{"id", action.id}, {"label", action.label},
                                  {"sequence", sequence}});
    }
    return result;
}

void ShortcutRegistry::setCompositorWorkspaceShortcuts(bool enabled) {
    if (m_compositorWorkspaceShortcuts == enabled)
        return;
    m_compositorWorkspaceShortcuts = enabled;
    emit bindingsChanged();
}

QString ShortcutRegistry::sequence(const QString &actionId) const {
    for (const auto &action : m_actions) {
        if (action.id == actionId) {
            return action.sequence;
        }
    }
    return {};
}

bool ShortcutRegistry::rebind(const QString &actionId, const QVariant &portableSequence) {
    if (portableSequence.metaType().id() != QMetaType::QString) {
        setError(tr("Enter a shortcut as text."));
        return false;
    }
    auto action = m_actions.begin();
    while (action != m_actions.end() && action->id != actionId) {
        ++action;
    }
    if (action == m_actions.end()) {
        setError(tr("Unknown shortcut action."));
        return false;
    }

    if (m_compositorWorkspaceShortcuts && workspaceAction(actionId)) {
        setError(tr("KWin manages this workspace shortcut."));
        return false;
    }

    const QString input = portableSequence.toString().trimmed();
    QString normalized;
    if (!input.isEmpty()) {
        const auto parsed = QKeySequence::fromString(input, QKeySequence::PortableText);
        if (parsed.count() != 1 || parsed[0].key() == Qt::Key_unknown ||
            static_cast<int>(parsed[0].key()) == 0) {
            setError(tr("Enter one valid shortcut using PortableText, such as Ctrl+Alt+L."));
            return false;
        }
        const auto combination = parsed[0];
        const bool functionKey =
            combination.key() >= Qt::Key_F1 && combination.key() <= Qt::Key_F35;
        const bool commandModifier =
            combination.keyboardModifiers().testFlag(Qt::ControlModifier) ||
            combination.keyboardModifiers().testFlag(Qt::AltModifier) ||
            combination.keyboardModifiers().testFlag(Qt::MetaModifier);
        if (!functionKey && !commandModifier) {
            setError(
                tr("Use Ctrl, Alt or Meta with ordinary keys so search typing remains usable."));
            return false;
        }
        normalized = parsed.toString(QKeySequence::PortableText);
        for (const auto &existing : m_actions) {
            if (existing.id != actionId && existing.sequence == normalized) {
                setError(tr("That shortcut is already assigned to %1.").arg(existing.label));
                return false;
            }
        }
    }

    setError({});
    if (action->sequence != normalized) {
        action->sequence = normalized;
        emit bindingsChanged();
    }
    return true;
}

void ShortcutRegistry::resetDefaults() {
    bool changed = false;
    for (auto &action : m_actions) {
        if (action.sequence != action.defaultSequence) {
            action.sequence = action.defaultSequence;
            changed = true;
        }
    }
    setError({});
    if (changed) {
        emit bindingsChanged();
    }
}

void ShortcutRegistry::setError(const QString &message) {
    if (m_lastError != message) {
        m_lastError = message;
        emit lastErrorChanged();
    }
}
} // namespace klde
