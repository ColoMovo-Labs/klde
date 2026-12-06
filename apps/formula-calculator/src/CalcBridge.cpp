// SPDX-License-Identifier: GPL-3.0-or-later
#include "CalcBridge.h"
#include <QClipboard>
#include <QDir>
#include <QFileInfo>
#include <QGuiApplication>
#include <QImageReader>
#include <QJsonDocument>
#include <QLocale>
#include <QNetworkProxy>
#include <QPainter>
#include <QPalette>
#include <QProcessEnvironment>
#include <QRegularExpression>
#include <QSaveFile>
#include <QSettings>
#include <QStandardPaths>
#include <QUuid>
#include <cmath>
#include <stdexcept>

namespace {
class BasicParser {
    QString m_text;
    int m_pos = 0, m_depth = 0;
    void spaces() {
        while (m_pos < m_text.size() && m_text[m_pos].isSpace())
            ++m_pos;
    }
    bool take(QChar value) {
        spaces();
        if (m_pos < m_text.size() && m_text[m_pos] == value) {
            ++m_pos;
            return true;
        }
        return false;
    }
    double sum() {
        double v = product();
        for (;;) {
            if (take('+'))
                v += product();
            else if (take('-'))
                v -= product();
            else
                return v;
        }
    }
    double product() {
        double v = factor();
        for (;;) {
            if (take('*'))
                v *= factor();
            else if (take('/')) {
                const double rhs = factor();
                if (rhs == 0)
                    throw std::runtime_error("除数不能为零。");
                v /= rhs;
            } else
                return v;
        }
    }
    double factor() {
        if (++m_depth > 32)
            throw std::runtime_error("括号或一元运算符嵌套过深。");
        double v;
        if (take('+'))
            v = factor();
        else if (take('-'))
            v = -factor();
        else if (take('(')) {
            v = sum();
            if (!take(')'))
                throw std::runtime_error("请补全右括号。");
        } else {
            spaces();
            static const QRegularExpression number(
                QStringLiteral("^(?:[0-9]+(?:\\.[0-9]*)?|\\.[0-9]+)(?:[eE][+-]?[0-9]+)?"));
            const auto match = number.match(m_text.mid(m_pos));
            if (!match.hasMatch())
                throw std::runtime_error("请输入有效的数字和四则运算符。");
            bool ok = false;
            v = match.captured().toDouble(&ok);
            m_pos += match.capturedLength();
            if (!ok)
                throw std::runtime_error("数字超出可计算范围。");
        }
        while (take('%'))
            v /= 100;
        --m_depth;
        return v;
    }

  public:
    explicit BasicParser(QString text) : m_text(std::move(text)) {}
    double run() {
        const double v = sum();
        spaces();
        if (m_pos != m_text.size())
            throw std::runtime_error("算式中有不支持的内容。");
        if (!std::isfinite(v))
            throw std::runtime_error("结果超出可显示范围。");
        return v;
    }
};
QString settingsDirectory() {
    return QStandardPaths::writableLocation(QStandardPaths::GenericConfigLocation) +
           QStringLiteral("/owode");
}
} // namespace

