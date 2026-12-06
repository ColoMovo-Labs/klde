// SPDX-License-Identifier: GPL-3.0-or-later
#include "../common/AppAppearance.h"

#include <QActionGroup>
#include <QApplication>
#include <QCloseEvent>
#include <QCommandLineParser>
#include <QDir>
#include <QFileInfo>
#include <QFontDatabase>
#include <QHBoxLayout>
#include <QIcon>
#include <QMenu>
#include <QMessageBox>
#include <QPointer>
#include <QProcess>
#include <QSettings>
#include <QStandardPaths>
#include <QStyleFactory>
#include <QTabBar>
#include <QTabWidget>
#include <QTimer>
#include <QToolButton>
#include <algorithm>
#include <cstdlib>
#include <qtermwidget.h>

namespace {
constexpr int DefaultPointSize = 11;

struct TerminalTheme {
    const char *scheme;
    const char *surface;
    const char *ink;
    const char *accent;
    const char *selected;
    const char *hover;
    const char *background;
    const char *outline;
};

constexpr TerminalTheme LightTheme{":/owode-terminal/owoDE-Light.colorscheme", "#eeedf5",
                                   "#242339", "#5147a5", "#ddd8fa", "#faf8ff", "#faf8ff",
                                   "#827991"};
constexpr TerminalTheme DarkTheme{":/owode-terminal/owoDE-Dark.colorscheme", "#232337",
                                  "#eeecf9", "#cbc2ff", "#42396f", "#34334c", "#161625",
                                  "#7c7691"};
constexpr TerminalTheme SnowNightTheme{":/owode-terminal/owoDE-SnowNight.colorscheme", "#1b2a43",
                                       "#e9f3ff", "#9cdeee", "#294660", "#263956", "#111c30",
                                       "#8da8c5"};

class TerminalWindow final : public QTabWidget {
  public:
    explicit TerminalWindow(const QString &directory) {
        setDocumentMode(true);
        setMovable(true);
        setTabsClosable(true);
        tabBar()->setExpanding(false);
        tabBar()->setElideMode(Qt::ElideRight);
        resize(860, 560);
        setMinimumSize(420, 280);

        auto *controls = new QWidget(this);
        auto *row = new QHBoxLayout(controls);
        row->setContentsMargins(6, 4, 8, 4);
        row->setSpacing(4);
        for (auto *button : {&m_newTab, &m_menuButton}) {
            button->setMinimumSize(36, 32);
            button->setFocusPolicy(Qt::StrongFocus);
            row->addWidget(button);
        }
        m_newTab.setObjectName("terminalNewTab");
        m_newTab.setText("+");
        m_menuButton.setObjectName("terminalMenu");
        m_menuButton.setText(QStringLiteral("⋯"));
        m_menuButton.setMenu(&m_menu);
        m_menuButton.setPopupMode(QToolButton::InstantPopup);
        m_menuButton.setFocusPolicy(Qt::TabFocus);
        connect(&m_menu, &QMenu::aboutToHide, this, [this] {
            QTimer::singleShot(0, this, [this] {
                auto *focused = QApplication::focusWidget();
                if (auto *current = terminal(); current && (!focused || focused == &m_menuButton))
                    current->setFocus(Qt::OtherFocusReason);
            });
        });
        setCornerWidget(controls);

        m_newAction = addCommand("Ctrl+Shift+T", [this] { addTerminal(); });
        m_closeAction = addCommand("Ctrl+Shift+W", [this] { closeTab(currentIndex()); });
        m_menu.addSeparator();
        m_copyAction = addCommand("Ctrl+Shift+C", [this] { terminal()->copyClipboard(); });
        m_pasteAction = addCommand("Ctrl+Shift+V", [this] { terminal()->pasteClipboard(); });
        m_findAction = addCommand("Ctrl+Shift+F", [this] { terminal()->toggleShowSearchBar(); });
        m_menu.addSeparator();
        m_zoomIn = addCommand("Ctrl++", [this] { setPointSize(m_pointSize + 1); });
        m_zoomIn->setShortcuts({QKeySequence("Ctrl++"), QKeySequence("Ctrl+=")});
        m_zoomOut = addCommand("Ctrl+-", [this] { setPointSize(m_pointSize - 1); });
        m_resetZoom = addCommand("Ctrl+0", [this] { setPointSize(DefaultPointSize); });
        m_themeMenu = m_menu.addMenu(QString{});
        auto *themes = new QActionGroup(m_themeMenu);
        for (const QString &theme :
             {QStringLiteral("system"), QStringLiteral("light"), QStringLiteral("dark"),
              QStringLiteral("snow-night")}) {
            auto *action = m_themeMenu->addAction(QString{});
            action->setData(theme);
            action->setCheckable(true);
            themes->addAction(action);
            connect(action, &QAction::triggered, this, [this, theme] {
                m_theme = theme;
                m_settings.setValue("appearance/theme", theme);
                updateAppearance();
            });
        }
        m_shellMenu = m_menu.addMenu(QString{});
        auto *profiles = new QActionGroup(m_shellMenu);
        for (const auto &profile : {QStringLiteral("fish"), QStringLiteral("system")}) {
            auto *action = m_shellMenu->addAction(QString{});
            action->setData(profile);
            action->setCheckable(true);
            profiles->addAction(action);
        }
        connect(profiles, &QActionGroup::triggered, this, [this](QAction *action) {
            m_shellProfile = action->data().toString();
            m_settings.setValue("shell/profile", m_shellProfile);
        });
        m_shellMenu->addSeparator();
        m_learningAction = m_shellMenu->addAction(QString{});
        m_learningAction->setCheckable(true);
        m_learningAction->setChecked(m_settings.value("shell/learnHistory", true).toBool());
        connect(m_learningAction, &QAction::toggled, this, [this](bool enabled) {
            m_settings.setValue("shell/learnHistory", enabled);
            m_settings.sync();
        });
        m_clearHistoryAction = m_shellMenu->addAction(QString{});
        connect(m_clearHistoryAction, &QAction::triggered, this, [this] {
            const auto choice = QMessageBox::question(
                this, windowTitle(),
                label("Clear the command frequencies learned by owoDE Terminal?",
                      "清除 owoDE 终端学习到的常用命令记录？"),
                QMessageBox::Yes | QMessageBox::Cancel, QMessageBox::Cancel);
            if (choice == QMessageBox::Yes &&
                QProcess::execute(QStringLiteral(OWODE_TERMINAL_HISTORY), {"clear"}) != 0)
                QMessageBox::warning(this, windowTitle(),
                                     label("Could not clear the learned commands.",
                                           "无法清除常用命令记录。"));
        });
        m_completionHelp = m_shellMenu->addAction(QString{});
        connect(m_completionHelp, &QAction::triggered, this, [this] {
            QMessageBox::information(
                this, m_completionHelp->text(),
                label("Open a new tab in Smart completion (Fish) mode.\n\n"
                      "Tab  Complete commands, arguments and paths\n"
                      "→  Accept the suggestion after the cursor\n"
                      "Alt+→  Accept one word\n"
                      "Alt+J  Search frequent commands from this directory and other tabs\n"
                      "Ctrl+R  Search command history",
                      "选择「智能补全（Fish）」后新建标签页。\n\n"
                      "Tab  补全命令、参数和路径\n"
                      "→  接受光标后的建议\n"
                      "Alt+→  接受下一个词\n"
                      "Alt+J  按当前目录和使用频率查找常用命令\n"
                      "Ctrl+R  搜索命令历史"));
        });

        connect(&m_newTab, &QToolButton::clicked, this, [this] { addTerminal(); });
        connect(this, &QTabWidget::tabCloseRequested, this, [this](int tab) { closeTab(tab); });
        connect(this, &QTabWidget::currentChanged, this, [this] {
            if (auto *current = terminal())
                current->setFocus(Qt::OtherFocusReason);
        });
        connect(&m_appearance, &owode::AppAppearance::changed, this,
                &TerminalWindow::updateAppearance);
        updateAppearance();
        addTerminal(directory);
    }

