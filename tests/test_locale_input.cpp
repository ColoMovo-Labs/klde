// SPDX-License-Identifier: GPL-3.0-or-later
#include "i18n/LocaleVoiceModel.h"
#include "input/Fcitx5Backend.h"
#include "weather/WeatherProvider.h"
#include <QDir>
#include <QScopeGuard>
#include <QSignalSpy>
#include <QtTest>

class LocaleInputTest final : public QObject {
    Q_OBJECT
  private slots:
    void localeVoiceFallbackAndCriticalToneAreIndependent() {
        klde::LocaleVoiceModel language;
        QVERIFY(language.ready());
        QVERIFY(language.setLocale(QStringLiteral("zh_CN")));
        QCOMPARE(language.text(QStringLiteral("common.off")), QStringLiteral("关闭"));
        const auto standard = language.text(QStringLiteral("shell.quick.title"));
        const auto privacy = language.text(QStringLiteral("privacy.weather.disclosure"));
        QVERIFY(language.setVoice(QStringLiteral("cute")));
        QVERIFY(language.text(QStringLiteral("shell.quick.title")) != standard);
        QCOMPARE(language.text(QStringLiteral("common.off")), QStringLiteral("关闭"));
        QCOMPARE(language.text(QStringLiteral("privacy.weather.disclosure")), privacy);
        QCOMPARE(language.text(QStringLiteral("temporal.calendar.month-format")),
                 QStringLiteral("yyyy年M月"));
        for (const auto *prefix :
             {"security.", "privacy.", "legal.", "destructive.", "critical.", "authentication.",
              "storage.failure.", "certificate.", "permission."})
            QVERIFY(
                !klde::LocaleVoiceModel::toneOverrideAllowed(QString::fromLatin1(prefix) + "test"));
        for (const auto *errorKey : {"settings.dock.logo.error", "quick.foo.error.bar",
                                     "shell.scene.apply-failed", "tray.open-failed"})
            QVERIFY(!klde::LocaleVoiceModel::toneOverrideAllowed(QString::fromLatin1(errorKey)));
        for (const auto *cuteKey :
             {"clock.canvas.title", "quick.theme.toggle", "yunshuang.screenshot.title",
              "settings.title", "welcome.title", "island.media", "tray.title", "temporal.title"}) {
            QVERIFY(klde::LocaleVoiceModel::toneOverrideAllowed(QString::fromLatin1(cuteKey)));
            language.setVoice(QStringLiteral("standard"));
            const auto baseZh = language.text(QString::fromLatin1(cuteKey));
            language.setVoice(QStringLiteral("cute"));
            QVERIFY(language.text(QString::fromLatin1(cuteKey)) != baseZh);
        }
        language.setLocale(QStringLiteral("en"));
        for (const auto *cuteKey :
             {"clock.canvas.title", "quick.theme.toggle", "yunshuang.screenshot.title",
              "settings.title", "welcome.title", "island.media", "tray.title", "temporal.title"}) {
            language.setVoice(QStringLiteral("standard"));
            const auto baseEn = language.text(QString::fromLatin1(cuteKey));
            language.setVoice(QStringLiteral("cute"));
            QVERIFY(language.text(QString::fromLatin1(cuteKey)) != baseEn);
        }
        language.setLocale(QStringLiteral("zh_CN"));
        QVERIFY(!language.setLocale(QStringLiteral("zh_CN_cute")));
        QVERIFY(!language.setVoice(QStringLiteral("unknown")));
        QCOMPARE(language.locale(), QStringLiteral("zh_CN"));
        QCOMPARE(language.text(QStringLiteral("missing.id")), QStringLiteral("[missing.id]"));
        QVERIFY(language.previewClock().contains(QStringLiteral("10月16日")));
        QVERIFY(language.sourceText(QStringLiteral("Preview: Terminal is active"))
                    .contains(QStringLiteral("终端")));
        QVERIFY(language.setLocale(QStringLiteral("en")));
        QCOMPARE(language.text(QStringLiteral("security.authentication.failed")),
                 QStringLiteral("Authentication failed."));
    }
    void modelsDoNotShareUserPreferences() {
        klde::LocaleVoiceModel first;
        klde::LocaleVoiceModel second;
        second.setLocale(QStringLiteral("en"));
        first.setLocale(QStringLiteral("zh_CN"));
        first.setVoice(QStringLiteral("cute"));
        QCOMPARE(second.locale(), QStringLiteral("en"));
        QCOMPARE(second.voice(), QStringLiteral("standard"));
    }
    void previewNeverConnectsToOrControlsTheRealEngine() {
        klde::Fcitx5Backend input;
        QVERIFY(input.simulated());
        QVERIFY(!input.engineAvailable());
        QVERIFY(!input.switchingSupported());
        QVERIFY(!input.restart());
        QVERIFY(!input.capabilities().value("canRestart").toBool());
        QVERIFY(!input.requestSwitch(QStringLiteral("pinyin")));
        QVERIFY(input.selectPreview(QStringLiteral("pinyin")));
        QCOMPARE(input.indicator(), QStringLiteral("拼"));
        QVERIFY(!input.selectPreview(QStringLiteral("arbitrary-command")));
        klde::LocaleVoiceModel language;
        for (const auto &method : input.methods())
            QVERIFY(!language.text(method.toMap().value("labelId").toString()).startsWith('['));
    }
    void weatherUsesOwnedConditionVocabulary() {
        klde::WeatherReading reading;
        reading.category = klde::normalizeWeatherCondition(QStringLiteral("小雨"));
        QCOMPARE(reading.category, klde::WeatherCondition::Rain);
        QCOMPARE(reading.conditionId(), QStringLiteral("weather.condition.rain"));
        reading.category =
            klde::normalizeWeatherCondition(QStringLiteral("new provider-specific phrase"));
        QCOMPARE(reading.category, klde::WeatherCondition::Unknown);
        QCOMPARE(reading.conditionId(), QStringLiteral("weather.condition.unknown"));
    }
    void discoversExternalLanguagePacksAndPreservesCriticalToneBoundaries() {
        const auto packsRoot = QDir(QStringLiteral(KLDE_SOURCE_DIR)).filePath(QStringLiteral("packs"));
        const auto previousDirs = qgetenv("OWODE_DATA_DIRS");
        qputenv("OWODE_DATA_DIRS", packsRoot.toUtf8());
        const auto restore = qScopeGuard([previousDirs] {
            if (previousDirs.isNull())
                qunsetenv("OWODE_DATA_DIRS");
            else
                qputenv("OWODE_DATA_DIRS", previousDirs);
        });

        QVERIFY(klde::LocaleVoiceModel::installedVoiceIds().contains(QStringLiteral("msft")));
        klde::LocaleVoiceModel language;
        QVERIFY(language.externalPackCount() >= 1);
        QVERIFY(language.hasVoice(QStringLiteral("msft")));
        QVERIFY(language.setLocale(QStringLiteral("zh_CN")));
        const auto privacyBase = language.text(QStringLiteral("privacy.weather.disclosure"));
        const auto securityBase = language.text(QStringLiteral("security.authentication.failed"));
        QVERIFY(language.setVoice(QStringLiteral("msft")));
        QVERIFY(language.text(QStringLiteral("shell.welcome")).contains(QStringLiteral("准备就绪")));
        QVERIFY(language.text(QStringLiteral("shell.quick.title")).contains(QStringLiteral("坐和放宽")));
        QCOMPARE(language.text(QStringLiteral("privacy.weather.disclosure")), privacyBase);
        QCOMPARE(language.text(QStringLiteral("security.authentication.failed")), securityBase);
    }
};
QTEST_GUILESS_MAIN(LocaleInputTest)
#include "test_locale_input.moc"
