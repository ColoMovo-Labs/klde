// SPDX-License-Identifier: GPL-3.0-or-later
#include <QApplication>
#include <QClipboard>
#include <QCommandLineParser>
#include <QDBusConnection>
#include <QDrag>
#include <QDropEvent>
#include <QEvent>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QKeyEvent>
#include <QKeySequence>
#include <QLabel>
#include <QLineEdit>
#include <QMimeData>
#include <QMouseEvent>
#include <QPainter>
#include <QPushButton>
#include <QSaveFile>
#include <QTimer>
#include <QUrl>
#include <QVBoxLayout>
#include <QWidget>
#include <functional>

class FileOffer final : public QPushButton {
  public:
    explicit FileOffer(const QString &path, QWidget *parent)
        : QPushButton("Copy or drag a test file", parent), m_url(QUrl::fromLocalFile(path)) {}

  protected:
    void keyPressEvent(QKeyEvent *event) override {
        if (event->matches(QKeySequence::Copy)) {
            QApplication::clipboard()->setMimeData(mimeData());
            event->accept();
            return;
        }
        QPushButton::keyPressEvent(event);
    }
    void mousePressEvent(QMouseEvent *event) override {
        m_pressPosition = event->position().toPoint();
        QPushButton::mousePressEvent(event);
    }
    void mouseMoveEvent(QMouseEvent *event) override {
        if (event->buttons().testFlag(Qt::LeftButton) && isDown() &&
            (event->position().toPoint() - m_pressPosition).manhattanLength() >=
                QApplication::startDragDistance()) {
            setDown(false);
            auto *drag = new QDrag(this);
            drag->setMimeData(mimeData());
            drag->exec(Qt::CopyAction);
            return;
        }
        QPushButton::mouseMoveEvent(event);
    }

  private:
    QMimeData *mimeData() const {
        auto *data = new QMimeData;
        data->setUrls({m_url});
        return data;
    }
    QUrl m_url;
    QPoint m_pressPosition;
};

class FileReceiver final : public QPushButton {
  public:
    FileReceiver(std::function<void()> changed, QWidget *parent)
        : QPushButton("Paste or drop a test file here", parent), m_changed(std::move(changed)) {
        setAcceptDrops(true);
    }

    QJsonArray pasted;
    QJsonArray dropped;

  protected:
    void keyPressEvent(QKeyEvent *event) override {
        if (event->matches(QKeySequence::Paste)) {
            receive(QApplication::clipboard()->mimeData(), pasted);
            event->accept();
            return;
        }
        QPushButton::keyPressEvent(event);
    }
    void dragEnterEvent(QDragEnterEvent *event) override {
        if (event->mimeData()->hasUrls())
            event->acceptProposedAction();
    }
    void dropEvent(QDropEvent *event) override {
        if (event->mimeData()->hasUrls()) {
            receive(event->mimeData(), dropped);
            event->acceptProposedAction();
        }
    }

  private:
    void receive(const QMimeData *data, QJsonArray &urls) {
        urls = {};
        if (data) {
            for (const auto &url : data->urls())
                urls.append(url.toString(QUrl::FullyEncoded));
        }
        m_changed();
    }
    std::function<void()> m_changed;
};

class AuditClient final : public QWidget {
  public:
    explicit AuditClient(QString path, const QString &exchangeFile) : m_path(std::move(path)) {
        setWindowTitle("owoDE native CI application");
        resize(480, 360);
        setStyleSheet("QWidget { background: #f8e9c5; color: #253249; } QLineEdit { background: "
                      "white; padding: 12px; }");
        auto *layout = new QVBoxLayout(this);
        const auto platform = QGuiApplication::platformName();
        const auto description = platform == "xcb" ? "A real Qt X11 application"
                                                   : "A real Qt Wayland application";
        layout->addWidget(
            new QLabel(exchangeFile.isEmpty() ? description : "Clipboard and drag-and-drop", this));
        if (!exchangeFile.isEmpty()) {
            setWindowTitle("owoDE Data Exchange (" + platform + ")");
            m_source = new QLineEdit(platform + QString::fromUtf8(" | owoDE 剪贴板 é"), this);
            m_source->setReadOnly(true);
            layout->addWidget(m_source);
        }
        m_input = new QLineEdit(this);
        m_input->setPlaceholderText(m_source ? "Paste copied text here" : "Keyboard focus target");
        layout->addWidget(m_input);
        layout->addStretch();
        if (m_source) {
            m_offer = new FileOffer(exchangeFile, this);
            m_receiver = new FileReceiver([this] { schedule(); }, this);
            m_offer->setMinimumHeight(60);
            m_receiver->setMinimumHeight(60);
            layout->addWidget(m_offer);
            layout->addWidget(m_receiver);
        } else {
            layout->addWidget(new QPushButton("Real application button", this));
        }
        connect(m_input, &QLineEdit::textChanged, this, [this] { schedule(); });
        qApp->installEventFilter(this);
    }

