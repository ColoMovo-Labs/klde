// SPDX-License-Identifier: GPL-3.0-or-later
#include "ExtensionManagerBackend.h"

#include "../i18n/LocaleVoiceModel.h"
#include "../mock/SystemStateModel.h"
#include "../settings/ShellSettings.h"
#include "../theme/WallpaperTheme.h"

#include <QDesktopServices>
#include <QDir>
#include <QDirIterator>
#include <QFile>
#include <QFileInfo>
#include <QJsonDocument>
#include <QJsonObject>
#include <QProcess>
#include <QRegularExpression>
#include <QStandardPaths>
#include <QTemporaryDir>

namespace klde {
namespace {

bool validExtensionId(const QString &id, bool isTheme) {
    static const QRegularExpression re(QStringLiteral("^[a-z0-9][a-z0-9_-]{0,47}$"));
    static const QStringList reservedTheme{QStringLiteral("snow"), QStringLiteral("abstract"),
                                           QStringLiteral("quiet"), QStringLiteral("kemono"),
                                           QStringLiteral("custom")};
    static const QStringList reservedLang{QStringLiteral("standard"), QStringLiteral("cute")};
    if (!re.match(id).hasMatch())
        return false;
    return isTheme ? !reservedTheme.contains(id) : !reservedLang.contains(id);
}

bool copyDirectoryRecursively(const QString &srcPath, const QString &dstPath) {
    QDir src(srcPath);
    if (!src.exists())
        return false;
    if (!QDir().mkpath(dstPath))
        return false;
    const auto entries =
        src.entryInfoList(QDir::Dirs | QDir::Files | QDir::NoDotAndDotDot | QDir::NoSymLinks);
    for (const QFileInfo &entry : entries) {
        const QString target = QDir(dstPath).filePath(entry.fileName());
        if (entry.isDir()) {
            if (!copyDirectoryRecursively(entry.absoluteFilePath(), target))
                return false;
        } else if (entry.isFile()) {
            QFile::remove(target);
            if (!QFile::copy(entry.absoluteFilePath(), target))
                return false;
        }
    }
    return true;
}

QString findPackFolderForId(const QStringList &roots, const QString &manifestName,
                            const QString &targetId, bool &isUserScope) {
    const QString userBase =
        QDir::cleanPath(QStandardPaths::writableLocation(QStandardPaths::GenericDataLocation));
    for (const QString &rootPath : roots) {
        const QDir root(rootPath);
        if (!root.exists())
            continue;
        const auto dirs = root.entryInfoList(QDir::Dirs | QDir::NoDotAndDotDot);
        for (const QFileInfo &d : dirs) {
            QFile mf(QDir(d.absoluteFilePath()).filePath(manifestName));
            if (!mf.open(QIODevice::ReadOnly) || mf.size() > 262144)
                continue;
            const auto obj = QJsonDocument::fromJson(mf.readAll()).object();
            if (obj.value(QStringLiteral("id")).toString().trimmed() == targetId) {
                const QString abs = QDir::cleanPath(d.absoluteFilePath());
                isUserScope = !userBase.isEmpty() && abs.startsWith(userBase + QLatin1Char('/'));
                return abs;
            }
        }
    }
    isUserScope = false;
    return {};
}

} // namespace

ExtensionManagerBackend::ExtensionManagerBackend(WallpaperTheme *wallpaperTheme,
                                                 LocaleVoiceModel *language,
                                                 ShellSettings *settings, SystemStateModel *state,
                                                 QObject *parent)
    : QObject(parent), m_wallpaperTheme(wallpaperTheme), m_language(language), m_settings(settings),
      m_state(state) {
    if (m_wallpaperTheme)
        connect(m_wallpaperTheme, &WallpaperTheme::packsChanged, this, [this] {
            ++m_revision;
            emit extensionsChanged();
        });
    if (m_language) {
        connect(m_language, &LocaleVoiceModel::changed, this, [this] {
            ++m_revision;
            emit extensionsChanged();
        });
    }
    if (m_settings)
        connect(m_settings, &ShellSettings::changed, this, [this] {
            ++m_revision;
            emit extensionsChanged();
        });
    if (m_state)
        connect(m_state, &SystemStateModel::changed, this, [this] {
            ++m_revision;
            emit extensionsChanged();
        });
}

QString ExtensionManagerBackend::userExtensionsRoot() const {
    QString base = QStandardPaths::writableLocation(QStandardPaths::GenericDataLocation);
    if (base.isEmpty())
        base = QDir::homePath() + QStringLiteral("/.local/share");
    return QDir::cleanPath(base + QStringLiteral("/owode"));
}

QVariantList ExtensionManagerBackend::themePacks() const {
    if (!m_wallpaperTheme)
        return {};
    const QString locale = m_language ? m_language->locale() : QStringLiteral("zh_CN");
    const QString activeWallpaper =
        m_state ? m_state->value(QStringLiteral("appearance.wallpaper")).toString() : QString();
    const QStringList searchDirs = WallpaperTheme::packSearchDirectories();
    QVariantList raw = m_wallpaperTheme->availableThemePacks(locale, m_wallpaperTheme->packRevision());
    QVariantList enriched;
    for (const QVariant &v : raw) {
        QVariantMap item = v.toMap();
        const QString id = item.value(QStringLiteral("id")).toString();
        bool isUser = false;
        const QString path =
            findPackFolderForId(searchDirs, QStringLiteral("theme-pack.json"), id, isUser);
        item.insert(QStringLiteral("installPath"), path);
        item.insert(QStringLiteral("userScope"), isUser);
        item.insert(QStringLiteral("removable"), isUser && !path.isEmpty());
        item.insert(QStringLiteral("active"), activeWallpaper == id);
        enriched.append(item);
    }
    return enriched;
}

QVariantList ExtensionManagerBackend::languagePacks() const {
    if (!m_language)
        return {};
    const QString activeVoice = m_language->voice();
    const QStringList searchDirs = LocaleVoiceModel::packSearchDirectories();
    QVariantList raw = m_language->availableVoices();
    QVariantList enriched;
    for (const QVariant &v : raw) {
        QVariantMap item = v.toMap();
        if (!item.value(QStringLiteral("external")).toBool())
            continue;
        const QString id = item.value(QStringLiteral("id")).toString();
        bool isUser = false;
        const QString path =
            findPackFolderForId(searchDirs, QStringLiteral("language-pack.json"), id, isUser);
        item.insert(QStringLiteral("installPath"), path);
        item.insert(QStringLiteral("userScope"), isUser);
        item.insert(QStringLiteral("removable"), isUser && !path.isEmpty());
        item.insert(QStringLiteral("active"), activeVoice == id);
        enriched.append(item);
    }
    return enriched;
}

QVariantList ExtensionManagerBackend::featureModules() const {
    const QVariantMap vals = m_settings ? m_settings->values() : QVariantMap{};
    const bool zh = !m_language || m_language->locale() == QStringLiteral("zh_CN");

    const auto suiteEntry = [](const QString &bin, const QString &labelZh, const QString &labelEn,
                               bool isZh) -> QVariantMap {
        const QString exe = QStandardPaths::findExecutable(bin);
        return {
            {QStringLiteral("binary"), bin},
            {QStringLiteral("name"), isZh ? labelZh : labelEn},
            {QStringLiteral("installed"), !exe.isEmpty()},
        };
    };

    const QVariantList suiteApps{
        suiteEntry(QStringLiteral("owode-files"), QStringLiteral("owo 文件"),
                   QStringLiteral("owo Files"), zh),
        suiteEntry(QStringLiteral("owode-calculator"), QStringLiteral("owo 计算器"),
                   QStringLiteral("owo Calculator"), zh),
        suiteEntry(QStringLiteral("owode-terminal"), QStringLiteral("owo 终端"),
                   QStringLiteral("owo Terminal"), zh),
        suiteEntry(QStringLiteral("owode-editor"), QStringLiteral("owo 编辑器"),
                   QStringLiteral("owo Editor"), zh),
    };

    const QVariantList kdeSuiteApps{
        suiteEntry(QStringLiteral("dolphin"), QStringLiteral("Dolphin 文件"),
                   QStringLiteral("Dolphin Files"), zh),
        suiteEntry(QStringLiteral("konsole"), QStringLiteral("Konsole 终端"),
                   QStringLiteral("Konsole Terminal"), zh),
        suiteEntry(QStringLiteral("kate"), QStringLiteral("Kate 编辑器"),
                   QStringLiteral("Kate Editor"), zh),
        suiteEntry(QStringLiteral("gwenview"), QStringLiteral("Gwenview 看图"),
                   QStringLiteral("Gwenview Photos"), zh),
        suiteEntry(QStringLiteral("okular"), QStringLiteral("Okular 文档"),
                   QStringLiteral("Okular Reader"), zh),
        suiteEntry(QStringLiteral("ark"), QStringLiteral("Ark 归档"),
                   QStringLiteral("Ark Archives"), zh),
    };
    const bool kdeEngineInstalled =
        QFileInfo::exists(QStringLiteral("/usr/lib/x86_64-linux-gnu/qt6/plugins/styles/libowode_kstyle.so")) ||
        QFileInfo::exists(QStringLiteral("/usr/lib64/qt6/plugins/styles/libowode_kstyle.so")) ||
        QFileInfo::exists(QStringLiteral("/usr/lib/qt6/plugins/styles/libowode_kstyle.so"));

    return {
        QVariantMap{
            {QStringLiteral("id"), QStringLiteral("kde-suite-theme")},
            {QStringLiteral("icon"), QStringLiteral("palette")},
            {QStringLiteral("toggleable"), true},
            {QStringLiteral("enabled"), vals.value(QStringLiteral("appearance.kdeSuiteTheme"), true).toBool()},
            {QStringLiteral("badge"),
             kdeEngineInstalled
                 ? (zh ? QStringLiteral("已安装 · KStyle + Kirigami")
                       : QStringLiteral("Installed · KStyle + Kirigami"))
                 : (zh ? QStringLiteral("扩展引擎 · owode-kde-integration")
                       : QStringLiteral("Engine · owode-kde-integration"))},
            {QStringLiteral("name"),
             zh ? QStringLiteral("KDE 应用套件云霜原生主题引擎")
                : QStringLiteral("KDE Gear Native owoDE Theme Engine")},
            {QStringLiteral("description"),
             zh ? QStringLiteral("通过 OwoStyle (KStyle)、OwoDesktop (Kirigami QQC2)、毛玻璃终端配置与圆角顶栏，将 Dolphin、Konsole、Kate、Okular 等现有 KDE 应用无缝转换为云霜原生风格")
                : QStringLiteral("Transforms Dolphin, Konsole, Kate, Okular, and Kirigami apps into native owoDE aesthetic via OwoStyle, OwoDesktop QQC2, frosted terminal profile, and clean headerbars")},
            {QStringLiteral("suiteApps"), kdeSuiteApps},
        },
        QVariantMap{
            {QStringLiteral("id"), QStringLiteral("desktop-icons")},
            {QStringLiteral("icon"), QStringLiteral("apps")},
            {QStringLiteral("toggleable"), true},
            {QStringLiteral("enabled"), vals.value(QStringLiteral("desktop.iconsEnabled"), true).toBool()},
            {QStringLiteral("name"),
             zh ? QStringLiteral("桌面图标与文件画布") : QStringLiteral("Desktop Icons & Files Canvas")},
            {QStringLiteral("description"),
             zh ? QStringLiteral("允许在桌面上直接摆放文件、文件夹与应用快捷方式，支持拖拽排布与拖入添加")
                : QStringLiteral("Place files, folders, and app launchers directly on the desktop with drag-and-drop positioning")},
        },
        QVariantMap{
            {QStringLiteral("id"), QStringLiteral("file-drawer")},
            {QStringLiteral("icon"), QStringLiteral("folder")},
            {QStringLiteral("toggleable"), true},
            {QStringLiteral("enabled"), vals.value(QStringLiteral("desktop.drawerEnabled"), true).toBool()},
            {QStringLiteral("name"),
             zh ? QStringLiteral("桌面悬浮文件抽屉") : QStringLiteral("Desktop Floating File Drawer")},
            {QStringLiteral("description"),
             zh ? QStringLiteral("桌面右侧快捷毛玻璃文件抽屉，一键切换浏览桌面、下载、文档与图片目录")
                : QStringLiteral("Collapsible frosted-glass drawer for quick access to Desktop, Downloads, Documents, and Pictures")},
        },
        QVariantMap{
            {QStringLiteral("id"), QStringLiteral("adaptive-blur-contrast")},
            {QStringLiteral("icon"), QStringLiteral("sun")},
            {QStringLiteral("toggleable"), true},
            {QStringLiteral("enabled"),
             vals.value(QStringLiteral("appearance.adaptiveBlurContrast"), true).toBool()},
            {QStringLiteral("name"),
             zh ? QStringLiteral("深色模糊自动高对比度")
                : QStringLiteral("Adaptive High-Contrast on Dark Blur")},
            {QStringLiteral("description"),
             zh ? QStringLiteral("当毛玻璃浮层下方为深色应用窗口时，自动切换为浅色高对比度文字与控件")
                : QStringLiteral("Automatically switches frosted-glass flyouts to crisp light ink when blurring over dark windows")},
        },
        QVariantMap{
            {QStringLiteral("id"), QStringLiteral("depth-clock")},
            {QStringLiteral("icon"), QStringLiteral("palette")},
            {QStringLiteral("toggleable"), true},
            {QStringLiteral("enabled"),
             vals.value(QStringLiteral("wallpaper.depthEnabled"), true).toBool()},
            {QStringLiteral("name"),
             zh ? QStringLiteral("3D 景深壁纸遮罩引擎")
                : QStringLiteral("3D Depth Clock Occlusion Engine")},
            {QStringLiteral("description"),
             zh ? QStringLiteral("支持主题包前景遮罩图层与 AI 抠图前景对桌面／锁屏大时钟进行立体遮挡")
                : QStringLiteral("Layers theme foreground masks above desktop and lockscreen hero clocks for 3D depth")},
        },
        QVariantMap{
            {QStringLiteral("id"), QStringLiteral("kwin-integrations")},
            {QStringLiteral("icon"), QStringLiteral("overview")},
            {QStringLiteral("toggleable"), false},
            {QStringLiteral("enabled"), true},
            {QStringLiteral("badge"), zh ? QStringLiteral("系统内置 · KWin") : QStringLiteral("Built-in · KWin")},
            {QStringLiteral("name"),
             zh ? QStringLiteral("KWin 窗口切换器与触控板手势扩展")
                : QStringLiteral("KWin Window Switcher & Touchpad Gestures")},
            {QStringLiteral("description"),
             zh ? QStringLiteral("org.owode.switcher 与 owode-gestures 脚本扩展，提供四指工作区切换与圆角毛玻璃窗口特效")
                : QStringLiteral("org.owode.switcher and owode-gestures scripts for Wayland gestures and window switching")},
            {QStringLiteral("suiteApps"), suiteApps},
        },
    };
}

bool ExtensionManagerBackend::toggleFeatureModule(const QString &moduleId, bool enabled) {
    if (!m_settings)
        return false;
    if (moduleId == QStringLiteral("kde-suite-theme"))
        return m_settings->setValue(QStringLiteral("appearance.kdeSuiteTheme"), enabled);
    if (moduleId == QStringLiteral("desktop-icons"))
        return m_settings->setValue(QStringLiteral("desktop.iconsEnabled"), enabled);
    if (moduleId == QStringLiteral("file-drawer"))
        return m_settings->setValue(QStringLiteral("desktop.drawerEnabled"), enabled);
    if (moduleId == QStringLiteral("adaptive-blur-contrast"))
        return m_settings->setValue(QStringLiteral("appearance.adaptiveBlurContrast"), enabled);
    if (moduleId == QStringLiteral("depth-clock"))
        return m_settings->setValue(QStringLiteral("wallpaper.depthEnabled"), enabled);
    return false;
}

bool ExtensionManagerBackend::launchSuiteApp(const QString &binaryName) const {
    static const QStringList allowed{
        QStringLiteral("owode-files"), QStringLiteral("owode-calculator"),
        QStringLiteral("owode-terminal"), QStringLiteral("owode-editor"),
        QStringLiteral("dolphin"), QStringLiteral("konsole"),
        QStringLiteral("kate"), QStringLiteral("gwenview"),
        QStringLiteral("okular"), QStringLiteral("ark")};
    if (!allowed.contains(binaryName))
        return false;
    const QString exe = QStandardPaths::findExecutable(binaryName);
    if (exe.isEmpty())
        return false;
    return QProcess::startDetached(exe, {});
}

void ExtensionManagerBackend::setStatus(const QString &msg, bool isError) {
    m_statusMessage = msg;
    m_statusError = isError;
    emit statusChanged();
}

void ExtensionManagerBackend::reloadAll() {
    if (m_wallpaperTheme)
        m_wallpaperTheme->reloadPacks();
    if (m_language)
        m_language->reloadPacks();
    ++m_revision;
    emit extensionsChanged();
}

bool ExtensionManagerBackend::installFromDirectory(const QString &dirPath) {
    const bool zh = !m_language || m_language->locale() == QStringLiteral("zh_CN");
    QString foundDir;
    bool isTheme = false;

    const QDir root(dirPath);
    if (root.exists(QStringLiteral("theme-pack.json"))) {
        foundDir = root.absolutePath();
        isTheme = true;
    } else if (root.exists(QStringLiteral("language-pack.json"))) {
        foundDir = root.absolutePath();
        isTheme = false;
    } else {
        QDirIterator it(dirPath, {QStringLiteral("theme-pack.json"), QStringLiteral("language-pack.json")},
                        QDir::Files, QDirIterator::Subdirectories);
        if (it.hasNext()) {
            const QFileInfo mf(it.next());
            foundDir = mf.absolutePath();
            isTheme = (mf.fileName() == QStringLiteral("theme-pack.json"));
        }
    }

    if (foundDir.isEmpty()) {
        setStatus(zh ? QStringLiteral("未找到有效的 theme-pack.json 或 language-pack.json 清单")
                     : QStringLiteral("No valid theme-pack.json or language-pack.json found"),
                  true);
        return false;
    }

    QFile mf(QDir(foundDir).filePath(isTheme ? QStringLiteral("theme-pack.json")
                                             : QStringLiteral("language-pack.json")));
    if (!mf.open(QIODevice::ReadOnly) || mf.size() > 262144) {
        setStatus(zh ? QStringLiteral("扩展包清单文件无法读取或体积超限")
                     : QStringLiteral("Manifest unreadable or exceeds 256 KiB"),
                  true);
        return false;
    }
    const QJsonObject obj = QJsonDocument::fromJson(mf.readAll()).object();
    const QString packId = obj.value(QStringLiteral("id")).toString().trimmed();
    if (!validExtensionId(packId, isTheme)) {
        setStatus(zh ? QStringLiteral("扩展包 ID 无效或与系统内置保留 ID 冲突：%1").arg(packId)
                     : QStringLiteral("Invalid or reserved extension ID: %1").arg(packId),
                  true);
        return false;
    }

    const QString destDir =
        userExtensionsRoot() + (isTheme ? QStringLiteral("/themes/") : QStringLiteral("/languages/")) + packId;
    QDir(destDir).removeRecursively();
    if (!copyDirectoryRecursively(foundDir, destDir)) {
        setStatus(zh ? QStringLiteral("写入用户扩展目录失败：%1").arg(destDir)
                     : QStringLiteral("Failed to copy extension files to %1").arg(destDir),
                  true);
        return false;
    }

    reloadAll();
    setStatus(zh ? QStringLiteral("已成功安装扩展包「%1」").arg(packId)
                 : QStringLiteral("Installed extension pack '%1'").arg(packId),
              false);
    return true;
}

bool ExtensionManagerBackend::installPackFromUrl(const QUrl &url) {
    const bool zh = !m_language || m_language->locale() == QStringLiteral("zh_CN");
    const QString local = url.isLocalFile() ? url.toLocalFile() : url.toString();
    const QFileInfo info(local);
    if (!info.exists()) {
        setStatus(zh ? QStringLiteral("所选扩展包路径不存在") : QStringLiteral("Selected path does not exist"),
                  true);
        return false;
    }
    if (info.isDir())
        return installFromDirectory(info.absoluteFilePath());

    if (info.fileName() == QStringLiteral("theme-pack.json") ||
        info.fileName() == QStringLiteral("language-pack.json")) {
        return installFromDirectory(info.absolutePath());
    }

    if (info.suffix().compare(QStringLiteral("zip"), Qt::CaseInsensitive) == 0) {
        QTemporaryDir tempDir;
        if (!tempDir.isValid())
            return false;
        const QString py = QStandardPaths::findExecutable(QStringLiteral("python3"));
        if (py.isEmpty()) {
            setStatus(zh ? QStringLiteral("缺少 python3 解压支持") : QStringLiteral("python3 is required to unpack .zip archives"),
                      true);
            return false;
        }
        const QString script = QStringLiteral(
            "import os, sys, zipfile\n"
            "src, dst = sys.argv[1], os.path.realpath(sys.argv[2])\n"
            "with zipfile.ZipFile(src) as zf:\n"
            "    for m in zf.infolist():\n"
            "        target = os.path.realpath(os.path.join(dst, m.filename))\n"
            "        if not (target == dst or target.startswith(dst + os.sep)):\n"
            "            sys.exit(2)\n"
            "    zf.extractall(dst)\n");
        QProcess proc;
        proc.start(py, {QStringLiteral("-c"), script, info.absoluteFilePath(), tempDir.path()});
        if (!proc.waitForFinished(15000) || proc.exitCode() != 0) {
            setStatus(zh ? QStringLiteral("扩展包 ZIP 校验或解压失败")
                         : QStringLiteral("Failed to extract or validate ZIP archive"),
                      true);
            return false;
        }
        return installFromDirectory(tempDir.path());
    }

    setStatus(zh ? QStringLiteral("请选择 .zip 扩展包或 theme-pack.json / language-pack.json")
                 : QStringLiteral("Please select a .zip pack or theme-pack.json / language-pack.json"),
              true);
    return false;
}

bool ExtensionManagerBackend::removeUserPack(const QString &kind, const QString &packId) {
    const bool zh = !m_language || m_language->locale() == QStringLiteral("zh_CN");
    const bool isTheme = (kind == QStringLiteral("theme"));
    if (!isTheme && kind != QStringLiteral("language"))
        return false;

    const QStringList searchDirs =
        isTheme ? WallpaperTheme::packSearchDirectories() : LocaleVoiceModel::packSearchDirectories();
    bool isUser = false;
    const QString path = findPackFolderForId(
        searchDirs, isTheme ? QStringLiteral("theme-pack.json") : QStringLiteral("language-pack.json"),
        packId, isUser);
    if (path.isEmpty() || !isUser) {
        setStatus(zh ? QStringLiteral("系统级扩展包由软件包管理器（apt/dnf）管理，无法在此直接删除")
                     : QStringLiteral("System-installed packs are managed by apt/dnf"),
                  true);
        return false;
    }

    if (!QDir(path).removeRecursively()) {
        setStatus(zh ? QStringLiteral("移除扩展目录失败") : QStringLiteral("Failed to remove extension directory"),
                  true);
        return false;
    }

    if (isTheme && m_state) {
        const auto currentWp = m_state->value(QStringLiteral("appearance.wallpaper")).toString();
        if (currentWp == packId)
            m_state->requestValue(QStringLiteral("appearance.wallpaper"), QStringLiteral("snow"));
    } else if (!isTheme && m_language && m_language->voice() == packId) {
        m_language->setVoice(QStringLiteral("standard"));
        if (m_settings)
            m_settings->setValue(QStringLiteral("language.voice"), QStringLiteral("standard"));
    }

    reloadAll();
    setStatus(zh ? QStringLiteral("已移除用户扩展包「%1」").arg(packId)
                 : QStringLiteral("Removed user extension pack '%1'").arg(packId),
              false);
    return true;
}

bool ExtensionManagerBackend::openUserExtensionsFolder() const {
    const QString root = userExtensionsRoot();
    QDir().mkpath(root + QStringLiteral("/themes"));
    QDir().mkpath(root + QStringLiteral("/languages"));
    const QString owodeFiles = QStandardPaths::findExecutable(QStringLiteral("owode-files"));
    if (!owodeFiles.isEmpty())
        return QProcess::startDetached(owodeFiles, {root});
    return QDesktopServices::openUrl(QUrl::fromLocalFile(root));
}

} // namespace klde
