const page = document.documentElement;
const topBar = document.querySelector(".top-bar");
const motionPreference = matchMedia("(prefers-reduced-motion: reduce)");
const mobileQuery = matchMedia("(max-width: 720px)");
const finePointer = matchMedia("(pointer: fine)");
const arch = document.querySelector(".architecture-transition");
const target = arch?.querySelector(".arch-target");
const monitorRunway = document.getElementById("features");
const monitorSlides = [...document.querySelectorAll(".scene-slide")];
const monitorTabs = [...document.querySelectorAll("[data-monitor-tab]")];
const monitorCaption = document.getElementById("monitor-caption");
const monitorControlGroups = [...document.querySelectorAll("[data-scene-controls]")];
const parallaxStages = [...document.querySelectorAll("[data-parallax-stage]")];
const navLinks = [...document.querySelectorAll("nav a[data-nav]")];
const flyIns = document.querySelectorAll(".collage-stage .piece");
const collageStage = document.getElementById("collage-stage");
const reveals = [...document.querySelectorAll(".monitor-runway, .story-swap, .plugin")];

let revealObserver;
let intro;
let pendingFrame;
let cardTimer;
let settleTimer;
let titleTimer;
let splashTimer;
let loadHandled = false;
let activeSlideIndex = 0;
let activeLang = "zh";
let activeArchKey = "qt";
let activeToneMode = "cute";