  protected:
    void closeEvent(QCloseEvent *event) override {
        for (int i = 0; i < count(); ++i) {
            if (hasForegroundProcess(static_cast<QTermWidget *>(widget(i)))) {
                event->setAccepted(confirmClose());
                return;
            }
        }
        event->accept();
    }

  private:
    QAction *addCommand(const QString &shortcut, auto handler) {
        auto *action = m_menu.addAction(QString{});
        action->setShortcut(QKeySequence(shortcut));
        addAction(action);
        connect(action, &QAction::triggered, this, [this, handler] {
            if (terminal())
                handler();
        });
        return action;
    }

    QString label(const char *en, const char *zh) const {
        return QString::fromUtf8(m_appearance.chinese() ? zh : en);
    }

    QTermWidget *terminal() const { return static_cast<QTermWidget *>(currentWidget()); }

    bool usesSmartShell() const { return m_shellProfile != "system" && !m_fishProgram.isEmpty(); }

    void configureShell(QTermWidget *widget) const {
        if (usesSmartShell()) {
            widget->setShellProgram(m_fishProgram);
            // This QTermWidget version uses legacy xterm keyboard sequences.
            QStringList arguments{QStringLiteral("--features=no-keyboard-protocols")};
            const QFileInfo profile(QStringLiteral(OWODE_TERMINAL_FISH_PROFILE));
            if (profile.isFile() && profile.isReadable()) {
                // Fish single quotes accept escapes for backslash and single quote.
                const auto quote = [](QString path) {
                    return QStringLiteral("'%1'").arg(path.replace("\\", "\\\\").replace("'", "\\'"));
                };
                arguments << QStringLiteral("--init-command")
                          << QStringLiteral("source %1 %2")
                                 .arg(quote(profile.absoluteFilePath()),
                                      quote(QStringLiteral(OWODE_TERMINAL_HISTORY)));
            }
            widget->setArgs(arguments);
            return;
        }
        const QFileInfo userShell(qEnvironmentVariable("SHELL"));
        widget->setShellProgram(userShell.isAbsolute() && userShell.isFile() &&
                                        userShell.isExecutable()
                                    ? userShell.absoluteFilePath()
                                    : QStringLiteral("/bin/sh"));
    }