  protected:
    void paintEvent(QPaintEvent *event) override {
        QWidget::paintEvent(event);
        if (qEnvironmentVariable("OWODE_NATIVE_BLUR_CHECKER") != "1")
            return;
        QPainter painter(this);
        for (int y = 0; y < height(); y += 12)
            for (int x = 0; x < width(); x += 12)
                painter.fillRect(x, y, 12, 12, ((x / 12 + y / 12) % 2)
                    ? QColor("#ea6b2a") : QColor("#174ec0"));
    }
    bool eventFilter(QObject *object, QEvent *event) override {
        if (event->type() == QEvent::MouseButtonPress)
            ++m_clicks;
        if (event->type() == QEvent::MouseButtonPress || event->type() == QEvent::WindowActivate ||
            event->type() == QEvent::WindowDeactivate || event->type() == QEvent::Resize ||
            event->type() == QEvent::Show || event->type() == QEvent::DevicePixelRatioChange)
            schedule();
        return QWidget::eventFilter(object, event);
    }

  private:
    void schedule() {
        if (m_pending)
            return;
        m_pending = true;
        QTimer::singleShot(0, this, [this] {
            m_pending = false;
            QSaveFile file(m_path);
            if (file.open(QIODevice::WriteOnly)) {
                QJsonObject state{{"active", isActiveWindow()},
                                  {"platform", QGuiApplication::platformName()},
                                  {"pid", QCoreApplication::applicationPid()},
                                  {"waylandDisplay", qEnvironmentVariable("WAYLAND_DISPLAY")},
                                  {"x11Display", qEnvironmentVariable("DISPLAY")},
                                  {"sessionDesktop", qEnvironmentVariable("XDG_SESSION_DESKTOP")},
                                  {"currentDesktop", qEnvironmentVariable("XDG_CURRENT_DESKTOP")},
                                  {"sessionType", qEnvironmentVariable("XDG_SESSION_TYPE")},
                                  {"clicks", m_clicks},
                                  {"text", m_input->text()},
                                  {"width", width()},
                                  {"height", height()},
                                  {"devicePixelRatio", devicePixelRatioF()}};
                if (m_source) {
                    const auto center = [this](const QWidget *control) {
                        const auto point = control->mapTo(this, control->rect().center());
                        return QJsonArray{point.x(), point.y()};
                    };
                    state["exchange"] = QJsonObject{{"sourceText", center(m_source)},
                                                   {"targetText", center(m_input)},
                                                   {"sourceFile", center(m_offer)},
                                                   {"targetFile", center(m_receiver)},
                                                   {"pasted", m_receiver->pasted},
                                                   {"dropped", m_receiver->dropped}};
                }
                file.write(QJsonDocument(state).toJson());
                file.commit();
            }
        });
    }
    QString m_path;
    QLineEdit *m_input = nullptr;
    QLineEdit *m_source = nullptr;
    FileOffer *m_offer = nullptr;
    FileReceiver *m_receiver = nullptr;
    int m_clicks = 0;
    bool m_pending = false;
};

int main(int argc, char **argv) {
    QApplication app(argc, argv);
    app.setApplicationName("owode-native-test-client");
    if (qEnvironmentVariable("OWODE_NATIVE_TEST_ISOLATED") != "1")
        return 2;
    QCommandLineParser parser;
    parser.addOption({"state", "Cloud test state file", "path"});
    parser.addOption({"desktop-file", "Desktop application ID for launcher matching", "id"});
    parser.addOption({"activation-probe", "Claim the private cloud D-Bus activation fixture"});
    parser.addOption({"exchange-file", "Offer this test file for clipboard and drag", "path"});
    parser.addOption({"minimum-size", "Minimum client size for window layout tests", "WIDTHxHEIGHT"});
    parser.process(app);
    if (parser.isSet("desktop-file"))
        app.setDesktopFileName(parser.value("desktop-file"));
    if (parser.value("state").isEmpty())
        return 3;
    if (parser.isSet("activation-probe") &&
        !QDBusConnection::sessionBus().registerService("org.owode.ActivationProbe"))
        return 4;
    AuditClient client(parser.value("state"), parser.value("exchange-file"));
    if (parser.isSet("minimum-size")) {
        const auto size = parser.value("minimum-size").split('x');
        if (size.size() != 2)
            return 5;
        const QSize minimum(size.first().toInt(), size.last().toInt());
        if (minimum.isEmpty())
            return 5;
        client.setMinimumSize(minimum);
    }
    client.show();
    return app.exec();
}
