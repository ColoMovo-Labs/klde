// SPDX-License-Identifier: GPL-3.0-or-later
#include "FolderEntries.h"
#include <QCoreApplication>
#include <QLocale>
#include <algorithm>

namespace owode {
FolderEntries::FolderEntries(QObject *parent)
    : QSortFilterProxyModel(parent), m_selection(this),
      m_collator(QLocale().language() == QLocale::C ? QLocale(QLocale::English) : QLocale()) {
    setSourceModel(&m_directory);
    m_collator.setNumericMode(true);
    m_collator.setCaseSensitivity(Qt::CaseInsensitive);
    setDynamicSortFilter(true);
    setChinese(qApp->property("owodeEffectiveChinese").toBool());
    sort(0);
    connect(&m_selection, &QItemSelectionModel::selectionChanged, this, [this] {
        if (rowCount())
            emit dataChanged(index(0, 0), index(rowCount() - 1, 0), {Selected});
        emit selectionChanged();
    });
    connect(this, &QAbstractItemModel::modelReset, this, [this] { m_anchor = -1; });
}
KFileItem FolderEntries::item(int row) const {
    return m_directory.itemForIndex(mapToSource(index(row, 0)));
}
QVariant FolderEntries::data(const QModelIndex &index, int role) const {
    if (!index.isValid())
        return {};
    const auto file = item(index.row());
    if (file.isNull())
        return {};
    switch (role) {
    case Name:
        return file.text();
    case Url:
        return file.url();
    case Directory:
        return file.isDir();
    case Icon:
        return file.iconName();
    case Size:
        return file.isDir() ? QString() : m_displayLocale.formattedDataSize(file.size());
    case Modified:
        return m_displayLocale.toString(file.time(KFileItem::ModificationTime),
                                        QLocale::ShortFormat);
    case Selected:
        return m_selection.isRowSelected(index.row());
    default:
        return QSortFilterProxyModel::data(index, role);
    }
}
QHash<int, QByteArray> FolderEntries::roleNames() const {
    return {{Name, "fileName"},    {Url, "fileUrl"},   {Directory, "directory"},
            {Icon, "fileIcon"},    {Size, "fileSize"}, {Modified, "modified"},
            {Selected, "selected"}};
}
bool FolderEntries::lessThan(const QModelIndex &left, const QModelIndex &right) const {
    const auto a = m_directory.itemForIndex(left);
    const auto b = m_directory.itemForIndex(right);
    if (a.isDir() != b.isDir())
        return a.isDir();
    if (m_order == 1 && a.time(KFileItem::ModificationTime) != b.time(KFileItem::ModificationTime))
        return a.time(KFileItem::ModificationTime) > b.time(KFileItem::ModificationTime);
    if (m_order == 2 && a.size() != b.size())
        return a.size() > b.size();
    return m_collator.compare(a.name(), b.name()) < 0;
}
bool FolderEntries::filterAcceptsRow(int row, const QModelIndex &parent) const {
    return m_directory.itemForIndex(m_directory.index(row, 0, parent))
        .text()
        .contains(m_query, Qt::CaseInsensitive);
}
void FolderEntries::setQuery(const QString &query) {
#if QT_VERSION >= QT_VERSION_CHECK(6, 10, 0)
    beginFilterChange();
#endif
    m_query = query;
    m_selection.clear();
    m_anchor = -1;
#if QT_VERSION >= QT_VERSION_CHECK(6, 10, 0)
    endFilterChange(QSortFilterProxyModel::Direction::Rows);
#else
    invalidateFilter();
#endif
}
void FolderEntries::setOrder(int order) {
    if (order < 0 || order > 2)
        return;
    m_order = order;
    invalidate();
}
void FolderEntries::setChinese(bool chinese) {
    const auto locale =
        chinese ? QLocale(QLocale::Chinese, QLocale::China) : QLocale(QLocale::English);
    if (locale == m_displayLocale)
        return;
    m_displayLocale = locale;
    m_collator.setLocale(locale);
    invalidate();
    if (rowCount())
        emit dataChanged(index(0, 0), index(rowCount() - 1, 0), {Size, Modified});
}
QList<QUrl> FolderEntries::selectedUrls() const {
    QList<QUrl> urls;
    for (const auto &index : m_selection.selectedRows())
        urls.append(item(index.row()).url());
    return urls;
}
void FolderEntries::select(int row, int modifiers) {
    if (row < 0 || row >= rowCount())
        return;
    const auto target = index(row, 0);
    if ((modifiers & Qt::ShiftModifier) && m_anchor >= 0 && m_anchor < rowCount()) {
        const QItemSelection range(index(qMin(row, m_anchor), 0), index(qMax(row, m_anchor), 0));
        m_selection.select(range, QItemSelectionModel::ClearAndSelect | QItemSelectionModel::Rows);
    } else {
        m_selection.select(target, ((modifiers & Qt::ControlModifier)
                                        ? QItemSelectionModel::Toggle
                                        : QItemSelectionModel::ClearAndSelect) |
                                       QItemSelectionModel::Rows);
        m_anchor = row;
    }
    m_selection.setCurrentIndex(target, QItemSelectionModel::NoUpdate);
}
void FolderEntries::restoreSelection(const std::vector<std::string> &urls) {
    m_selection.clear();
    for (int row = 0; row < rowCount(); ++row) {
        const auto url = item(row).url().toString(QUrl::FullyEncoded).toStdString();
        if (std::find(urls.begin(), urls.end(), url) != urls.end())
            m_selection.select(index(row, 0),
                               QItemSelectionModel::Select | QItemSelectionModel::Rows);
    }
}
} // namespace owode