    void addTerminal(QString directory = {}) {
        if (directory.isEmpty())
            directory = terminal() ? terminal()->workingDirectory() : QDir::homePath();
        if (!QFileInfo(directory).isDir())
            directory = QDir::homePath();
        auto *widget = new QTermWidget(0, this);
        configureShell(widget);
        widget->setWorkingDirectory(directory);
        widget->setHistorySize(10000);
        widget->setMargin(14);
        widget->setTerminalSizeHint(false);
        widget->setScrollBarPosition(QTermWidget::ScrollBarRight);
        widget->setConfirmMultilinePaste(true);
        widget->setColorScheme(m_colorScheme);
        applyFont(widget);
        const auto name =
            directory == QDir::homePath() ? QStringLiteral("~") : QDir(directory).dirName();
        QString tabLabel = name.isEmpty() ? directory : name;
        const int tab = addTab(widget, tabLabel.replace("&", "&&"));
        setTabToolTip(tab, directory.toHtmlEscaped());
        widget->setAccessibleName(label("Terminal session", "终端会话"));
        connect(
            widget, &QTermWidget::finished, widget,
            [this, widget] { closeTab(indexOf(widget), true); }, Qt::QueuedConnection);
        setCurrentIndex(tab);
        widget->startShellProgram();
    }

    static bool hasForegroundProcess(QTermWidget *widget) {
        const int foreground = widget->getForegroundProcessId();
        return foreground > 0 && foreground != widget->getShellPID();
    }

    bool confirmClose() {
        return QMessageBox::question(this, windowTitle(),
                                     label("A program is still running. Close the terminal?",
                                           "仍有程序在运行。关闭终端吗？"),
                                     QMessageBox::Yes | QMessageBox::Cancel,
                                     QMessageBox::Cancel) == QMessageBox::Yes;
    }

    void closeTab(int index, bool finished = false) {
        QPointer<QTermWidget> widget(static_cast<QTermWidget *>(this->widget(index)));
        if (!widget || (!finished && hasForegroundProcess(widget) && !confirmClose()))
            return;
        // A shell can finish while the confirmation dialog runs its event loop.
        if (!widget || indexOf(widget) < 0)
            return;
        removeTab(indexOf(widget));
        widget->deleteLater();
        if (count() == 0)
            close();
    }

    void applyFont(QTermWidget *widget) const {
        auto font = QFontDatabase::systemFont(QFontDatabase::FixedFont);
        font.setPointSize(m_pointSize);
        widget->setTerminalFont(font);
    }

    void setPointSize(int size) {
        m_pointSize = std::clamp(size, 8, 28);
        for (int i = 0; i < count(); ++i)
            applyFont(static_cast<QTermWidget *>(widget(i)));
        m_settings.setValue("appearance/pointSize", m_pointSize);
    }

