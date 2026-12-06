// SPDX-License-Identifier: GPL-3.0-or-later
#include "CalcBridge.h"
#include <QCommandLineParser>
#include <QGuiApplication>
#include <QIcon>
#include <QImage>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QQuickStyle>
#include <QQuickWindow>
#include <QTimer>

int main(int argc, char **argv) {
    QCoreApplication::setAttribute(Qt::AA_SynthesizeMouseForUnhandledTouchEvents);
    QGuiApplication app(argc, argv);
    app.setApplicationName("owode-formula-calculator");
    app.setOrganizationName("owoDE");
    app.setDesktopFileName("org.owode.FormulaCalculator");
#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
    QQuickStyle::setStyle("Basic");
#else
    QQuickStyle::setStyle("Default");
#endif
    QCommandLineParser parser;
    parser.addHelpOption();
    parser.setApplicationDescription("owoDE offline standard and handwritten formula calculator");
    parser.addOptions({{"python", "Python 3.10–3.12 virtual-environment executable", "path"},
                       {"backend", "Path to calc_server.py", "path"},
                       {"model-dir", "Local ONNX model directory", "path"},
                       {"backend-port", "Loopback backend port", "port", "18492"},
                       {"dark", "Dark appearance"},
                       {"light", "Light appearance"},
                       {"locale", "en or zh_CN", "locale"},
                       {"no-ocr", "Manual formula backend without OCR"},
                       {"no-backend", "Standard calculator only"},
                       {"handwriting", "Open the formula view"},
                       {"smoke-test", "Capture the loaded QML view and exit"},
                       {"capture", "PNG path for smoke test", "path"}});
    parser.process(app);
    bool portOk = false;
    const int port = parser.value("backend-port").toInt(&portOk);
    if (!portOk || port < 1 || port > 65535 || (parser.isSet("dark") && parser.isSet("light")) ||
        (parser.isSet("locale") && !QStringList{"en", "zh_CN"}.contains(parser.value("locale"))))
        return 2;
    app.setProperty("calcPython", parser.value("python"));
    app.setProperty("calcBackend", parser.value("backend"));
    app.setProperty("calcModels", parser.value("model-dir"));
    app.setProperty("calcPort", port);
    app.setProperty("calcNoOcr", parser.isSet("no-ocr"));
    app.setProperty("calcNoBackend", parser.isSet("no-backend"));
    if (parser.isSet("dark") || parser.isSet("light"))
        app.setProperty("calcDark", parser.isSet("dark"));
    if (parser.isSet("locale"))
        app.setProperty("calcLocale", parser.value("locale"));
    CalcBridge bridge;
    QQmlApplicationEngine engine;
    engine.rootContext()->setContextProperty("CalcBridge", &bridge);
    engine.rootContext()->setContextProperty("initialHandwriting", parser.isSet("handwriting"));
    qmlRegisterSingletonType(QUrl("qrc:/qml/Theme.qml"), "Owo.Formula", 1, 0, "Theme");
    bool warnings = false;
    QObject::connect(&engine, &QQmlApplicationEngine::warnings, &app, [&] { warnings = true; });
    engine.load(QUrl("qrc:/qml/Main.qml"));
    if (engine.rootObjects().isEmpty())
        return 1;
    if (parser.isSet("smoke-test")) {
        auto *window = qobject_cast<QQuickWindow *>(engine.rootObjects().first());
        QTimer::singleShot(1200, &app, [&, window] {
            const auto frame = window ? window->grabWindow() : QImage();
            app.exit(!warnings && !frame.isNull() &&
                             (!parser.isSet("capture") || frame.save(parser.value("capture")))
                         ? 0
                         : 1);
        });
    }
    return app.exec();
}