const I18N = {
  zh: {
    htmlLang: "zh-CN",
    pageTitle: "owoDE 云霜 · 0.0.1 Alpha",
    navDesktop: "桌面",
    navProject: "项目",
    navTry: "试用云霜",
    themeToNight: "☾ 雪夜",
    themeToDay: "☀ 晴昼",
    toastToNight: "全站雪夜模式已开启 ❄",
    toastToDay: "早安，晴昼云霜 ☀",
    mascotDay: [
      "欢迎来到云霜～",
      "让我们开始接下来的旅行吧～",
      "点上方 22:40 看看全站雪夜模式 ❄"
    ],
    mascotNight: [
      "全站雪夜模式已开启 ❄",
      "晚安，星空下的雪山也很安静～",
      "点 15:21 可以回到晴朗早晨 ☀"
    ],
    heroEyebrow: "open Wayland Desktop · 随昼夜变色的雪山工作区",
    heroSubtitle: "owo 桌面环境 · 代号云霜",
    heroHint: "点上方时序胶囊可切换昼夜",
    specDebianSub: "amd64 配套安装包 · 源码 9c41fd7c5d2c",
    specFedoraSub: "x86_64 配套安装包 · 源码 d3af790c6b53",
    specOtherTitle: "其他发行版",
    specOtherTag: "自行构建 uwu ↗",
    specOtherSub: "Qt 6 / CMake / Ninja · 完整源码开放",
    specArchK: "支持架构",
    specStackK: "桌面会话栈",
    specExplore: "探索云霜桌面",
    scene1Title: "一个简单的桌面",
    scene2Pre: "Material 3 Expressive · 时序胶囊 · 景深时钟",
    scene2Title: "一个美观的桌面",
    scene3Pre: "工作区 · 平铺窗口 · 快捷键",
    scene3Title: "一个高效的桌面",
    chinDay: "☀ 晴昼",
    chinNight: "☾ 雪夜",
    chinTiled: "平铺",
    chinFloating: "浮动",
    btnMin: "最小化终端",
    btnRestore: "从 Dock 还原终端",
    chipTiled: "当前：平铺布局",
    chipFloating: "当前：浮动布局",
    chipTiledMin: "平铺布局 · 终端已收至 Dock",
    chipFloatingMin: "浮动布局 · 终端已收至 Dock",
    archKicker: "底层构成",
    archTitle: "性能与架构",
    archDesc: "owoDE 的界面以 Qt 6 和 Qt Quick 编写。KWin 管理窗口和显示器，Wayland 负责会话，部分旧应用仍可通过 XWayland 运行。",
    archNotes: {
      qt: "Qt 6 / Qt Quick：绘制顶栏、Dock、快捷设置与流畅界面动效。",
      kwin: "KWin 合成器：负责窗口平铺、多显示器排版与丝滑合成渲染。",
      wayland: "Wayland 会话：原生低延迟输入、每屏独立缩放与更清晰的隔离模型。",
      xwayland: "XWayland 兼容层：让依赖 X11 的旧应用也能在云霜中顺畅运行。"
    },
    localHead: "本地偏好设置 · ~/.config/owode",
    localBadge: "仅存本机",
    localRow1: "桌面外观",
    localRow2: "固定的应用",
    localRow3: "快捷键",
    localTag: "本地",
    privacyTitle: "隐私与开源",
    privacyDesc: "桌面外观和常用偏好保存在本机。你可以查看 Shell 的源码和项目许可证，卸载会话也不会破坏你原有的桌面配置。",
    privacyLink: "查看 GitHub 仓库",
    kemonoTitle: "Kemono / Furry 友好",
    kemonoDesc: "喜欢可爱一点的语言，可以在 Hello, owo 里选萌系中文。「让我们开始接下来的旅行吧～」也可以随时换回普通中文。",
    toneCuteBtn: "萌系中文",
    toneStdBtn: "普通中文",
    toneQuotes: {
      cute: "「让我们开始接下来的旅行吧～」",
      standard: "「欢迎使用 owoDE，开始设置你的桌面。」"
    },
    pluginKicker: "后续方向",
    pluginTitle: "为插件化做好准备",
    pluginDesc: "想把主题包、语言包和小组件做成可以单独安装的模块。这些还在规划中。",
    mod1Title: "主题包",
    mod1Sub: "壁纸、配色与昼夜方案",
    mod2Title: "语言包",
    mod2Sub: "普通中文、萌系与多语扩展",
    mod3Title: "小组件",
    mod3Sub: "时序胶囊、顶栏状态与桌面扩展模块",
    dlTitle: "试用云霜",
    dlDesc: "owoDE 0.0.1 Alpha (Pre-release)。每个 ZIP 均含配套桌面 Shell 与会话两份包，一起安装后注销，在登录界面选择 owoDE (Wayland)。",
    dlBadge: "双平台各通过 35 项自动测试",
    dlDebianMeta: "amd64 · 源码 9c41fd7c5d2c · 前往 GitHub Releases 下载",
    dlFedoraMeta: "x86_64 · 源码 d3af790c6b53 · 前往 GitHub Releases 下载",
    copyCmd: "复制命令",
    copySha: "复制校验值",
    copied: "已复制 ✓",
    copyFallback: "请手动复制",
    cliNotes: {
      debian: "恢复原桌面可在登录界面直接切回；卸载登录项：<code>sudo apt remove owode-session</code>",
      fedora: "Alpha RPM 尚未签名，该选项仅影响本次安装；卸载登录项：<code>sudo dnf remove owode-session</code>"
    },
    hintReleases: "GitHub Releases（含冻结源码与 SHA256SUMS）",
    hintInstall: "安装、升级与恢复文档",
    hintNotes: "详细发布说明",
    footerLeft: "owo Desktop Environment · 云霜 0.0.1 Alpha",
    footerRight: "界面取自 owoDE 运行截图，各幕将窗口与雪山壁纸重新排版。"
  },
  cute: {
    htmlLang: "zh-CN",
    pageTitle: "owoDE 云霜 · 0.0.1 Alpha (软乎乎版～)",
    navDesktop: "小桌面",
    navProject: "关于云霜",
    navTry: "抱走云霜～",
    themeToNight: "☾ 晚安雪夜",
    themeToDay: "☀ 早安晴昼",
    toastToNight: "呼呼～整页都换成星空雪夜啦 ❄",
    toastToDay: "早安呀！晴朗软乎乎的云霜回来咯 ☀",
    mascotDay: [
      "呀呼～欢迎来到云霜的小雪山！",
      "让我们一起开启接下来的旅行吧～ owo",
      "点点上面的 22:40，陪我看星空雪夜嘛 ❄"
    ],
    mascotNight: [
      "雪夜模式开好啦～记得早点休息哦 ❄",
      "星空下的小雪山安安静静的，贴贴～",
      "点 15:21 就能叫醒早安太阳公公 ☀"
    ],
    heroEyebrow: "open Wayland Desktop · 会陪你从清晨走到星夜的雪山小桌面～",
    heroSubtitle: "owo 桌面环境 · 代号云霜 uwu",
    heroHint: "戳戳上方时序胶囊，可以变白天黑夜哦～",
    specDebianSub: "amd64 配套安装包 · 源码 9c41fd7c5d2c",
    specFedoraSub: "x86_64 配套安装包 · 源码 d3af790c6b53",
    specOtherTitle: "其他发行版小伙伴",
    specOtherTag: "自己动手编译 uwu ↗",
    specOtherSub: "Qt 6 / CMake / Ninja · 源码全部乖乖开放啦",
    specArchK: "支持架构",
    specStackK: "桌面小组件栈",
    specExplore: "去逛逛云霜桌面～",
    scene1Title: "软乎乎又简单的桌面",
    scene2Pre: "Material 3 Expressive · 时序胶囊 · 景深时钟",
    scene2Title: "一眼心动的雪山桌面",
    scene3Pre: "多工作区 · 乖巧平铺 · 顺手快捷键",
    scene3Title: "干活超顺手的小桌面",
    chinDay: "☀ 晴昼",
    chinNight: "☾ 雪夜",
    chinTiled: "乖乖平铺",
    chinFloating: "自由浮动",
    btnMin: "藏起终端",
    btnRestore: "从 Dock 唤回终端～",
    chipTiled: "现在是：乖乖平铺布局",
    chipFloating: "现在是：自由浮动布局",
    chipTiledMin: "平铺布局 · 终端躲进 Dock 啦",
    chipFloatingMin: "浮动布局 · 终端躲进 Dock 啦",
    archKicker: "内部小秘密",
    archTitle: "轻快又稳稳的底层",
    archDesc: "owoDE 用 Qt 6 和 Qt Quick 细心搭出来哒～ KWin 帮你管好窗口和屏幕，Wayland 负责顺滑会话，老朋友应用也可以通过 XWayland 乖乖运行。",
    archNotes: {
      qt: "Qt 6 / Qt Quick：画出软软的顶栏、Dock、快捷面板和顺滑小动效～",
      kwin: "KWin 合成器：稳稳照顾窗口平铺、多屏排版和每一帧丝滑画面。",
      wayland: "Wayland 会话：低延迟跟手输入、每个屏幕各自缩放，干净又安心。",
      xwayland: "XWayland 小桥梁：让依赖 X11 的老朋友应用也能安心住进云霜里～"
    },
    localHead: "只留在本机的小偏好 · ~/.config/owode",
    localBadge: "绝不乱传",
    localRow1: "桌面打扮",
    localRow2: "常驻小应用",
    localRow3: "顺手快捷键",
    localTag: "存本机",
    privacyTitle: "隐私与开源，都让人放心",
    privacyDesc: "外观和小心思都乖乖留在你自己电脑里～ Shell 源码和协议全都大大方方公开，就算卸载会话也不会弄乱你原来的桌面哦。",
    privacyLink: "去 GitHub 仓库逛逛",
    kemonoTitle: "对 Kemono / Furry 超友好！",
    kemonoDesc: "喜欢可可爱爱的语气？在 Hello, owo 里选萌系中文就好啦～「让我们开始接下来的旅行吧～」想要认真办公时也能随时一键切回普通中文哦。",
    toneCuteBtn: "萌系中文 owo",
    toneStdBtn: "正经普通中文",
    toneQuotes: {
      cute: "「让我们开始接下来的旅行吧～」",
      standard: "「欢迎使用 owoDE，开始设置你的桌面。」"
    },
    pluginKicker: "未来的小愿望",
    pluginTitle: "为插件化留好小口袋",
    pluginDesc: "以后想把主题包、语言包和可爱小组件都做成可以单独装卸的模块～正在认真规划中！",
    mod1Title: "主题包",
    mod1Sub: "壁纸、软萌配色与昼夜小方案",
    mod2Title: "语言包",
    mod2Sub: "普通中文、萌系语风与多语贴贴",
    mod3Title: "小组件",
    mod3Sub: "时序胶囊、顶栏状态与更多桌面小挂件",
    dlTitle: "把云霜带回家试试～",
    dlDesc: "owoDE 0.0.1 Alpha 抢先体验版来啦！每个 ZIP 里都包好了 Shell 和会话两份安装包，装完注销后在登录界面挑 owoDE (Wayland) 就能见面咯。",
    dlBadge: "双平台各通过 35 项自动小测验 ✓",
    dlDebianMeta: "amd64 · 源码 9c41fd7c5d2c · 去 GitHub Releases 抱走",
    dlFedoraMeta: "x86_64 · 源码 d3af790c6b53 · 去 GitHub Releases 抱走",
    copyCmd: "复制安装命令",
    copySha: "复制校验值",
    copied: "复制好啦 ✓",
    copyFallback: "麻烦手动复制一下～",
    cliNotes: {
      debian: "想回原桌面直接在登录界面切回去就好～卸载登录项：<code>sudo apt remove owode-session</code>",
      fedora: "Alpha RPM 还没来得及签名，该选项只影响这次安装哦；卸载登录项：<code>sudo dnf remove owode-session</code>"
    },
    hintReleases: "GitHub Releases（含冻结源码与 SHA256SUMS）",
    hintInstall: "安装、升级与安全恢复指南",
    hintNotes: "详细更新小本本",
    footerLeft: "owo Desktop Environment · 云霜 0.0.1 Alpha uwu",
    footerRight: "界面都来自真实的 owoDE 运行截图，把窗口和雪山壁纸重新排得漂漂亮亮哒。"
  },
  en: {
    htmlLang: "en",
    pageTitle: "owoDE YunShuang · 0.0.1 Alpha",
    navDesktop: "Desktop",
    navProject: "Project",
    navTry: "Try YunShuang",
    themeToNight: "☾ Night",
    themeToDay: "☀ Day",
    toastToNight: "Alpine Night mode enabled ❄",
    toastToDay: "Good morning — Clear Day mode ☀",
    mascotDay: [
      "Welcome to YunShuang~",
      "Let's begin the journey ahead~",
      "Click 22:40 above to preview Night mode ❄"
    ],
    mascotNight: [
      "Alpine Night mode is active ❄",
      "Quiet snowy peaks under the stars~",
      "Click 15:21 to return to bright morning ☀"
    ],
    heroEyebrow: "open Wayland Desktop · Alpine workspace shifting from day to night",
    heroSubtitle: "owo Desktop Environment · Codename YunShuang",
    heroHint: "Click the time capsules above to toggle Day / Night",
    specDebianSub: "amd64 bundle · commit 9c41fd7c5d2c",
    specFedoraSub: "x86_64 bundle · commit d3af790c6b53",
    specOtherTitle: "Other Distros",
    specOtherTag: "Build it yourself uwu ↗",
    specOtherSub: "Qt 6 / CMake / Ninja · Full open source",
    specArchK: "Architectures",
    specStackK: "Session Stack",
    specExplore: "Explore YunShuang",
    scene1Title: "A simple desktop",
    scene2Pre: "Material 3 Expressive · Time Capsule · Depth Clock",
    scene2Title: "A scenic desktop",
    scene3Pre: "Workspaces · Tiling Windows · Shortcuts",
    scene3Title: "A focused desktop",
    chinDay: "☀ Day",
    chinNight: "☾ Night",
    chinTiled: "Tiled",
    chinFloating: "Floating",
    btnMin: "Minimize Terminal",
    btnRestore: "Restore from Dock",
    chipTiled: "Layout: Tiled",
    chipFloating: "Layout: Floating",
    chipTiledMin: "Tiled · Terminal minimized to Dock",
    chipFloatingMin: "Floating · Terminal minimized to Dock",
    archKicker: "Under the Hood",
    archTitle: "Performance & Architecture",
    archDesc: "owoDE's interface is crafted with Qt 6 and Qt Quick. KWin manages windows and displays, Wayland powers the session, and XWayland keeps legacy apps running.",
    archNotes: {
      qt: "Qt 6 / Qt Quick: Renders the top bar, Dock, Quick Settings, and smooth UI motion.",
      kwin: "KWin Compositor: Handles window tiling, multi-monitor layout, and silky compositing.",
      wayland: "Wayland Session: Low-latency native input, per-display scaling, and clean isolation.",
      xwayland: "XWayland Layer: Keeps classic X11 applications working smoothly inside YunShuang."
    },
    localHead: "Local Preferences · ~/.config/owode",
    localBadge: "Local Only",
    localRow1: "Appearance",
    localRow2: "Pinned Apps",
    localRow3: "Shortcuts",
    localTag: "Local",
    privacyTitle: "Private & Open Source",
    privacyDesc: "Appearance and desktop preferences stay on your machine. Inspect the shell source and license anytime — removing the session never breaks your existing desktop.",
    privacyLink: "View GitHub Repository",
    kemonoTitle: "Kemono / Furry Friendly",
    kemonoDesc: "Prefer a warmer, cuter tone? Pick Cute / awww~ mode right inside Hello, owo — or switch back to standard crisp phrasing whenever you like.",
    toneCuteBtn: "awww~ Tone",
    toneStdBtn: "Standard",
    toneQuotes: {
      cute: "\"Let's begin our cozy little journey together~\"",
      standard: "\"Welcome to owoDE. Let's configure your desktop.\""
    },
    pluginKicker: "Roadmap",
    pluginTitle: "Ready for Plugins",
    pluginDesc: "We plan to make themes, language packs, and widgets independently installable modules as owoDE matures.",
    mod1Title: "Theme Packs",
    mod1Sub: "Wallpapers, palettes & day/night schemes",
    mod2Title: "Language Packs",
    mod2Sub: "Standard, cute tones & community locales",
    mod3Title: "Widgets",
    mod3Sub: "Time capsules, top-bar status & desktop extensions",
    dlTitle: "Try YunShuang",
    dlDesc: "owoDE 0.0.1 Alpha (Pre-release). Each ZIP includes the paired Shell and Session packages — install both, log out, and choose owoDE (Wayland) at your display manager.",
    dlBadge: "35 Automated Tests Passed on Both Distros",
    dlDebianMeta: "amd64 · commit 9c41fd7c5d2c · Download on GitHub Releases",
    dlFedoraMeta: "x86_64 · commit d3af790c6b53 · Download on GitHub Releases",
    copyCmd: "Copy Command",
    copySha: "Copy SHA-256",
    copied: "Copied ✓",
    copyFallback: "Copy manually",
    cliNotes: {
      debian: "Switch back to your previous desktop at login anytime; remove session entry: <code>sudo apt remove owode-session</code>",
      fedora: "Alpha RPMs are unsigned; this flag applies only to this install. Remove session: <code>sudo dnf remove owode-session</code>"
    },
    hintReleases: "GitHub Releases (Frozen Source & SHA256SUMS)",
    hintInstall: "Install, Upgrade & Recovery Guide",
    hintNotes: "Full Release Notes",
    footerLeft: "owo Desktop Environment · YunShuang 0.0.1 Alpha",
    footerRight: "All UI windows are real owoDE captures, composed over the YunShuang alpine wallpaper."
  },
  awww: {
    htmlLang: "en",
    pageTitle: "owoDE YunShuang · 0.0.1 Alpha (awww～)",
    navDesktop: "Desk~",
    navProject: "About owo",
    navTry: "Adopt YunShuang~",
    themeToNight: "☾ Starry~",
    themeToDay: "☀ Sunny~",
    toastToNight: "Starry snowy night mode is on~ ❄",
    toastToDay: "Morning sunshine~ crisp frost is back! ☀",
    mascotDay: [
      "Hiii~ welcome to YunShuang's snowy peak! owo",
      "Let's start our cozy little adventure together~",
      "Boop 22:40 up there for starry night mode~ ❄"
    ],
    mascotNight: [
      "Cozy night mode ready~ don't stay up too late! ❄",
      "Quiet stars above the frosty mountains~ uwu",
      "Boop 15:21 to wake up the morning sun~ ☀"
    ],
    heroEyebrow: "open Wayland Desktop · Cozy snowy peaks that shift with your day~",
    heroSubtitle: "owo Desktop Environment · Codename YunShuang uwu",
    heroHint: "Boop the time capsules above to swap Day & Night~",
    specDebianSub: "amd64 cozy bundle · commit 9c41fd7c5d2c",
    specFedoraSub: "x86_64 cozy bundle · commit d3af790c6b53",
    specOtherTitle: "Other Distro Frens",
    specOtherTag: "Build it yourself uwu ↗",
    specOtherSub: "Qt 6 / CMake / Ninja · 100% open & fluffy",
    specArchK: "Supported Arch",
    specStackK: "Comfy Stack",
    specExplore: "Explore YunShuang~",
    scene1Title: "A super comfy desktop~",
    scene2Pre: "Material 3 Expressive · Time Capsule · Depth Clock",
    scene2Title: "A dreamy alpine desktop~",
    scene3Pre: "Workspaces · Snug Tiling · Quick Keys",
    scene3Title: "A snappy little desktop~",
    chinDay: "☀ Sunny",
    chinNight: "☾ Starry",
    chinTiled: "Snug Tile",
    chinFloating: "Floaty",
    btnMin: "Tuck Terminal",
    btnRestore: "Pop Terminal Back~",
    chipTiled: "Mode: Snug Tiling~",
    chipFloating: "Mode: Floaty Windows~",
    chipTiledMin: "Snug Tiling · Terminal napping in Dock",
    chipFloatingMin: "Floaty · Terminal napping in Dock",
    archKicker: "Inside the Fluff",
    archTitle: "Light, Fast & Cozy Core",
    archDesc: "Built with love on Qt 6 and Qt Quick~ KWin keeps every window and screen neatly tucked in, Wayland keeps it buttery smooth, and XWayland welcomes old X11 friends too!",
    archNotes: {
      qt: "Qt 6 / Qt Quick: Paints the glossy top bar, Dock, Quick Settings, and bouncy motion~",
      kwin: "KWin Compositor: Keeps tiling, multi-monitor setups, and every frame silky smooth.",
      wayland: "Wayland Session: Snappy low-latency input, per-display scaling, clean & safe~",
      xwayland: "XWayland Bridge: Lets classic X11 apps hang out cozily inside YunShuang too!"
    },
    localHead: "Safe on Your Own Device · ~/.config/owode",
    localBadge: "Local Only~",
    localRow1: "Desktop Looks",
    localRow2: "Pinned Goodies",
    localRow3: "Handy Shortcuts",
    localTag: "Local",
    privacyTitle: "Private, Open & Friendly",
    privacyDesc: "All your looks and prefs stay right on your own computer~ Shell code and licenses are wide open, and removing the session never messes up your old desktop!",
    privacyLink: "Visit GitHub Repo~",
    kemonoTitle: "Kemono / Furry Friendly! owo",
    kemonoDesc: "Love softer, cuter messages? Pick Cute / awww~ right inside Hello, owo — \"Let's begin our cozy little journey together~\" — and switch back to serious mode anytime!",
    toneCuteBtn: "awww~ Mode owo",
    toneStdBtn: "Serious Mode",
    toneQuotes: {
      cute: "\"Let's begin our cozy little journey together~ owo\"",
      standard: "\"Welcome to owoDE. Let's configure your desktop.\""
    },
    pluginKicker: "Coming Up Next~",
    pluginTitle: "Pockets Ready for Plugins",
    pluginDesc: "We're planning pluggable theme packs, language packs, and adorable widgets you can mix and match! Still cooking in the oven~",
    mod1Title: "Theme Packs",
    mod1Sub: "Wallpapers, soft palettes & day/night vibes",
    mod2Title: "Language Packs",
    mod2Sub: "Standard, awww~ cute & community locales",
    mod3Title: "Widgets",
    mod3Sub: "Time capsules, bar pills & cozy desktop add-ons",
    dlTitle: "Bring YunShuang Home~",
    dlDesc: "owoDE 0.0.1 Alpha (Pre-release)! Each ZIP packs both the Shell and Session packages — install them together, log out, and pick owoDE (Wayland) on your login screen~",
    dlBadge: "35 Auto-Tests Passed on Both Distros ✓",
    dlDebianMeta: "amd64 · commit 9c41fd7c5d2c · Grab on GitHub Releases",
    dlFedoraMeta: "x86_64 · commit d3af790c6b53 · Grab on GitHub Releases",
    copyCmd: "Copy Command~",
    copySha: "Copy SHA-256",
    copied: "Copied~ ✓",
    copyFallback: "Copy manually pls~",
    cliNotes: {
      debian: "You can always pick your old desktop at login~ To remove session: <code>sudo apt remove owode-session</code>",
      fedora: "Alpha RPMs aren't signed yet, so this flag only applies once~ Remove session: <code>sudo dnf remove owode-session</code>"
    },
    hintReleases: "GitHub Releases (Frozen Source & SHA256SUMS)",
    hintInstall: "Install, Upgrade & Safe Recovery Guide",
    hintNotes: "Detailed Release Notes",
    footerLeft: "owo Desktop Environment · YunShuang 0.0.1 Alpha uwu",
    footerRight: "Real owoDE desktop captures arranged with love over YunShuang's snowy mountains~"
  }
};

