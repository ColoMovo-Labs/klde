// SPDX-License-Identifier: GPL-3.0-or-later
#include "../common/IconTheme.h"
#include <QCommandLineParser>
#include <QDir>
#include <QGuiApplication>
#include <QQmlApplicationEngine>
#include <QQuickStyle>
#include <QtQml/QQmlExtensionPlugin>

Q_IMPORT_QML_PLUGIN(OwoUtilitiesPlugin)

int main(int argc, char **argv) {
    QGuiApplication app(argc, argv);
    app.setOrganizationName(QStringLiteral("owoDE"));
    app.setApplicationName(QStringLiteral("owode-utilities"));
    owode::configureIconTheme();
    QQuickStyle::setStyle(QStringLiteral("Basic"));

    QCommandLineParser parser;
    parser.addHelpOption();
    parser.addOption({QStringLiteral("viewer"), QStringLiteral("Open the image viewer")});
    parser.addOption({QStringLiteral("metrolist"), QStringLiteral("Manage optional MetroList integration")});
    parser.addPositionalArgument(QStringLiteral("file"), QStringLiteral("Local document or image"),
                                 QStringLiteral("[file]"));
    parser.process(app);
    const bool viewer = parser.isSet("viewer");
    const bool metrolist = parser.isSet("metrolist");
    const auto files = parser.positionalArguments();
    if ((viewer && metrolist) || files.size() > 1 || (metrolist && !files.isEmpty()))
        parser.showHelp(2);
    const auto type = viewer ? QStringLiteral("Viewer")
                             : metrolist ? QStringLiteral("MetroList") : QStringLiteral("Editor");
    app.setDesktopFileName(viewer ? QStringLiteral("org.owode.ImageViewer")
                                  : metrolist ? QStringLiteral("org.owode.MetroListSetup")
                                              : QStringLiteral("org.owode.Editor"));

    QQmlApplicationEngine engine;
    if (!files.isEmpty()) {
        engine.setInitialProperties({{QStringLiteral("initialFile"),
            QUrl::fromLocalFile(QDir::current().absoluteFilePath(files.constFirst()))}});
    }
    engine.loadFromModule(QStringLiteral("OwoDE.Utilities"), type);
    return engine.rootObjects().size() == 1 ? app.exec() : 1;
}
