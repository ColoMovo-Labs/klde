// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "../common/AppAppearance.h"
#include "FolderPage.h"
#include <QVariantList>

namespace owode {
class FilesController final : public QObject {
    Q_OBJECT
    QML_NAMED_ELEMENT(Files)
    QML_SINGLETON
    Q_PROPERTY(QVariantList tabs READ tabs NOTIFY tabsChanged)
    Q_PROPERTY(int currentIndex READ currentIndex WRITE setCurrentIndex NOTIFY currentChanged)
    Q_PROPERTY(owode::FolderPage *currentFolder READ currentFolder NOTIFY currentChanged)
    Q_PROPERTY(bool canPaste READ canPaste NOTIFY clipboardChanged)
    Q_PROPERTY(bool busy READ busy NOTIFY jobsChanged)
    Q_PROPERTY(QString message READ message NOTIFY messageChanged)
    Q_PROPERTY(bool dark READ dark NOTIFY appearanceChanged)
    Q_PROPERTY(bool chinese READ chinese NOTIFY appearanceChanged)
    Q_PROPERTY(QString wallpaper READ wallpaper NOTIFY appearanceChanged)
    Q_PROPERTY(QString accentChoice READ accentChoice NOTIFY appearanceChanged)
    Q_PROPERTY(QVariantMap palette READ palette NOTIFY appearanceChanged)
    Q_PROPERTY(bool floating READ floating NOTIFY appearanceChanged)
    Q_PROPERTY(bool reducedMotion READ reducedMotion NOTIFY appearanceChanged)
    Q_PROPERTY(QVariantList places READ places NOTIFY appearanceChanged)
  public:
    explicit FilesController(QObject *parent = nullptr);
    QVariantList tabs() const;
    FolderPage *currentFolder() const { return m_pages.value(m_current); }
    int currentIndex() const { return m_current; }
    void setCurrentIndex(int index);
    bool canPaste() const;
    bool busy() const;
    QString message() const { return m_message; }
    bool dark() const { return m_appearance.dark(); }
    bool chinese() const { return m_appearance.chinese(); }
    QString wallpaper() const { return m_appearance.wallpaper(); }
    QString accentChoice() const { return m_appearance.accentChoice(); }
    QVariantMap palette() const { return m_appearance.palette(); }
    bool floating() const { return m_appearance.floating(); }
    bool reducedMotion() const { return m_appearance.reducedMotion(); }
    QVariantList places() const;
    Q_INVOKABLE bool newTab(const QString &path = {});
    Q_INVOKABLE bool closeTab(int index);
    Q_INVOKABLE void cycleTab(bool backward);
    Q_INVOKABLE void copyLocation();
    Q_INVOKABLE void copyText(const QString &text);
    Q_INVOKABLE bool openTerminal();
    Q_INVOKABLE void cancelAll();
    Q_INVOKABLE void dismissMessage();
  signals:
    void tabsChanged();
    void currentChanged();
    void clipboardChanged();
    void jobsChanged();
    void messageChanged();
    void appearanceChanged();

  private:
    AppAppearance m_appearance;
    QList<FolderPage *> m_pages;
    int m_current = -1;
    QString m_message;
};
} // namespace owode
