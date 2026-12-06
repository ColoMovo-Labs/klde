// SPDX-License-Identifier: GPL-3.0-or-later
#include "audit_palette.h"
#include <QQmlContext>
#include <QQmlEngine>
#include <QtQuickTest/quicktest.h>
class ControlsSetup : public QObject {
    Q_OBJECT
  public slots:
    void qmlEngineAvailable(QQmlEngine *engine) {
        engine->rootContext()->setContextProperty("AuditPalettes", auditPalettes());
        engine->rootContext()->setContextProperty(
            "AuditOutputDirectory", QString::fromUtf8(qgetenv("OWODE_CONTROLS_EVIDENCE")));
    }
};
QUICK_TEST_MAIN_WITH_SETUP(owode_controls, ControlsSetup)
#include "test_main.moc"
