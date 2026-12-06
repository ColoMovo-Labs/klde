// SPDX-License-Identifier: GPL-3.0-or-later
#include <QCoreApplication>
#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QSettings>
#include <QStandardPaths>
#include <QStringList>
#include <algorithm>
#include <cstdio>
#include <memory>
#include <sqlite3.h>
#include <sys/stat.h>

namespace {
using Statement = std::unique_ptr<sqlite3_stmt, decltype(&sqlite3_finalize)>;

Statement prepare(sqlite3 *db, const char *sql) {
    sqlite3_stmt *statement = nullptr;
    sqlite3_prepare_v2(db, sql, -1, &statement, nullptr);
    return Statement(statement, sqlite3_finalize);
}

bool bindText(sqlite3_stmt *statement, int index, const QString &value) {
    const auto utf8 = value.toUtf8();
    return sqlite3_bind_text(statement, index, utf8.constData(), utf8.size(), SQLITE_TRANSIENT) ==
           SQLITE_OK;
}

bool canLearn(const QString &line) {
    return !line.isEmpty() && line.size() <= 1024 && !line.front().isSpace() &&
           std::none_of(line.cbegin(), line.cend(), [](QChar ch) {
               const auto category = ch.category();
               return category == QChar::Other_Control || category == QChar::Separator_Line ||
                      category == QChar::Separator_Paragraph;
           });
}

bool remember(sqlite3 *db, const QString &directory, const QString &line) {
    auto statement = prepare(db, R"sql(
        INSERT INTO commands (line, directory, uses, last_used)
        VALUES (?1, ?2, 1, ?3)
        ON CONFLICT (line, directory) DO UPDATE
        SET uses = uses + 1, last_used = MAX(last_used, excluded.last_used)
    )sql");
    return statement && bindText(statement.get(), 1, line) &&
           bindText(statement.get(), 2, directory) &&
           sqlite3_bind_int64(statement.get(), 3, QDateTime::currentMSecsSinceEpoch()) ==
               SQLITE_OK &&
           sqlite3_step(statement.get()) == SQLITE_DONE;
}

bool rank(sqlite3 *db, const QString &directory) {
    auto statement = prepare(db, R"sql(
        SELECT line FROM commands GROUP BY line
        ORDER BY SUM(CASE WHEN directory = ?1 THEN uses ELSE 0 END) DESC,
                 SUM(uses) DESC, MAX(last_used) DESC, line
        LIMIT 2000
    )sql");
    if (!statement || !bindText(statement.get(), 1, directory))
        return false;
    int step;
    while ((step = sqlite3_step(statement.get())) == SQLITE_ROW) {
        const auto *line = reinterpret_cast<const char *>(sqlite3_column_text(statement.get(), 0));
        if (!line || std::puts(line) == EOF)
            return false;
    }
    return step == SQLITE_DONE;
}
} // namespace

int main(int argc, char **argv) {
    QCoreApplication app(argc, argv);
    app.setApplicationName("owode-terminal");
    const auto args = app.arguments();
    const auto action = args.value(1);
    const bool learning = action == "record" && args.size() == 4;
    const bool listing = action == "rank" && args.size() == 3;
    const bool clearing = action == "clear" && args.size() == 2;
    if (!learning && !listing && !clearing)
        return 1;

    if (!clearing) {
        const QSettings settings(QStandardPaths::writableLocation(QStandardPaths::ConfigLocation) +
                                     "/owode/terminal.conf",
                                 QSettings::IniFormat);
        if (!settings.value("shell/learnHistory", true).toBool() || (learning && !canLearn(args[3])))
            return 0;
    }
    const auto state = QStandardPaths::writableLocation(QStandardPaths::StateLocation);
    if (state.isEmpty())
        return 1;
    const auto database = state + "/command-frequency.sqlite3";
    if (!learning && !QFile::exists(database))
        return 0;

    // Keep the database and SQLite's sidecars private to this user.
    umask(0077);
    if (learning && !QDir().mkpath(state))
        return 1;
    sqlite3 *handle = nullptr;
    const int flags = clearing || learning ? SQLITE_OPEN_READWRITE : SQLITE_OPEN_READONLY;
    const int opened = sqlite3_open_v2(QFile::encodeName(database).constData(), &handle,
                                       flags | (learning ? SQLITE_OPEN_CREATE : 0), nullptr);
    const std::unique_ptr<sqlite3, decltype(&sqlite3_close)> db(handle, sqlite3_close);
    if (opened != SQLITE_OK)
        return 1;
    sqlite3_busy_timeout(db.get(), 200);
    if (clearing)
        return sqlite3_exec(db.get(), "DELETE FROM commands", nullptr, nullptr, nullptr) != SQLITE_OK;
    if (listing)
        return !rank(db.get(), args[2]);

    constexpr auto schema = R"sql(
        CREATE TABLE IF NOT EXISTS commands (
            line TEXT NOT NULL,
            directory TEXT NOT NULL,
            uses INTEGER NOT NULL,
            last_used INTEGER NOT NULL,
            PRIMARY KEY (line, directory)
        ) WITHOUT ROWID
    )sql";
    return sqlite3_exec(db.get(), schema, nullptr, nullptr, nullptr) != SQLITE_OK ||
           !remember(db.get(), args[2], args[3]);
}