function t() {
  return I18N[activeLang] || I18N.zh;
}

const clamp = (value, min = 0, max = 1) => Math.min(max, Math.max(min, value));
const smoothstep = (value) => value * value * (3 - 2 * value);
const easeOutCubic = (value) => 1 - Math.pow(1 - value, 3);

flyIns.forEach((item, index) => {
  item.style.setProperty("--order", index);
  const depth = Number(item.dataset.depth || 1);
  item.style.setProperty("--depth", depth);
});

/* 1. Subtle pointer depth drift on Hero Collage + frost cursor sheen on cards */
if (finePointer.matches) {
  if (collageStage && !motionPreference.matches) {
    collageStage.addEventListener("pointermove", (e) => {
      if (mobileQuery.matches) return;
      const rect = collageStage.getBoundingClientRect();
      const nx = ((e.clientX - rect.left) / rect.width - 0.5) * 2;
      const ny = ((e.clientY - rect.top) / rect.height - 0.5) * 2;
      collageStage.style.setProperty("--px", `${(-nx * 6.5).toFixed(2)}px`);
      collageStage.style.setProperty("--py", `${(-ny * 4.5).toFixed(2)}px`);
    });
    collageStage.addEventListener("pointerleave", () => {
      collageStage.style.setProperty("--px", "0px");
      collageStage.style.setProperty("--py", "0px");
    });
  }
  document.querySelectorAll("[data-sheen]").forEach((card) => {
    card.addEventListener("pointermove", (e) => {
      const rect = card.getBoundingClientRect();
      card.style.setProperty("--mx", `${(e.clientX - rect.left).toFixed(1)}px`);
      card.style.setProperty("--my", `${(e.clientY - rect.top).toFixed(1)}px`);
    });
  });
}

