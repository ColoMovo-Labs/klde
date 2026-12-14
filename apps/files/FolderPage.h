// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "FolderEntries.h"
#include "model/pathhistory.h"
#include <KIO/Job>
#include <QPointer>

namespace owode {
class FolderPage final : public QObject {
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("Provided by Files")
    Q_PROPERTY(owode::FolderEntries *entries READ entries CONSTANT)
    Q_PROPERTY(QUrl url READ url NOTIFY locationChanged)
    Q_PROPERTY(QString location READ location NOTIFY locationChanged)
    Q_PROPERTY(QString title READ title NOTIFY presentationChanged)
    Q_PROPERTY(bool canGoBack READ canGoBack NOTIFY locationChanged)
    Q_PROPERTY(bool canGoForward READ canGoForward NOTIFY locationChanged)
    Q_PROPERTY(bool canGoUp READ canGoUp NOTIFY locationChanged)
    Q_PROPERTY(bool isTrash READ isTrash NOTIFY locationChanged)
    Q_PROPERTY(bool loading READ loading NOTIFY stateChanged)
    Q_PROPERTY(bool busy READ busy NOTIFY stateChanged)
    Q_PROPERTY(int progress READ progress NOTIFY stateChanged)
    Q_PROPERTY(QString operation READ operation NOTIFY stateChanged)
    Q_PROPERTY(QString error READ error NOTIFY stateChanged)
    Q_PROPERTY(int count READ count NOTIFY countChanged)
    Q_PROPERTY(int selectedCount READ selectedCount NOTIFY selectionChanged)
    Q_PROPERTY(QString selectedName READ selectedName NOTIFY selectionChanged)
    Q_PROPERTY(QString query READ query WRITE setQuery NOTIFY queryChanged)
    Q_PROPERTY(bool showHidden READ showHidden WRITE setShowHidden NOTIFY showHiddenChanged)
    Q_PROPERTY(int sortOrder READ sortOrder WRITE sortBy NOTIFY sortChanged)
    Q_PROPERTY(double viewPosition READ viewPosition WRITE setViewPosition NOTIFY ready)
  public:
    explicit FolderPage(const QUrl &url, QObject *parent = nullptr);
    ~FolderPage() override;
    FolderEntries *entries() { return &m_entries; }
    QUrl url() const { return m_url; }
    QString location() const;
    QString title() const;
    bool canGoBack() const { return m_history.canGoBack(); }
    bool canGoForward() const { return m_history.canGoForward(); }
    bool canGoUp() const;
    bool isTrash() const { return m_url.scheme() == "trash"; }
    bool loading() const { return m_loading; }
    bool busy() const { return !m_job.isNull(); }
    int progress() const { return m_progress; }
    QString operation() const { return m_operation; }
    QString error() const { return m_error; }
    int count() const { return m_entries.rowCount(); }
    int selectedCount() const { return m_entries.selectedUrls().size(); }
    QString selectedName() const;
    QString query() const { return m_query; }
    bool showHidden() const { return m_hidden; }
    double viewPosition() const;
    void setViewPosition(double value);
    void setQuery(const QString &value);
    void setShowHidden(bool value);
    void retranslate();
    Q_INVOKABLE bool navigate(const QString &path);
    Q_INVOKABLE void back();
    Q_INVOKABLE void forward();
    Q_INVOKABLE void up();
    Q_INVOKABLE void refresh();
    Q_INVOKABLE void select(int row, int modifiers = 0) { m_entries.select(row, modifiers); }
    Q_INVOKABLE void selectAll();
    Q_INVOKABLE void clearSelection() { m_entries.selection()->clear(); }
    Q_INVOKABLE void activate(int row);
    Q_INVOKABLE void openSelection();
    Q_INVOKABLE void copy(bool cut = false);
    Q_INVOKABLE bool paste();
    Q_INVOKABLE bool newFolder(const QString &name);
    Q_INVOKABLE bool newTextFile(const QString &name);
    Q_INVOKABLE bool rename(const QString &name);
    Q_INVOKABLE QVariantMap selectionProperties() const;
    Q_INVOKABLE bool trashSelection();
    Q_INVOKABLE bool restoreSelection();
    Q_INVOKABLE void openSelectionInTab();
    Q_INVOKABLE void cancel();
    int sortOrder() const { return m_entries.order(); }
    Q_INVOKABLE void sortBy(int order) {
        if (order >= 0 && order <= 2 && order != sortOrder()) {
            m_entries.setOrder(order);
            emit sortChanged();
        }
    }
    Q_INVOKABLE void dismissError();
    static QUrl resolve(const QString &input, const QUrl &current = {});
  signals:
    void locationChanged();
    void presentationChanged();
    void stateChanged();
    void countChanged();
    void selectionChanged();
    void queryChanged();
    void showHiddenChanged();
    void sortChanged();
    void ready();
    void openTabRequested(const QUrl &url);
    void operationFinished(bool success);

  private:
    void open(const QUrl &url);
    void remember();
    bool start(KIO::Job *job, const QString &operation);
    bool validName(const QString &name);
    void fail(const QString &message);
    QString text(const char *en, const char *zh) const;
    FolderEntries m_entries;
    fm::PathHistory m_history;
    QUrl m_url;
    QString m_error, m_operation, m_query;
    QPointer<KIO::Job> m_job;
    int m_progress = 0;
    bool m_loading = false, m_hidden = false;
    bool m_restore = false;
    bool m_listed = false;
};
} // namespace owode