CalcBridge::CalcBridge(QObject *parent)
    : QObject(parent), m_images(QDir::tempPath() + QStringLiteral("/owode-formula-XXXXXX")) {
    m_network.setProxy(QNetworkProxy::NoProxy);
    m_poll.setInterval(300);
    connect(&m_poll, &QTimer::timeout, this, &CalcBridge::pollHealth);
    connect(&m_process, &QProcess::started, this, [this] {
        m_startup.start();
        m_poll.start();
        pollHealth();
    });
    connect(&m_process, &QProcess::readyReadStandardError, this, [this] {
        m_processErrors += m_process.readAllStandardError();
        if (m_processErrors.size() > 4096)
            m_processErrors = m_processErrors.right(4096);
    });
    connect(&m_process, &QProcess::readyReadStandardOutput, this,
            [this] { m_process.readAllStandardOutput(); });
    connect(&m_process, &QProcess::errorOccurred, this, [this](QProcess::ProcessError error) {
        if (!m_stopping && error == QProcess::FailedToStart) {
            m_backendError = QStringLiteral("无法启动 Python。请通过 --python 指定已安装依赖的 "
                                            "Python 3.10–3.12 虚拟环境。 ") +
                             m_process.errorString();
            emit statusChanged();
        }
    });
    connect(&m_process, QOverload<int, QProcess::ExitStatus>::of(&QProcess::finished), this,
            [this](int, QProcess::ExitStatus) {
                m_poll.stop();
                m_ocrReady = m_evalReady = false;
                if (!m_stopping) {
                    m_backendError =
                        QStringLiteral("计算后端已退出。端口可能被占用，或 Python 依赖不完整。 ") +
                        QString::fromUtf8(m_processErrors.right(1200));
                    emit statusChanged();
                }
            });
    connect(&m_preferences, &QFileSystemWatcher::directoryChanged, this,
            &CalcBridge::refreshAppearance);
    connect(&m_preferences, &QFileSystemWatcher::fileChanged, this, &CalcBridge::refreshAppearance);
    refreshAppearance();
    if (!qApp->property("calcNoBackend").toBool())
        QTimer::singleShot(0, this, &CalcBridge::startBackend);
}
CalcBridge::~CalcBridge() { stopBackend(); }
void CalcBridge::refreshAppearance() {
    const auto dir = settingsDirectory();
    QSettings settings(dir + "/shell.conf", QSettings::IniFormat);
    QSettings lock(dir + "/lockscreen.conf", QSettings::IniFormat);
    const auto dark = qApp->property("calcDark");
    m_dark = dark.isValid()
                 ? dark.toBool()
                 : lock.value("Appearance/darkMode",
                              QGuiApplication::palette().color(QPalette::Window).lightness() < 128)
                       .toBool();
    const auto locale = qApp->property("calcLocale").isValid()
                            ? qApp->property("calcLocale").toString()
                            : settings.value("language/locale").toString();
    m_chinese =
        locale.isEmpty() ? QLocale::system().language() == QLocale::Chinese : locale == "zh_CN";
    m_wallpaper = settings.value("appearance/wallpaper", "snow").toString();
    if (!QStringList{"snow", "abstract", "quiet", "kemono"}.contains(m_wallpaper))
        m_wallpaper = "snow";
    QString ancestor = dir;
    while (!QFileInfo::exists(ancestor) && QDir(ancestor).cdUp())
        ancestor = QFileInfo(ancestor).dir().absolutePath();
    for (const auto &path : {ancestor, dir, dir + "/shell.conf", dir + "/lockscreen.conf"})
        if (QFileInfo::exists(path) && !m_preferences.files().contains(path) &&
            !m_preferences.directories().contains(path))
            m_preferences.addPath(path);
    emit appearanceChanged();
}
QString CalcBridge::evalBasicExpression(const QString &expression) {
    m_basicError.clear();
    QString input = expression.trimmed();
    input.replace(QChar(0x00d7), '*');
    input.replace(QChar(0x00f7), '/');
    input.replace(QChar(0x2212), '-');
    QString answer;
    try {
        if (input.isEmpty() || input.size() > 256)
            throw std::runtime_error("请输入不超过 256 字的算式。");
        const double value = BasicParser(input).run();
        answer = QString::number(value == 0 ? 0 : value, 'g', 14);
    } catch (const std::exception &error) {
        m_basicError = QString::fromUtf8(error.what());
    }
    emit basicErrorChanged();
    return answer;
}
QNetworkRequest CalcBridge::request(const QString &path) const {
    QNetworkRequest r(QUrl(QStringLiteral("http://127.0.0.1:%1%2").arg(m_port).arg(path)));
    r.setHeader(QNetworkRequest::ContentTypeHeader, QStringLiteral("application/json"));
    r.setRawHeader("Authorization", QByteArray("Bearer ") + m_token.toUtf8());
    r.setAttribute(QNetworkRequest::RedirectPolicyAttribute, QNetworkRequest::ManualRedirectPolicy);
    return r;
}
void CalcBridge::startBackend() {
    m_stopping = false;
    m_ocrReady = m_evalReady = false;
    m_backendError.clear();
    m_processErrors.clear();
    if (!m_images.isValid()) {
        m_backendError = QStringLiteral("无法建立私有手写图片临时目录。");
        emit statusChanged();
        return;
    }
    m_token = QUuid::createUuid().toString(QUuid::WithoutBraces) +
              QUuid::createUuid().toString(QUuid::WithoutBraces);
    m_port = qApp->property("calcPort").isValid() ? qApp->property("calcPort").toInt() : 18492;
    QString backend = qApp->property("calcBackend").toString();
    if (backend.isEmpty()) {
        backend = QCoreApplication::applicationDirPath() +
                  QStringLiteral("/../share/owode-formula-calculator/backend/calc_server.py");
        if (!QFileInfo(backend).isFile())
            backend = QStringLiteral(OWODE_CALC_SOURCE_DIR "/backend/calc_server.py");
    }
    if (!QFileInfo(backend).isFile()) {
        m_backendError = QStringLiteral("找不到 calc_server.py，请使用 --backend 指定路径。");
        emit statusChanged();
        return;
    }
    QString python = qApp->property("calcPython").toString();
    if (python.isEmpty())
        python = qEnvironmentVariable("OWODE_CALC_PYTHON", "python3");
    QString models = qApp->property("calcModels").toString();
    if (models.isEmpty()) {
        models = QFileInfo(backend).dir().filePath("models");
        const auto userModels =
            QStandardPaths::writableLocation(QStandardPaths::AppLocalDataLocation) + "/models";
        if (QFileInfo(userModels).isDir())
            models = userModels;
    }
    auto environment = QProcessEnvironment::systemEnvironment();
    environment.insert("OWODE_CALC_TOKEN", m_token);
    environment.insert("PYTHONUNBUFFERED", "1");
    environment.insert("TOKENIZERS_PARALLELISM", "false");
    environment.insert("OMP_NUM_THREADS", "2");
    m_process.setProcessEnvironment(environment);
    QStringList arguments{backend, "--port",       QString::number(m_port), "--model-dir",
                          models,  "--image-root", m_images.path()};
    if (qApp->property("calcNoOcr").toBool())
        arguments.append("--no-ocr");
    m_process.start(python, arguments, QIODevice::ReadOnly);
    emit statusChanged();
}
void CalcBridge::stopBackend() {
    m_stopping = true;
    m_poll.stop();
    invalidatePending();
    if (m_health)
        m_health->abort();
    if (m_active)
        m_active->abort();
    if (m_process.state() != QProcess::NotRunning) {
        m_process.terminate();
        if (!m_process.waitForFinished(1500)) {
            m_process.kill();
            m_process.waitForFinished(1500);
        }
    }
}
void CalcBridge::restartBackend() {
    stopBackend();
    startBackend();
}
void CalcBridge::pollHealth() {
    if (m_stopping || m_health || m_process.state() != QProcess::Running)
        return;
    auto *reply = m_network.get(request("/health"));
    m_health = reply;
    QTimer::singleShot(2000, reply, [reply] {
        if (!reply->isFinished())
            reply->abort();
    });
    connect(reply, &QNetworkReply::finished, this, [this, reply] {
        m_health.clear();
        if (m_stopping || m_process.state() != QProcess::Running) {
            reply->deleteLater();
            return;
        }
        if (reply->error() == QNetworkReply::NoError) {
            const auto data = QJsonDocument::fromJson(reply->readAll()).object();
            if (data.value("service").toString() == "owoDE.formula-calculator") {
                m_evalReady = data.value("eval_ready").toBool();
                m_ocrReady = data.value("ocr_ready").toBool();
                m_backendError = data.value("eval_error").toString();
                if (m_backendError.isEmpty())
                    m_backendError = data.value("ocr_error").toString();
            }
        } else if (m_startup.isValid() && m_startup.elapsed() > 65000) {
            m_backendError =
                QStringLiteral("计算后端未能就绪，请检查端口、Python 依赖和本地模型文件。");
        }
        m_poll.setInterval(m_ocrReady || !m_backendError.isEmpty() ? 2500 : 300);
        emit statusChanged();
        reply->deleteLater();
    });
}
QString CalcBridge::newCapturePath() {
    return m_images.isValid()
               ? m_images.filePath(QUuid::createUuid().toString(QUuid::WithoutBraces) + ".png")
               : QString();
}
void CalcBridge::copyText(const QString &text) { QGuiApplication::clipboard()->setText(text); }
void CalcBridge::fail(const QString &message, const QString &latex) {
    emit calculationFinished(false, latex, {}, {}, message);
}
void CalcBridge::recognizeImage(const QString &imagePath) {
    invalidatePending();
    if (!m_ocrReady) {
        fail(m_backendError.isEmpty() ? QStringLiteral("OCR 模型尚未就绪。") : m_backendError);
        return;
    }
    QImageReader reader(imagePath);
    const auto size = reader.size();
    if (!size.isValid() || qint64(size.width()) * size.height() > 4000000) {
        fail(QStringLiteral("手写图片无效或尺寸过大。"));
        return;
    }
    const auto image = reader.read();
    if (image.isNull()) {
        fail(QStringLiteral("无法读取手写图片。"));
        return;
    }
    QString path = imagePath;
    if (QFileInfo(imagePath).absolutePath() != m_images.path())
        path = newCapturePath();
    QImage white(image.size(), QImage::Format_RGB32);
    white.fill(Qt::white);
    {
        QPainter painter(&white);
        painter.drawImage(0, 0, image);
    }
    QSaveFile output(path);
    if (!output.open(QIODevice::WriteOnly) || !white.save(&output, "PNG") || !output.commit()) {
        fail(QStringLiteral("无法保存手写图片。"));
        return;
    }
    enqueue("/recognize_and_eval", QJsonObject{{"image_path", path}});
}
void CalcBridge::evaluateLatex(const QString &latex) {
    invalidatePending();
    if (!m_evalReady) {
        fail(m_backendError.isEmpty() ? QStringLiteral("公式计算引擎尚未就绪。") : m_backendError,
             latex);
        return;
    }
    if (latex.size() > 2048) {
        fail(QStringLiteral("公式超过 2048 字符。"), latex);
        return;
    }
    enqueue("/eval_latex", QJsonObject{{"latex", latex}});
}
void CalcBridge::discardImage(const QJsonObject &payload) {
    const auto path = payload.value("image_path").toString();
    if (!path.isEmpty() && QFileInfo(path).absolutePath() == m_images.path())
        QFile::remove(path);
}
void CalcBridge::invalidatePending() {
    ++m_revision;
    discardImage(m_pendingPayload);
    m_pendingPath.clear();
    m_pendingPayload = {};
    emit busyChanged();
}
void CalcBridge::enqueue(const QString &path, const QJsonObject &payload) {
    ++m_revision;
    if (m_active) {
        discardImage(m_pendingPayload);
        m_pendingPath = path;
        m_pendingPayload = payload;
        emit busyChanged();
        return;
    }
    dispatch(path, payload, m_revision);
}
void CalcBridge::dispatch(const QString &path, const QJsonObject &payload, quint64 revision) {
    auto *reply =
        m_network.post(request(path), QJsonDocument(payload).toJson(QJsonDocument::Compact));
    m_active = reply;
    emit busyChanged();
    QTimer::singleShot(35000, reply, [reply] {
        if (!reply->isFinished())
            reply->abort();
    });
    connect(reply, &QNetworkReply::finished, this, [this, reply, payload, revision] {
        m_active.clear();
        discardImage(payload);
        if (!m_stopping && revision == m_revision) {
            QJsonParseError parse;
            const auto data = QJsonDocument::fromJson(reply->readAll(), &parse).object();
            if (reply->error() != QNetworkReply::NoError && data.isEmpty())
                fail(QStringLiteral("本地计算请求失败或超时：") + reply->errorString());
            else if (parse.error != QJsonParseError::NoError || !data.contains("ok"))
                fail(QStringLiteral("后端返回了无效的数据。"));
            else {
                m_exactDisplay = data.value("pretty").toString(data.value("exact").toString());
                if (data.contains("ocr_ms"))
                    m_ocrMs = data.value("ocr_ms").toDouble(-1);
                emit resultChanged();
                emit calculationFinished(data.value("ok").toBool(), data.value("latex").toString(),
                                         data.value("exact").toString(),
                                         data.value("approx").toString(),
                                         data.value("error").toString());
            }
        }
        reply->deleteLater();
        if (!m_stopping && !m_pendingPath.isEmpty()) {
            const auto path = m_pendingPath;
            const auto next = m_pendingPayload;
            m_pendingPath.clear();
            m_pendingPayload = {};
            dispatch(path, next, m_revision);
        }
        emit busyChanged();
    });
}