/* 2. Full-site Light / Dark theme controller (Hero capsules + Header button + Monitor chin) + Mascot greeting */
const heroCover = document.getElementById("hero-cover");
const heroSettingsImg = document.getElementById("hero-settings-img");
const siteThemeBtn = document.getElementById("site-theme-btn");
const heroModeBtns = [...document.querySelectorAll("[data-hero-mode]")];
const heroMascotBtn = document.getElementById("hero-mascot-btn");
const heroMascotImg = document.getElementById("hero-mascot-img");
const mascotToast = document.getElementById("mascot-toast");
const heroMascotCycle = [
  "scene-assets/mascot-badge.webp?v=14",
  "scene-assets/mascot-welcome.webp?v=14",
  "scene-assets/mascot-night.webp?v=14"
];
let mascotToastTimer;
let mascotLineIndex = 0;

function showMascotToast(text) {
  if (!mascotToast) return;
  mascotToast.textContent = text;
  mascotToast.classList.add("is-visible");
  window.clearTimeout(mascotToastTimer);
  mascotToastTimer = window.setTimeout(() => mascotToast.classList.remove("is-visible"), 2600);
}

function boopMascot(customLine) {
  if (!heroMascotBtn) return;
  heroMascotBtn.classList.remove("is-boop");
  void heroMascotBtn.offsetWidth;
  heroMascotBtn.classList.add("is-boop");
  const dict = t();
  const isNight = page.dataset.theme === "dark";
  const pool = isNight ? dict.mascotNight : dict.mascotDay;
  const idx = mascotLineIndex++;
  if (heroMascotImg) heroMascotImg.src = heroMascotCycle[idx % heroMascotCycle.length];
  const line = customLine || pool[idx % pool.length];
  showMascotToast(line);
}

