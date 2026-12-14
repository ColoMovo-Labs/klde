// SPDX-License-Identifier: GPL-3.0-or-later
#include "CalculatorController.h"
#include "evaluator.h"
#include "programmer.h"
#include <QClipboard>
#include <QCoreApplication>
#include <QGuiApplication>
#include <QLocale>
#include <QRegularExpression>
#include <QVariant>
#include <cstdlib>

namespace owode {
namespace {
constexpr int maxHistoryEntries = 24;

QString normalizeExpression(const QString &expression) {
    auto input = expression.trimmed();
    input.replace(QChar(0x00d7), '*');
    input.replace(QChar(0x00f7), '/');
    input.replace(QChar(0x2212), '-');
    return input;
}
} // namespace

CalculatorController::CalculatorController(QObject *parent)
    : QObject(parent), m_evaluator(std::make_unique<Evaluator>()),
      m_programmer(qApp->property("owodeProgrammer").toBool()) {
    connect(&m_appearance, &AppAppearance::changed, this, &CalculatorController::appearanceChanged);
}
CalculatorController::~CalculatorController() = default;
bool CalculatorController::dark() const { return m_appearance.dark(); }
bool CalculatorController::chinese() const { return m_appearance.chinese(); }
QString CalculatorController::wallpaper() const { return m_appearance.wallpaper(); }
void CalculatorController::copyResult() const {
    if (!m_result.isEmpty())
        QGuiApplication::clipboard()->setText(m_result);
}
void CalculatorController::clear() {
    m_result.clear();
    m_error.clear();
    m_integerValue.reset();
    emit changed();
}
void CalculatorController::clearHistory() {
    if (m_history.isEmpty())
        return;
    m_history.clear();
    emit historyChanged();
}
void CalculatorController::recordHistory(const QString &expression, const QString &result) {
    const auto trimmed = expression.trimmed();
    if (trimmed.isEmpty() || result.isEmpty() || trimmed == result)
        return;
    QVariantMap entry{{"expression", trimmed},
                      {"result", result},
                      {"programmer", m_programmer},
                      {"base", m_base}};
    m_history.prepend(entry);
    while (m_history.size() > maxHistoryEntries)
        m_history.removeLast();
    emit historyChanged();
}
void CalculatorController::setProgrammer(bool value) {
    if (m_programmer == value)
        return;
    m_programmer = value;
    clear();
    emit modeChanged();
}
void CalculatorController::setBase(int value) {
    if (m_base == value || (value != 2 && value != 8 && value != 10 && value != 16))
        return;
    m_base = value;
    if (m_integerValue)
        m_result = QString::fromStdString(Calculator::formatInteger(*m_integerValue, m_base));
    emit baseChanged();
    emit changed();
}
QStringList CalculatorController::conversions() const {
    QStringList values;
    for (const auto base : {16, 10, 8, 2})
        values.append(m_integerValue
                          ? QString::fromStdString(Calculator::formatInteger(*m_integerValue, base))
                          : QString());
    return values;
}
QString CalculatorController::preview(const QString &expression) const {
    const auto input = normalizeExpression(expression);
    if (input.isEmpty())
        return {};
    if (m_programmer) {
        const auto value = Calculator::evaluateInteger(input.toStdString(), m_base);
        if (value.error != Calculator::Error::None)
            return {};
        const auto formatted = QString::fromStdString(Calculator::formatInteger(value.value, m_base));
        return formatted.compare(input, Qt::CaseInsensitive) == 0 ? QString() : formatted;
    }
    static const QRegularExpression allowed(QStringLiteral("^[0-9+*/().%\\s-]+$"));
    if (input.size() > 256 || !allowed.match(input).hasMatch())
        return {};
    Evaluator scratch;
    scratch.setExpression(input);
    const auto value = scratch.eval();
    if (!scratch.error().isEmpty() || value.isNan())
        return {};
    const std::unique_ptr<char, decltype(&std::free)> formatted(HMath::formatFixed(value),
                                                                &std::free);
    if (!formatted)
        return {};
    const auto out = QString::fromLatin1(formatted.get());
    return out == input ? QString() : out;
}
bool CalculatorController::evaluate(const QString &expression) {
    clear();
    const auto input = normalizeExpression(expression);
    if (m_programmer) {
        const auto value = Calculator::evaluateInteger(input.toStdString(), m_base);
        if (value.error != Calculator::Error::None) {
            switch (value.error) {
            case Calculator::Error::DivisionByZero:
                m_error = chinese() ? QStringLiteral("不能除以零。")
                                    : QStringLiteral("Cannot divide by zero.");
                break;
            case Calculator::Error::OutOfRange:
                m_error = chinese() ? QStringLiteral("数字超出无符号 64 位范围。")
                                    : QStringLiteral("Number exceeds the unsigned 64-bit range.");
                break;
            case Calculator::Error::Domain:
                m_error = chinese() ? QStringLiteral("移位位数必须在 0–63 之间。")
                                    : QStringLiteral("Shift count must be between 0 and 63.");
                break;
            case Calculator::Error::TooLong:
                m_error = chinese()
                              ? QStringLiteral("算式过长或括号嵌套过深。")
                              : QStringLiteral("Expression is too long or too deeply nested.");
                break;
            default:
                m_error =
                    chinese()
                        ? QStringLiteral("请检查算式和当前进制中的有效数字。")
                        : QStringLiteral("Check the expression and digits for the selected base.");
            }
            emit changed();
            return false;
        }
        m_integerValue = value.value;
        m_result = QString::fromStdString(Calculator::formatInteger(value.value, m_base));
        recordHistory(expression, m_result);
        emit changed();
        return true;
    }
    // This first port deliberately exposes basic arithmetic only. Keep scientific
    // functions/assignment and unbounded factorial/exponent work out of the UI.
    static const QRegularExpression allowed(QStringLiteral("^[0-9+*/().%\\s-]+$"));
    if (input.isEmpty() || input.size() > 256 || !allowed.match(input).hasMatch()) {
        m_error = chinese() ? QStringLiteral("请输入不超过 256 字的基本算式。")
                            : QStringLiteral("Enter a basic expression of at most 256 characters.");
        emit changed();
        return false;
    }
    m_evaluator->setExpression(input);
    const auto value = m_evaluator->eval();
    if (!m_evaluator->error().isEmpty() || value.isNan()) {
        // The evaluator's diagnostic can contain the expression. Do not log it.
        m_error = chinese() ? QStringLiteral("无法计算，请检查算式。")
                            : QStringLiteral("Unable to calculate. Check the expression.");
        emit changed();
        return false;
    }
    const std::unique_ptr<char, decltype(&std::free)> formatted(HMath::formatFixed(value),
                                                                &std::free);
    if (!formatted) {
        m_error = chinese() ? QStringLiteral("无法格式化结果。")
                            : QStringLiteral("Unable to format the result.");
        emit changed();
        return false;
    }
    m_result = QString::fromLatin1(formatted.get());
    recordHistory(expression, m_result);
    emit changed();
    return true;
}
} // namespace owode
