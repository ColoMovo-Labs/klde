// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <KDirModel>
#include <QCollator>
#include <QItemSelectionModel>
#include <QSortFilterProxyModel>
#include <QtQml/qqmlregistration.h>
#include <string>
#include <vector>

namespace owode {
class FolderEntries : public QSortFilterProxyModel {
    Q_OBJECT
    QML_ANONYMOUS
  public:
    enum Role { Name = Qt::UserRole + 1, Url, Directory, Icon, Size, Modified, Selected };
    explicit FolderEntries(QObject *parent = nullptr);
    QVariant data(const QModelIndex &index, int role) const override;
    QHash<int, QByteArray> roleNames() const override;
    KFileItem item(int row) const;
    KDirModel *directoryModel() { return &m_directory; }
    QItemSelectionModel *selection() { return &m_selection; }
    QList<QUrl> selectedUrls() const;
    void setQuery(const QString &query);
    void setOrder(int order);
    void setChinese(bool chinese);
    int order() const { return m_order; }
    void select(int row, int modifiers);
    void restoreSelection(const std::vector<std::string> &urls);
  signals:
    void selectionChanged();

  protected:
    bool lessThan(const QModelIndex &left, const QModelIndex &right) const override;
    bool filterAcceptsRow(int row, const QModelIndex &parent) const override;

  private:
    KDirModel m_directory;
    QItemSelectionModel m_selection;
    QCollator m_collator;
    QLocale m_displayLocale{QLocale::English};
    QString m_query;
    int m_order = 0;
    int m_anchor = -1;
};
} // namespace owode