function syncThemeToggleLabel() {
  if (!siteThemeBtn) return;
  const isNight = page.dataset.theme === "dark";
  const dict = t();
  siteThemeBtn.setAttribute("aria-pressed", String(isNight));
  siteThemeBtn.textContent = isNight ? dict.themeToDay : dict.themeToNight;
}

function setSiteTheme(mode, notify = true) {
  const isNight = mode === "night" || mode === "dark";
  const dict = t();
  page.dataset.theme = isNight ? "dark" : "light";
  if (heroCover) heroCover.dataset.heroTheme = isNight ? "night" : "day";
  if (heroSettingsImg) {
    heroSettingsImg.src = isNight ? "scene-assets/settings.png" : "scene-assets/settings-light.webp";
  }
  heroModeBtns.forEach((btn) => {
    const active = btn.dataset.heroMode === (isNight ? "night" : "day");
    btn.classList.toggle("is-active", active);
    btn.setAttribute("aria-pressed", String(active));
  });
  syncThemeToggleLabel();
  if (notify) {
    showMascotToast(isNight ? dict.toastToNight : dict.toastToDay);
  }
}
heroModeBtns.forEach((btn) => {
  btn.addEventListener("click", () => setSiteTheme(btn.dataset.heroMode, true));
});
siteThemeBtn?.addEventListener("click", () => {
  setSiteTheme(page.dataset.theme === "dark" ? "day" : "night", false);
});
heroMascotBtn?.addEventListener("click", () => boopMascot());

/* 3. Semi-skeuomorphic Monitor Showcase slide controller */
function setMonitorSlide(index) {
  const clamped = clamp(index, 0, monitorSlides.length - 1);
  if (clamped === activeSlideIndex && monitorSlides[clamped]?.classList.contains("is-active")) return;
  activeSlideIndex = clamped;
  monitorSlides.forEach((slide, i) => {
    slide.classList.toggle("is-active", i === clamped);
  });
  monitorTabs.forEach((tab, i) => {
    tab.setAttribute("aria-selected", String(i === clamped));
  });
  monitorControlGroups.forEach((group) => {
    group.hidden = Number(group.dataset.sceneControls) !== clamped;
  });
}

monitorTabs.forEach((tab) => {
  tab.addEventListener("click", () => {
    const targetIdx = Number(tab.dataset.monitorTab);
    setMonitorSlide(targetIdx);
    monitorRunway?.classList.add("in-view");
    if (monitorRunway?.hasAttribute("data-monitor-sticky") && !mobileQuery.matches) {
      const runwayTop = monitorRunway.offsetTop - 58;
      const travel = Math.max(0, monitorRunway.offsetHeight - (innerHeight - 58));
      const stops = [0.06, 0.5, 0.94];
      const targetY = runwayTop + travel * stops[targetIdx];
      window.scrollTo({ top: targetY, behavior: motionPreference.matches ? "auto" : "smooth" });
    }
  });
});

/* 4. Live Depth Clock in Slide 1 */
const clockH = document.getElementById("clock-h");
const clockM = document.getElementById("clock-m");
function syncDepthClock() {
  if (!clockH || !clockM) return;
  const now = new Date();
  clockH.textContent = String(now.getHours()).padStart(2, "0");
  clockM.textContent = String(now.getMinutes()).padStart(2, "0");
}
syncDepthClock();
window.setInterval(syncDepthClock, 15000);

/* 5. Slide 1 interactive Day <-> Night alpine crossfade */
const sceneDayNight = document.getElementById("scene-daynight");
const cycleBtns = [...document.querySelectorAll("[data-cycle]")];
function setSceneCycle(mode) {
  if (!sceneDayNight) return;
  const isNight = mode === "night";
  sceneDayNight.classList.toggle("is-night", isNight);
  sceneDayNight.classList.toggle("night", isNight);
  sceneDayNight.classList.toggle("day", !isNight);
  cycleBtns.forEach((btn) => btn.setAttribute("aria-pressed", String(btn.dataset.cycle === mode)));
}
cycleBtns.forEach((btn) => {
  btn.addEventListener("click", () => setSceneCycle(btn.dataset.cycle));
});

/* 6. Slide 2 interactive Tiled <-> Floating + Dock minimize/restore */
const sceneWorkspace = document.getElementById("scene-workspace");
const layoutBtns = [...document.querySelectorAll("[data-layout]")];
const btnMinimize = document.getElementById("btn-minimize");
const demoDock = document.getElementById("demo-dock");
const workspaceChip = document.getElementById("workspace-chip");
let workspaceLayout = "tiled";
let terminalMinimized = false;

function syncWorkspaceUI() {
  if (!sceneWorkspace) return;
  const dict = t();
  sceneWorkspace.classList.toggle("is-floating", workspaceLayout === "floating");
  sceneWorkspace.classList.toggle("is-minimized", terminalMinimized);
  layoutBtns.forEach((btn) => btn.setAttribute("aria-pressed", String(btn.dataset.layout === workspaceLayout)));
  if (btnMinimize) {
    btnMinimize.setAttribute("aria-pressed", String(terminalMinimized));
    btnMinimize.textContent = terminalMinimized ? dict.btnRestore : dict.btnMin;
  }
  if (workspaceChip) {
    if (workspaceLayout === "tiled") {
      workspaceChip.textContent = terminalMinimized ? dict.chipTiledMin : dict.chipTiled;
    } else {
      workspaceChip.textContent = terminalMinimized ? dict.chipFloatingMin : dict.chipFloating;
    }
  }
}
layoutBtns.forEach((btn) => {
  btn.addEventListener("click", () => {
    workspaceLayout = btn.dataset.layout;
    syncWorkspaceUI();
  });
});
function toggleMinimizeTerminal() {
  terminalMinimized = !terminalMinimized;
  syncWorkspaceUI();
  if (demoDock) {
    demoDock.classList.remove("is-pulsing");
    void demoDock.offsetWidth;
    demoDock.classList.add("is-pulsing");
  }
}
btnMinimize?.addEventListener("click", toggleMinimizeTerminal);
demoDock?.addEventListener("click", toggleMinimizeTerminal);

