// SPDX-License-Identifier: GPL-3.0-or-later
#include "audit_palette.h"
#include <QGuiApplication>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QQuickStyle>
#include <QQuickWindow>
#include <QTimer>

int main(int argc, char *argv[]) {
    QGuiApplication app(argc, argv);
    QQuickStyle::setStyle("Material");
    QQmlApplicationEngine engine;
    engine.rootContext()->setContextProperty("AuditPalettes", auditPalettes());
    const auto arguments = app.arguments();
    const auto morphIndex = arguments.indexOf("--morph-scene");
    const QUrl morphScene = morphIndex >= 0 && morphIndex + 1 < arguments.size()
                                ? QUrl::fromLocalFile(arguments.at(morphIndex + 1))
                                : QUrl();
    engine.setInitialProperties({{"morphScene", morphScene},
                                 {"textScale", arguments.contains("--large-text") ? 1.5 : 1.0},
                                 {"density", arguments.contains("--dense") ? 2 : 1},
                                 {"dark", app.arguments().contains("--dark")},
                                 {"english", app.arguments().contains("--english")},
                                 {"reduceMotion", app.arguments().contains("--reduced-motion")}});
    engine.loadFromModule("Owo.ControlsGallery", "Gallery");
    if (engine.rootObjects().isEmpty())
        return 1;
    if (app.arguments().contains("--capture")) {
        const auto index = app.arguments().indexOf("--capture");
        if (index + 1 >= app.arguments().size())
            return 2;
        const QString path = app.arguments().at(index + 1);
        auto *window = qobject_cast<QQuickWindow *>(engine.rootObjects().first());
        QTimer::singleShot(1200, &app, [window, path, &app] {
            app.exit(window && window->grabWindow().save(path) ? 0 : 3);
        });
    }
    return app.exec();
}