    void updateAppearance() {
        const bool snowNight = m_theme == "snow-night";
        const bool followsDesktop = !snowNight && m_theme != "light" && m_theme != "dark";
        const bool dark = followsDesktop ? m_appearance.dark() : snowNight || m_theme == "dark";
        const auto &theme = snowNight ? SnowNightTheme : dark ? DarkTheme : LightTheme;
        const QString scheme = QString::fromLatin1(theme.scheme);
        const auto colors = followsDesktop ? m_appearance.palette() : QVariantMap{};
        const auto color = [&colors](const char *role, const char *fallback) {
            return colors.value(QString::fromLatin1(role), QString::fromLatin1(fallback)).toString();
        };
        const auto surface = color("surfaceContainer", theme.surface);
        const auto ink = color("textPrimary", theme.ink);
        const auto accent = color("primary", theme.accent);
        const auto selected = color("primaryContainer", theme.selected);
        const auto hover = color("surfaceElevated", theme.hover);
        const auto background = QString::fromLatin1(theme.background);
        const auto closeIcon = dark ? "close-light.svg" : "close.svg";
        const auto outline = color("outline", theme.outline);
        const QString style =
            QStringLiteral(
                "QTabWidget { background: %1; color: %2; }"
                "QTabWidget::pane { border: 0; background: %6; }"
                "QTabBar::tab { background: transparent; color: %2; border: 1px solid transparent;"
                " border-radius: 12px; min-width: 64px; max-width: 210px; margin: 4px 2px;"
                " padding: 7px 12px; }"
                "QTabBar::tab:selected { background: %3; }"
                "QTabBar::tab:!selected:hover { background: %4; }"
                "QTabBar::tab:focus { border-color: %5; }"
                "QTabBar::close-button { image: url(:/owode-terminal/%7);"
                " width: 19px; height: 19px; border-radius: 9px; }"
                "QTabBar::close-button:hover { background: %4; }"
                "QTabBar::close-button:pressed { background: %3; }"
                "QScrollBar:vertical { width: 12px; background: %6; margin: 2px; }"
                "QScrollBar::handle:vertical { background: %8; border-radius: 4px; min-height: "
                "28px; }"
                "QScrollBar::handle:vertical:hover { background: %5; }"
                "QScrollBar::add-line:vertical, QScrollBar::sub-line:vertical { height: 0; }"
                "QScrollBar::add-page:vertical, QScrollBar::sub-page:vertical { background: none; }"
                "QToolButton { color: %2; border: 1px solid transparent; border-radius: 11px; }"
                "QToolButton:hover { background: %4; }"
                "QToolButton:pressed { background: %3; }"
                "QToolButton:focus { border-color: %5; }"
                "QToolButton::menu-indicator { image: none; }"
                "QMenu { background: %4; color: %2; }"
                "QMenu::item:selected { background: %3; color: %2; }")
                .arg(surface, ink, selected, hover, accent, background, closeIcon, outline);
        if (styleSheet() != style) {
            QPalette palette = QApplication::palette();
            palette.setColor(QPalette::Window, QColor(surface));
            palette.setColor(QPalette::WindowText, QColor(ink));
            palette.setColor(QPalette::Button, QColor(hover));
            palette.setColor(QPalette::ButtonText, QColor(ink));
            palette.setColor(QPalette::Base, QColor(background));
            palette.setColor(QPalette::Text, QColor(ink));
            palette.setColor(QPalette::Highlight, QColor(selected));
            palette.setColor(QPalette::HighlightedText, QColor(ink));
            QApplication::setPalette(palette);
            setStyleSheet(style);
        }
        if (scheme != m_colorScheme) {
            setWindowIcon(QIcon(dark ? ":/owode-terminal/terminal-light.svg"
                                     : ":/owode-terminal/terminal.svg"));
            m_colorScheme = scheme;
            for (int i = 0; i < count(); ++i)
                static_cast<QTermWidget *>(widget(i))->setColorScheme(m_colorScheme);
        }

        setWindowTitle(label("owoDE Terminal", "owoDE 终端"));
        m_newAction->setText(label("New tab", "新建标签页"));
        m_closeAction->setText(label("Close tab", "关闭标签页"));
        m_copyAction->setText(label("Copy", "复制"));
        m_pasteAction->setText(label("Paste", "粘贴"));
        m_findAction->setText(label("Find in terminal", "在终端中查找"));
        m_zoomIn->setText(label("Increase text size", "放大文字"));
        m_zoomOut->setText(label("Decrease text size", "缩小文字"));
        m_resetZoom->setText(label("Reset text size", "重置文字大小"));
        m_themeMenu->setTitle(label("Theme", "主题"));
        const auto themeActions = m_themeMenu->actions();
        themeActions[0]->setText(label("Follow desktop", "跟随桌面"));
        themeActions[1]->setText(label("Light", "浅色"));
        themeActions[2]->setText(label("Dark", "深色"));
        themeActions[3]->setText(label("Snow Night", "雪山夜色"));
        for (auto *action : themeActions)
            action->setChecked(action->data().toString() ==
                               (followsDesktop ? QStringLiteral("system") : m_theme));
        m_shellMenu->setTitle(label("Shell for new tabs", "新标签页的 Shell"));
        const auto shellActions = m_shellMenu->actions();
        shellActions[0]->setText(label("Smart completion (Fish)", "智能补全（Fish）"));
        shellActions[0]->setEnabled(!m_fishProgram.isEmpty());
        shellActions[0]->setChecked(usesSmartShell());
        shellActions[1]->setText(label("System shell", "系统 Shell"));
        shellActions[1]->setChecked(!usesSmartShell());
        m_learningAction->setText(label("Learn frequent commands", "学习常用命令"));
        m_clearHistoryAction->setText(label("Clear learned commands…", "清除学习记录…"));
        m_completionHelp->setText(label("Completion shortcuts", "补全快捷键"));
        m_completionHelp->setEnabled(!m_fishProgram.isEmpty());
        m_newTab.setAccessibleName(m_newAction->text());
        m_newTab.setToolTip(m_newAction->text());
        m_menuButton.setAccessibleName(label("Terminal menu", "终端菜单"));
        m_menuButton.setToolTip(m_menuButton.accessibleName());
    }