/* 7. Interactive architecture layer pills */
const archNote = document.getElementById("arch-note");
const archPills = [...document.querySelectorAll(".arch-pill")];
function syncArchNote() {
  const dict = t();
  if (archNote && dict.archNotes?.[activeArchKey]) {
    archNote.textContent = dict.archNotes[activeArchKey];
  }
}
function activateArchPill(pill) {
  activeArchKey = pill.dataset.archKey || "qt";
  archPills.forEach((btn) => btn.classList.toggle("is-active", btn === pill));
  syncArchNote();
}
if (archPills.length) {
  activateArchPill(archPills[0]);
  archPills.forEach((pill) => {
    pill.addEventListener("click", () => activateArchPill(pill));
    pill.addEventListener("mouseenter", () => activateArchPill(pill));
    pill.addEventListener("focus", () => activateArchPill(pill));
  });
}

/* 8. Interactive Kemono / Standard tone preview (synced with mascot sticker & bubble) */
const toneStickers = {
  cute: "scene-assets/mascot-welcome.webp?v=14",
  standard: "scene-assets/mascot-pout.webp?v=14"
};
const toneQuoteEl = document.getElementById("tone-quote");
const welcomeBubbleEl = document.getElementById("welcome-bubble");
const welcomeMascotImg = document.getElementById("welcome-mascot-img");
const toneBtns = [...document.querySelectorAll(".tone-btn")];

function syncToneDemo(animate = false) {
  const dict = t();
  const quote = dict.toneQuotes?.[activeToneMode] || "";
  toneBtns.forEach((b) => b.setAttribute("aria-pressed", String(b.dataset.tone === activeToneMode)));
  if (!animate) {
    if (toneQuoteEl) toneQuoteEl.textContent = quote;
    if (welcomeBubbleEl) welcomeBubbleEl.textContent = quote;
    if (welcomeMascotImg && toneStickers[activeToneMode]) welcomeMascotImg.src = toneStickers[activeToneMode];
    return;
  }
  toneQuoteEl?.classList.add("is-switching");
  welcomeBubbleEl?.classList.add("is-switching");
  welcomeMascotImg?.classList.add("is-switching");
  window.setTimeout(() => {
    if (toneQuoteEl) {
      toneQuoteEl.textContent = quote;
      toneQuoteEl.classList.remove("is-switching");
    }
    if (welcomeBubbleEl) {
      welcomeBubbleEl.textContent = quote;
      welcomeBubbleEl.classList.remove("is-switching");
    }
    if (welcomeMascotImg && toneStickers[activeToneMode]) {
      welcomeMascotImg.src = toneStickers[activeToneMode];
      welcomeMascotImg.classList.remove("is-switching");
    }
  }, 130);
}
toneBtns.forEach((btn) => {
  btn.addEventListener("click", () => {
    const mode = btn.dataset.tone;
    if (!mode || !toneStickers[mode]) return;
    activeToneMode = mode;
    syncToneDemo(true);
  });
});

/* 9. Release Install CLI Switcher + One-click Copy */
const installPresets = {
  debian: {
    cmd: [
      "unzip owoDE-0.0.1-Alpha-YunShuang-Debian13-amd64.zip -d owode-debian && cd owode-debian",
      "sha256sum -c SHA256SUMS",
      "sudo apt install ./klde-shell-preview_0.1.0-1_amd64.deb ./owode-session_0.1.0-1_all.deb"
    ].join("\n"),
    shaShort: "ZIP SHA-256: 1eb098ff…a0df33d",
    shaFull: "1eb098ffbe7a5614a1616f08cc8bfb117ce47ac67f3e12f1d2c4a58b6a0df33d  owoDE-0.0.1-Alpha-YunShuang-Debian13-amd64.zip"
  },
  fedora: {
    cmd: [
      "unzip owoDE-0.0.1-Alpha-YunShuang-Fedora45-x86_64.zip -d owode-fedora && cd owode-fedora",
      "sha256sum -c SHA256SUMS",
      "sudo dnf --setopt=localpkg_gpgcheck=False install ./klde-shell-preview-*.rpm ./owode-session-*.rpm"
    ].join("\n"),
    shaShort: "ZIP SHA-256: 514b6495…da048bd",
    shaFull: "514b6495d16483b32f8331e49c6103ad3c5c358d13c47e52f22e2c7d6da048bd  owoDE-0.0.1-Alpha-YunShuang-Fedora45-x86_64.zip"
  }
};
let activeDistro = "debian";
const cliCode = document.getElementById("cli-code");
const cliNote = document.getElementById("cli-note");
const cliShaShort = document.getElementById("cli-sha-short");
const cliTabs = [...document.querySelectorAll("[data-cli]")];
const distroCards = [...document.querySelectorAll("[data-distro-card]")];
const copyCmdBtn = document.getElementById("copy-cmd-btn");
const copyShaBtn = document.getElementById("copy-sha-btn");

function selectDistro(distro) {
  if (!installPresets[distro]) return;
  activeDistro = distro;
  const preset = installPresets[distro];
  const dict = t();
  if (cliCode) cliCode.textContent = preset.cmd;
  if (cliNote) cliNote.innerHTML = dict.cliNotes[distro];
  if (cliShaShort) cliShaShort.textContent = preset.shaShort;
  cliTabs.forEach((tab) => tab.setAttribute("aria-selected", String(tab.dataset.cli === distro)));
  distroCards.forEach((c) => c.classList.toggle("is-selected", c.dataset.distroCard === distro));
}
cliTabs.forEach((tab) => tab.addEventListener("click", () => selectDistro(tab.dataset.cli)));
distroCards.forEach((card) => card.addEventListener("mouseenter", () => selectDistro(card.dataset.distroCard)));
document.querySelectorAll("[data-select-distro]").forEach((link) => {
  link.addEventListener("click", () => selectDistro(link.dataset.selectDistro));
});

