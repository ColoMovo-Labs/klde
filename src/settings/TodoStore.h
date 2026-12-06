// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <QObject>
#include <QVariantList>
#include <QtQml/qqmlregistration.h>
#include <functional>

namespace klde {
class TodoStore : public QObject {
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("Provided by Shell.todos")
    Q_PROPERTY(QVariantList entries READ entries NOTIFY changed)
    Q_PROPERTY(bool writable READ writable NOTIFY changed)
  public:
    using QObject::QObject;
    QVariantList entries() const { return m_entries; }
    bool writable() const { return m_writable; }
    void open(const QString &filePath);
    Q_INVOKABLE bool add(const QString &title, const QString &source = {});
    Q_INVOKABLE bool setDone(const QString &id, bool done);
    Q_INVOKABLE bool remove(const QString &id);
  signals:
    void changed();
    void saveFailed();

  private:
    bool read(QVariantList &entries) const;
    bool edit(const std::function<bool(QVariantList &)> &change);
    bool fail();
    QVariantList m_entries;
    QString m_filePath;
    bool m_writable = true;
};
} // namespace klde
