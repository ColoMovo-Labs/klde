// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "../common/AppAppearance.h"
#include <QObject>
#include <QStringList>
#include <QVariantList>
#include <QtQml/qqmlregistration.h>
#include <cstdint>
#include <memory>
#include <optional>

class Evaluator;
namespace owode {
class CalculatorController final : public QObject {
    Q_OBJECT
    QML_NAMED_ELEMENT(Calculator)
    QML_SINGLETON
    Q_PROPERTY(QString result READ result NOTIFY changed)
    Q_PROPERTY(QString error READ error NOTIFY changed)
    Q_PROPERTY(bool dark READ dark NOTIFY appearanceChanged)
    Q_PROPERTY(bool chinese READ chinese NOTIFY appearanceChanged)
    Q_PROPERTY(QString wallpaper READ wallpaper NOTIFY appearanceChanged)
    Q_PROPERTY(QString accentChoice READ accentChoice NOTIFY appearanceChanged)
    Q_PROPERTY(QVariantMap palette READ palette NOTIFY appearanceChanged)
    Q_PROPERTY(bool floating READ floating NOTIFY appearanceChanged)
    Q_PROPERTY(bool reducedMotion READ reducedMotion NOTIFY appearanceChanged)
    Q_PROPERTY(bool programmer READ programmer WRITE setProgrammer NOTIFY modeChanged)
    Q_PROPERTY(int base READ base WRITE setBase NOTIFY baseChanged)
    Q_PROPERTY(QStringList conversions READ conversions NOTIFY changed)
    Q_PROPERTY(QVariantList history READ history NOTIFY historyChanged)
  public:
    explicit CalculatorController(QObject *parent = nullptr);
    ~CalculatorController() override;
    QString result() const { return m_result; }
    QString error() const { return m_error; }
    bool dark() const;
    bool chinese() const;
    QString wallpaper() const;
    QString accentChoice() const { return m_appearance.accentChoice(); }
    QVariantMap palette() const { return m_appearance.palette(); }
    bool floating() const { return m_appearance.floating(); }
    bool reducedMotion() const { return m_appearance.reducedMotion(); }
    bool programmer() const { return m_programmer; }
    void setProgrammer(bool value);
    int base() const { return m_base; }
    void setBase(int value);
    QStringList conversions() const;
    QVariantList history() const { return m_history; }
    Q_INVOKABLE bool evaluate(const QString &expression);
    Q_INVOKABLE QString preview(const QString &expression) const;
    Q_INVOKABLE void clear();
    Q_INVOKABLE void clearHistory();
    Q_INVOKABLE void copyResult() const;
  signals:
    void changed();
    void modeChanged();
    void baseChanged();
    void appearanceChanged();
    void historyChanged();

  private:
    void recordHistory(const QString &expression, const QString &result);
    std::unique_ptr<Evaluator> m_evaluator;
    AppAppearance m_appearance;
    QString m_result;
    QString m_error;
    bool m_programmer = false;
    int m_base = 10;
    std::optional<std::uint64_t> m_integerValue;
    QVariantList m_history;
};
} // namespace owode