async function copyTextWithFeedback(text, button, labelKey) {
  const dict = t();
  try {
    if (navigator.clipboard?.writeText) {
      await navigator.clipboard.writeText(text);
    } else {
      const area = document.createElement("textarea");
      area.value = text;
      area.style.position = "fixed";
      area.style.opacity = "0";
      document.body.appendChild(area);
      area.select();
      document.execCommand("copy");
      area.remove();
    }
    button.textContent = dict.copied;
    button.classList.add("is-copied");
    window.setTimeout(() => {
      button.textContent = t()[labelKey];
      button.classList.remove("is-copied");
    }, 1500);
  } catch {
    button.textContent = dict.copyFallback;
    window.setTimeout(() => {
      button.textContent = t()[labelKey];
    }, 1500);
  }
}
copyCmdBtn?.addEventListener("click", () => copyTextWithFeedback(installPresets[activeDistro].cmd, copyCmdBtn, "copyCmd"));
copyShaBtn?.addEventListener("click", () => copyTextWithFeedback(installPresets[activeDistro].shaFull, copyShaBtn, "copySha"));

/* 9b. 4-Language Switcher (中文 / 可爱版 / English / awww～) */
const siteLangSelect = document.getElementById("site-lang-select");

function applyLanguage(lang, persist = true) {
  if (!I18N[lang]) lang = "zh";
  activeLang = lang;
  const dict = t();
  page.lang = dict.htmlLang;
  page.dataset.lang = lang;
  document.title = dict.pageTitle;
  if (siteLangSelect && siteLangSelect.value !== lang) {
    siteLangSelect.value = lang;
  }
  document.querySelectorAll("[data-i18n]").forEach((el) => {
    const key = el.dataset.i18n;
    if (key && dict[key] !== undefined) el.textContent = dict[key];
  });
  syncThemeToggleLabel();
  syncWorkspaceUI();
  syncArchNote();
  syncToneDemo(false);
  selectDistro(activeDistro);
  if (persist) {
    try {
      window.localStorage.setItem("owode_lang", lang);
    } catch {}
  }
  window.requestAnimationFrame(() => {
    archSettledState = -1;
    measureLayout();
    scheduleFrame();
  });
}

siteLangSelect?.addEventListener("change", () => {
  applyLanguage(siteLangSelect.value, true);
});

(function initLanguage() {
  const params = new URLSearchParams(window.location.search);
  const urlLang = params.get("lang");
  let saved = null;
  try {
    saved = window.localStorage.getItem("owode_lang");
  } catch {}
  const initial = I18N[urlLang] ? urlLang : I18N[saved] ? saved : "zh";
  applyLanguage(initial, false);
})();

/* 10. Intro, Hero fly-in, Monitor scroll morph & sticky scenes, Architecture transition */
function showCards() {
  page.classList.add("cards-shown");
  window.clearTimeout(cardTimer);
  settleTimer = window.setTimeout(() => page.classList.add("cards-settled"), 1150);
}

function finishIntro() {
  intro?.remove();
  intro = null;
  window.clearTimeout(splashTimer);
}

function showIntro() {
  const template = document.getElementById("intro-art");
  if (!template) return;
  intro = template.content.firstElementChild.cloneNode(true);
  document.body.prepend(intro);
  intro.addEventListener("animationend", (event) => {
    if (event.target === intro && event.animationName === "intro-exit") finishIntro();
  });
  splashTimer = window.setTimeout(finishIntro, 580);
}

/* Cached layout metrics — refreshed ONLY on init & resize so scroll loop does ZERO forced reflows */
const metrics = {
  maxScroll: 1,
  viewW: 1440,
  viewH: 900,
  featuresTop: 0,
  featuresH: 0,
  detailsTop: 0,
  archTop: 0,
  archH: 0,
  targetLeft: 0,
  targetStickyTop: 0,
  targetW: 0,
  targetH: 0,
  expShiftX: 0,
  expShiftY: 0,
  expScale: 1
};

function measureLayout() {
  const sy = window.scrollY;
  metrics.viewW = document.documentElement.clientWidth;
  metrics.viewH = window.innerHeight;
  metrics.maxScroll = Math.max(1, document.documentElement.scrollHeight - metrics.viewH);

  if (monitorRunway) {
    const r = monitorRunway.getBoundingClientRect();
    metrics.featuresTop = r.top + sy;
    metrics.featuresH = r.height;
  }
  if (arch) {
    const ar = arch.getBoundingClientRect();
    metrics.archTop = ar.top + sy;
    metrics.archH = ar.height;
    metrics.detailsTop = metrics.archTop;

    const runway = arch.querySelector(".arch-runway");
    if (runway && target) {
      const rr = runway.getBoundingClientRect();
      const tr = target.getBoundingClientRect();
      metrics.targetLeft = tr.left;
      metrics.targetStickyTop = tr.top - rr.top;
      metrics.targetW = tr.width;
      metrics.targetH = tr.height;

      if (metrics.targetW > 0 && metrics.targetH > 0) {
        const topSafe = 74;
        const availH = Math.max(260, metrics.viewH - topSafe - 38);
        const expW = Math.min(metrics.viewW - 96, availH * 1.48, 1140);
        const expH = (expW * metrics.targetH) / metrics.targetW;
        const centeredY = topSafe + (availH - expH) * 0.5;
        metrics.expShiftX = (metrics.viewW - expW) * 0.5 - metrics.targetLeft;
        metrics.expShiftY = centeredY - metrics.targetStickyTop;
        metrics.expScale = expW / metrics.targetW;
      }
    }
  }
}

let lastNavActive = "";
let lastHasScrolled = false;
let archSettledState = -1; // -1 unknown, 0 expanded, 1 animating, 2 settled

