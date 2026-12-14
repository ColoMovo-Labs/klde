// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "../common/AppAppearance.h"
#include <QByteArray>
#include <QList>
#include <QProcess>
#include <QUrl>
#include <QtQml/qqmlregistration.h>

namespace owode {

class Utilities final : public QObject {
    Q_OBJECT
    QML_NAMED_ELEMENT(Utilities)
    QML_SINGLETON
    Q_PROPERTY(bool dark READ dark NOTIFY appearanceChanged)
    Q_PROPERTY(bool chinese READ chinese NOTIFY appearanceChanged)
    Q_PROPERTY(bool floating READ floating NOTIFY appearanceChanged)
    Q_PROPERTY(bool reducedMotion READ reducedMotion NOTIFY appearanceChanged)
    Q_PROPERTY(QString wallpaper READ wallpaper NOTIFY appearanceChanged)
    Q_PROPERTY(QString accentChoice READ accentChoice NOTIFY appearanceChanged)
    Q_PROPERTY(QVariantMap palette READ palette NOTIFY appearanceChanged)
    Q_PROPERTY(QUrl document READ document NOTIFY documentChanged)
    Q_PROPERTY(QString loadedText READ loadedText NOTIFY documentChanged)
    Q_PROPERTY(QString lineEnding READ lineEnding NOTIFY documentChanged)
    Q_PROPERTY(QString message READ message NOTIFY messageChanged)
    Q_PROPERTY(bool metroListEnabled READ metroListEnabled NOTIFY metroListChanged)
    Q_PROPERTY(bool metroListBusy READ metroListBusy NOTIFY metroListChanged)
  public:
    explicit Utilities(QObject *parent = nullptr);
    bool dark() const { return m_appearance.dark(); }
    bool chinese() const { return m_appearance.chinese(); }
    bool floating() const { return m_appearance.floating(); }
    bool reducedMotion() const { return m_appearance.reducedMotion(); }
    QString wallpaper() const { return m_appearance.wallpaper(); }
    QString accentChoice() const { return m_appearance.accentChoice(); }
    QVariantMap palette() const { return m_appearance.palette(); }
    QUrl document() const { return m_document; }
    QString loadedText() const { return m_text; }
    QString lineEnding() const { return m_windowsEndings ? QStringLiteral("CRLF") : QStringLiteral("LF"); }
    QString message() const { return m_message; }
    bool metroListEnabled() const;
    bool metroListBusy() const { return m_metrolist.state() != QProcess::NotRunning; }
    Q_INVOKABLE QString fileName(const QUrl &url) const;
    Q_INVOKABLE bool openDocument(const QUrl &url);
    Q_INVOKABLE bool saveDocument(const QUrl &url, const QString &text);
    Q_INVOKABLE void clearDocument();
    Q_INVOKABLE QList<QUrl> siblingImages(const QUrl &url) const;
    Q_INVOKABLE void copyPath(const QUrl &url);
    Q_INVOKABLE void enableMetroList(const QUrl &image, const QUrl &checksums);
    Q_INVOKABLE void disableMetroList();
    Q_INVOKABLE void launchMetroList();
  signals:
    void appearanceChanged();
    void documentChanged();
    void messageChanged();
    void metroListChanged();
  private:
    bool setMessage(const QString &message);
    void runMetroList(const QStringList &args);
    AppAppearance m_appearance;
    QUrl m_document;
    QByteArray m_original;
    QString m_text;
    QString m_message;
    bool m_utf8Bom = false;
    bool m_windowsEndings = false;
    QProcess m_metrolist;
};

} // namespace owode