    owode::AppAppearance m_appearance;
    QSettings m_settings{QStandardPaths::writableLocation(QStandardPaths::ConfigLocation) +
                             "/owode/terminal.conf",
                         QSettings::IniFormat};
    QString m_theme = m_settings.value("appearance/theme", "system").toString();
    QString m_shellProfile = m_settings.value("shell/profile", "fish").toString();
    const QString m_fishProgram = QStandardPaths::findExecutable("fish");
    int m_pointSize =
        std::clamp(m_settings.value("appearance/pointSize", DefaultPointSize).toInt(), 8, 28);
    QString m_colorScheme;
    QToolButton m_newTab, m_menuButton;
    QMenu m_menu{this};
    QMenu *m_themeMenu = nullptr;
    QMenu *m_shellMenu = nullptr;
    QAction *m_learningAction = nullptr, *m_clearHistoryAction = nullptr;
    QAction *m_completionHelp = nullptr;
    QAction *m_newAction = nullptr, *m_closeAction = nullptr, *m_copyAction = nullptr,
            *m_pasteAction = nullptr, *m_findAction = nullptr, *m_zoomIn = nullptr,
            *m_zoomOut = nullptr, *m_resetZoom = nullptr;
};
} // namespace

int main(int argc, char **argv) {
    QApplication app(argc, argv);
    app.setApplicationName("owode-terminal");
    app.setApplicationVersion(OWODE_TERMINAL_VERSION);
    app.setDesktopFileName("org.owode.Terminal");
    app.setStyle(QStyleFactory::create("Fusion"));

    QCommandLineParser parser;
    parser.setApplicationDescription("owoDE Terminal");
    parser.addHelpOption();
    parser.addVersionOption();
    const QCommandLineOption cwdOption("working-directory", "Start in this directory.",
                                       "directory");
    parser.addOption(cwdOption);
    parser.process(app);

    const auto target = parser.value(cwdOption);
    if (!parser.positionalArguments().isEmpty() ||
        (parser.isSet(cwdOption) && !QFileInfo(target).isDir()))
        parser.showHelp(EXIT_FAILURE);
    const auto directory =
        target.isEmpty() ? QDir::homePath() : QFileInfo(target).absoluteFilePath();
    TerminalWindow window(directory);
    window.show();
    return app.exec();
}