function updateScrollVisuals() {
  pendingFrame = undefined;
  const sy = window.scrollY;
  const vh = metrics.viewH;

  /* 1. Progress bar & sticky header state (zero layout reads!) */
  const scrollRatio = clamp(sy / metrics.maxScroll);
  page.style.setProperty("--scroll-progress", scrollRatio.toFixed(4));
  const scrolled = sy > 12;
  if (scrolled !== lastHasScrolled) {
    lastHasScrolled = scrolled;
    page.classList.toggle("has-scrolled", scrolled);
    topBar?.classList.toggle("is-scrolled", scrolled);
  }

  /* 2. Active nav highlight using cached offsets */
  const probeY = sy + vh * 0.32;
  let activeId = "";
  if (metrics.detailsTop > 0 && metrics.detailsTop <= probeY) activeId = "details";
  else if (metrics.featuresTop > 0 && metrics.featuresTop <= probeY) activeId = "features";
  if (activeId !== lastNavActive) {
    lastNavActive = activeId;
    navLinks.forEach((link) => link.classList.toggle("is-active", link.dataset.nav === activeId));
  }

  if (!page.hasAttribute("data-scroll-effects") || mobileQuery.matches) return;

  /* 3. Semi-skeuomorphic Monitor entry morph & sticky 3-scene progression */
  if (monitorRunway && monitorRunway.hasAttribute("data-monitor-sticky") && metrics.featuresH > 0) {
    const rectTop = metrics.featuresTop - sy;
    const rectBottom = rectTop + metrics.featuresH;
    if (rectTop <= vh + 40 && rectBottom >= -40) {
      const stickTop = 58;
      const travel = Math.max(1, metrics.featuresH - (vh - stickTop));
      const entryProgress = easeOutCubic(clamp((vh - rectTop) / (vh * 0.72)));
      const scale = 1.045 - 0.045 * entryProgress;
      const monY = 22 * (1 - entryProgress);
      const standAlpha = smoothstep(clamp((entryProgress - 0.42) / 0.58));
      const standY = 12 * (1 - standAlpha);

      monitorRunway.style.setProperty("--mon-scale", scale.toFixed(4));
      monitorRunway.style.setProperty("--mon-y", `${monY.toFixed(1)}px`);
      monitorRunway.style.setProperty("--stand-alpha", standAlpha.toFixed(3));
      monitorRunway.style.setProperty("--stand-y", `${standY.toFixed(1)}px`);

      const runwayProgress = clamp((stickTop - rectTop) / travel);
      const targetSlide = runwayProgress < 0.34 ? 0 : runwayProgress < 0.68 ? 1 : 2;
      setMonitorSlide(targetSlide);

      /* Update depth parallax ONLY on the currently visible slide */
      const activeStage = parallaxStages[targetSlide];
      if (activeStage) {
        const localPhase = ((runwayProgress * 3) % 1) * 2 - 1;
        activeStage.style.setProperty("--parallax", clamp(localPhase * 0.5, -1, 1).toFixed(3));
      }
    }
  }

  /* 4. Sticky architecture shrink transition — pure GPU transform from cached sticky geometry */
  if (!arch || !arch.hasAttribute("data-shrink") || metrics.targetW <= 0) return;
  const archRectTop = metrics.archTop - sy;
  const archRectBottom = archRectTop + metrics.archH;
  const runwayLength = Math.max(1, metrics.archH - vh);

  if (archRectTop >= 0) {
    /* Waiting to stick: hold smoothly in centered expanded position inside .arch-runway (NO jumping!) */
    if (archSettledState !== 0) {
      archSettledState = 0;
      arch.style.setProperty("--shift-x", `${metrics.expShiftX.toFixed(1)}px`);
      arch.style.setProperty("--shift-y", `${metrics.expShiftY.toFixed(1)}px`);
      arch.style.setProperty("--desktop-scale", metrics.expScale.toFixed(4));
      arch.style.setProperty("--arch-copy", "0");
      arch.style.setProperty("--arch-y", "22px");
      arch.style.setProperty("--arch-stack", "0");
      arch.style.setProperty("--arch-stack-y", "14px");
    }
    return;
  }

  if (archRectBottom < -40) {
    if (archSettledState !== 2) {
      archSettledState = 2;
      arch.style.setProperty("--shift-x", "0px");
      arch.style.setProperty("--shift-y", "0px");
      arch.style.setProperty("--desktop-scale", "1");
      arch.style.setProperty("--arch-copy", "1");
      arch.style.setProperty("--arch-y", "0px");
      arch.style.setProperty("--arch-stack", "1");
      arch.style.setProperty("--arch-stack-y", "0px");
    }
    return;
  }

  archSettledState = 1;
  const progress = clamp(-archRectTop / runwayLength);
  const shrink = 1 - easeOutCubic(clamp(progress / 0.62));
  const shiftX = metrics.expShiftX * shrink;
  const shiftY = metrics.expShiftY * shrink;
  const scale = 1 + (metrics.expScale - 1) * shrink;

  const copy = smoothstep(clamp((progress - 0.45) / 0.35));
  const stack = smoothstep(clamp((progress - 0.56) / 0.32));

  arch.style.setProperty("--shift-x", `${shiftX.toFixed(1)}px`);
  arch.style.setProperty("--shift-y", `${shiftY.toFixed(1)}px`);
  arch.style.setProperty("--desktop-scale", scale.toFixed(4));
  arch.style.setProperty("--arch-copy", copy.toFixed(3));
  arch.style.setProperty("--arch-y", `${(22 * (1 - copy)).toFixed(1)}px`);
  arch.style.setProperty("--arch-stack", stack.toFixed(3));
  arch.style.setProperty("--arch-stack-y", `${(14 * (1 - stack)).toFixed(1)}px`);
}

function scheduleFrame() {
  if (pendingFrame === undefined) pendingFrame = requestAnimationFrame(updateScrollVisuals);
}

function onScroll() {
  if (scrollY > 10) showCards();
  scheduleFrame();
}

function syncStickyModes() {
  if (motionPreference.matches) {
    arch?.removeAttribute("data-shrink");
    monitorRunway?.removeAttribute("data-monitor-sticky");
    return;
  }
  if (mobileQuery.matches) {
    arch?.removeAttribute("data-shrink");
    monitorRunway?.removeAttribute("data-monitor-sticky");
  } else {
    arch?.setAttribute("data-shrink", "");
    monitorRunway?.setAttribute("data-monitor-sticky", "");
  }
}

function configureMotion() {
  if (motionPreference.matches) {
    loadHandled = true;
    page.removeAttribute("data-scroll-effects");
    syncStickyModes();
    revealObserver?.disconnect();
    finishIntro();
    window.clearTimeout(titleTimer);
    window.clearTimeout(cardTimer);
    window.clearTimeout(settleTimer);
    monitorRunway?.classList.add("in-view");
    return;
  }

  page.setAttribute("data-scroll-effects", "");
  syncStickyModes();

  if (!loadHandled && !location.hash && scrollY < 16) {
    showIntro();
    /* Title reveals first; scattered pieces fly in on first scroll or after 1.25s */
    titleTimer = window.setTimeout(() => page.classList.add("title-shown"), 460);
    cardTimer = window.setTimeout(showCards, 1250);
  } else {
    page.classList.add("title-shown");
    showCards();
    page.classList.add("cards-settled");
  }
  loadHandled = true;

  revealObserver?.disconnect();
  if ("IntersectionObserver" in window) {
    revealObserver = new IntersectionObserver(
      (entries) => {
        for (const { isIntersecting, target: section } of entries) {
          if (!isIntersecting) continue;
          section.classList.add("in-view");
          revealObserver.unobserve(section);
        }
      },
      { rootMargin: "0px 0px -8% 0px", threshold: 0.06 }
    );
    reveals.forEach((section) => revealObserver.observe(section));
  } else {
    reveals.forEach((section) => section.classList.add("in-view"));
  }
  measureLayout();
  scheduleFrame();
}

window.addEventListener("scroll", onScroll, { passive: true });
window.addEventListener("resize", () => {
  syncStickyModes();
  archSettledState = -1;
  measureLayout();
  scheduleFrame();
}, { passive: true });
window.addEventListener("load", () => {
  archSettledState = -1;
  measureLayout();
  scheduleFrame();
}, { once: true });
motionPreference.addEventListener("change", configureMotion);
configureMotion();
