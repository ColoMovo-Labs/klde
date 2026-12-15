// SPDX-License-Identifier: GPL-3.0-or-later
#include <QApplication>
#include <QCheckBox>
#include <QComboBox>
#include <QCommandLineParser>
#include <QCoreApplication>
#include <QDebug>
#include <QDir>
#include <memory>
#include <QFileInfo>
#include <QFrame>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QImage>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QMainWindow>
#include <QMenu>
#include <QPainter>
#include <QPainterPath>
#include <QProgressBar>
#include <QPushButton>
#include <QQmlComponent>
#include <QQmlEngine>
#include <QQuickItem>
#include <QQuickRenderControl>
#include <QQuickStyle>
#include <QQuickWindow>
#include <QRadioButton>
#include <QSlider>
#include <QSplitter>
#include <QStatusBar>
#include <QStyle>
#include <QStyleFactory>
#include <QTabWidget>
#include <QToolBar>
#include <QToolButton>
#include <QTreeWidget>
#include <QVBoxLayout>

namespace {

QPalette makeOwoMonetPalette(bool dark) {
    QPalette pal;
    if (dark) {
        const QColor win(20, 27, 36);
        const QColor base(15, 21, 29);
        const QColor btn(28, 37, 49);
        const QColor txt(240, 244, 249);
        const QColor sec(154, 168, 184);
        const QColor acc(129, 189, 218);
        const QColor onAcc(10, 32, 44);
        pal.setColor(QPalette::Window, win);
        pal.setColor(QPalette::Base, base);
        pal.setColor(QPalette::AlternateBase, QColor(20, 27, 36));
        pal.setColor(QPalette::Button, btn);
        pal.setColor(QPalette::WindowText, txt);
        pal.setColor(QPalette::Text, txt);
        pal.setColor(QPalette::ButtonText, txt);
        pal.setColor(QPalette::PlaceholderText, sec);
        pal.setColor(QPalette::Highlight, acc);
        pal.setColor(QPalette::HighlightedText, onAcc);
    } else {
        // Warm Porcelain + Terracotta Lantern 2027 / YunShuang Monet Light
        const QColor win(247, 243, 240);
        const QColor base(253, 251, 249);
        const QColor btn(241, 234, 230);
        const QColor txt(36, 28, 26);
        const QColor sec(122, 106, 102);
        const QColor acc(188, 86, 52);
        const QColor onAcc(255, 250, 248);
        pal.setColor(QPalette::Window, win);
        pal.setColor(QPalette::Base, base);
        pal.setColor(QPalette::AlternateBase, QColor(249, 245, 242));
        pal.setColor(QPalette::Button, btn);
        pal.setColor(QPalette::WindowText, txt);
        pal.setColor(QPalette::Text, txt);
        pal.setColor(QPalette::ButtonText, txt);
        pal.setColor(QPalette::PlaceholderText, sec);
        pal.setColor(QPalette::Highlight, acc);
        pal.setColor(QPalette::HighlightedText, onAcc);
    }
    return pal;
}

QMainWindow *buildDolphinShowcaseWindow(const QPalette &pal) {
    auto *win = new QMainWindow();
    win->setPalette(pal);
    win->setWindowTitle(QStringLiteral("Dolphin — 云霜主目录"));
    win->resize(1060, 940);

    auto *tb = new QToolBar(win);
    tb->setMovable(false);
    tb->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);
    auto *backBtn = new QToolButton(tb);
    backBtn->setText(QStringLiteral("‹"));
    tb->addWidget(backBtn);
    auto *fwdBtn = new QToolButton(tb);
    fwdBtn->setText(QStringLiteral("›"));
    tb->addWidget(fwdBtn);
    tb->addSeparator();

    auto *iconViewBtn = new QToolButton(tb);
    iconViewBtn->setText(QStringLiteral("图标视图"));
    iconViewBtn->setCheckable(true);
    tb->addWidget(iconViewBtn);

    auto *detailViewBtn = new QToolButton(tb);
    detailViewBtn->setText(QStringLiteral("详细列表"));
    detailViewBtn->setCheckable(true);
    detailViewBtn->setChecked(true);
    tb->addWidget(detailViewBtn);

    auto *splitBtn = new QToolButton(tb);
    splitBtn->setText(QStringLiteral("双栏拆分"));
    splitBtn->setCheckable(true);
    tb->addWidget(splitBtn);

    auto *spacer = new QWidget(tb);
    spacer->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);
    tb->addWidget(spacer);

    auto *pathBar = new QLineEdit(tb);
    pathBar->setText(QStringLiteral("/home/colomovo/Documents/YunShuang"));
    pathBar->setMinimumWidth(330);
    tb->addWidget(pathBar);

    auto *menuBtn = new QToolButton(tb);
    menuBtn->setText(QStringLiteral("☰ 菜单"));
    tb->addWidget(menuBtn);
    win->addToolBar(Qt::TopToolBarArea, tb);

    auto *central = new QWidget(win);
    auto *rootLay = new QVBoxLayout(central);
    rootLay->setContentsMargins(14, 10, 14, 10);
    rootLay->setSpacing(10);

    auto *tabs = new QTabWidget(central);
    auto *tabPage1 = new QWidget(tabs);
    auto *tabLay1 = new QHBoxLayout(tabPage1);
    tabLay1->setContentsMargins(8, 8, 8, 8);
    tabLay1->setSpacing(12);

    auto *places = new QListWidget(tabPage1);
    places->setObjectName(QStringLiteral("placesSidebar"));
    places->setFixedWidth(210);
    for (const QString &item : {
             QStringLiteral("  主目录 (Home)"),
             QStringLiteral("  桌面 (Desktop)"),
             QStringLiteral("  文稿 · YunShuang"),
             QStringLiteral("  下载 (Downloads)"),
             QStringLiteral("  图片与壁纸"),
             QStringLiteral("  音乐 · His Mountain"),
             QStringLiteral("  最近访问"),
             QStringLiteral("  回收站"),
         }) {
        places->addItem(item);
    }
    places->setCurrentRow(2);
    tabLay1->addWidget(places);

    auto *rightCol = new QVBoxLayout();
    rightCol->setSpacing(10);

    auto *tree = new QTreeWidget(tabPage1);
    tree->setColumnCount(3);
    tree->setHeaderLabels({QStringLiteral("名称"), QStringLiteral("大小 / 状态"),
                           QStringLiteral("修改时间")});
    tree->setAlternatingRowColors(true);
    tree->setRootIsDecorated(false);
    tree->header()->setStretchLastSection(true);
    tree->header()->resizeSection(0, 380);
    tree->header()->resizeSection(1, 180);

    const QList<QStringList> rows = {
        {QStringLiteral("📁  01-宣传片-HisMountain"), QStringLiteral("4 项 · 1080p60"),
         QStringLiteral("今天 14:20")},
        {QStringLiteral("📁  02-展示网页"), QStringLiteral("四语完整归档"),
         QStringLiteral("今天 14:45")},
        {QStringLiteral("📁  06-热修与2027扩展包"), QStringLiteral("Debian 13 + Fedora 45"),
         QStringLiteral("今天 16:15")},
        {QStringLiteral("📁  07-DeepSeek-Harness-扩展开发套件"), QStringLiteral("Cordis + SKILL.md"),
         QStringLiteral("今天 15:40")},
        {QStringLiteral("📦  owode-kde-integration_1.0.0-1_amd64.deb"),
         QStringLiteral("KStyle + Kirigami 引擎"), QStringLiteral("刚刚")},
        {QStringLiteral("🎨  owode-theme-newyear-2027_1.1.0-1_all.deb"),
         QStringLiteral("3.4 MiB · 3D 小月灯笼"), QStringLiteral("今天 16:13")},
        {QStringLiteral("💬  owode-lang-zh-msft_1.1.0-1_all.deb"),
         QStringLiteral("8.3 KiB · 坐和放宽"), QStringLiteral("今天 16:13")},
        {QStringLiteral("📄  README.md"), QStringLiteral("14.2 KiB · Markdown"),
         QStringLiteral("今天 15:10")},
    };
    for (const auto &r : rows) {
        tree->addTopLevelItem(new QTreeWidgetItem(r));
    }
    tree->setCurrentItem(tree->topLevelItem(4));
    rightCol->addWidget(tree, 1);

    auto *inspectorBox = new QGroupBox(QStringLiteral("KDE KStyle 控件质感实时预览 (QWidget)"), tabPage1);
    auto *inspLay = new QHBoxLayout(inspectorBox);
    inspLay->setContentsMargins(14, 18, 14, 14);
    inspLay->setSpacing(12);

    auto *chk = new QCheckBox(QStringLiteral("KWin 侧边栏毛玻璃"), inspectorBox);
    chk->setChecked(true);
    inspLay->addWidget(chk);

    auto *rad = new QRadioButton(QStringLiteral("Monet 动态取色"), inspectorBox);
    rad->setChecked(true);
    inspLay->addWidget(rad);

    auto *combo = new QComboBox(inspectorBox);
    combo->addItems({QStringLiteral("云霜圆角胶囊 (owode)"), QStringLiteral("紧凑密度")});
    inspLay->addWidget(combo);

    auto *slider = new QSlider(Qt::Horizontal, inspectorBox);
    slider->setRange(0, 100);
    slider->setValue(74);
    slider->setFixedWidth(120);
    inspLay->addWidget(slider);

    auto *primaryBtn = new QPushButton(QStringLiteral("一键应用"), inspectorBox);
    primaryBtn->setDefault(true);
    inspLay->addWidget(primaryBtn);

    rightCol->addWidget(inspectorBox);
    tabLay1->addLayout(rightCol, 1);

    tabs->addTab(tabPage1, QStringLiteral("  YunShuang 发布目录  "));
    tabs->addTab(new QWidget(tabs), QStringLiteral("  2027 新年微缩主题  "));
    tabs->addTab(new QWidget(tabs), QStringLiteral("  KDE 套件配置预设  "));
    rootLay->addWidget(tabs, 1);

    auto *bottomRow = new QHBoxLayout();
    auto *statusLbl = new QLabel(QStringLiteral("已选中 1 项 · 剩余空间 312.4 GiB"), central);
    bottomRow->addWidget(statusLbl);
    bottomRow->addStretch();
    auto *diskBar = new QProgressBar(central);
    diskBar->setRange(0, 100);
    diskBar->setValue(62);
    diskBar->setFixedWidth(180);
    bottomRow->addWidget(diskBar);
    rootLay->addLayout(bottomRow);

    win->setCentralWidget(central);
    return win;
}

bool verifyAndRenderQqc2Card(const QString &qmlImportDir, const QPalette &pal, QImage *outImage) {
    QQuickStyle::setStyle(QStringLiteral("OwoDesktop"));
    QQuickStyle::setFallbackStyle(QStringLiteral("Basic"));

    QQmlEngine engine;
    engine.addImportPath(qmlImportDir);

    QStringList warnings;
    QObject::connect(&engine, &QQmlEngine::warnings,
                     [&warnings](const QList<QQmlError> &errs) {
                         for (const QQmlError &e : errs)
                             warnings.append(e.toString());
                     });

    const QByteArray qmlSrc = R"QML(
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Pane {
    id: root
    width: 740
    height: 460
    padding: 20

    ColumnLayout {
        anchors.fill: parent
        spacing: 14

        ToolBar {
            Layout.fillWidth: true
            RowLayout {
                anchors.fill: parent
                anchors.leftMargin: 10
                anchors.rightMargin: 10
                spacing: 8
                Label {
                    text: "Kirigami / QtQuick Controls 2 · OwoDesktop 原生样式"
                    font.pixelSize: 15
                    font.bold: true
                }
                Item { Layout.fillWidth: true }
                ToolButton { text: "概览"; checked: true }
                ToolButton { text: "音效" }
            }
        }

        TabBar {
            Layout.fillWidth: true
            TabButton { text: "Elisa 音乐 / Kalk 套件" }
            TabButton { text: "圆角胶囊开关" }
            TabButton { text: "Monet 调色盘" }
        }

        Frame {
            Layout.fillWidth: true
            Layout.fillHeight: true
            ColumnLayout {
                anchors.fill: parent
                spacing: 12

                RowLayout {
                    Layout.fillWidth: true
                    spacing: 14
                    Switch { text: "自动跟随云霜壁纸色"; checked: true }
                    Switch { text: "深色模糊高对比字色"; checked: true }
                    CheckBox { text: "隐藏冗余菜单栏"; checked: true }
                }

                RowLayout {
                    Layout.fillWidth: true
                    spacing: 12
                    TextField {
                        Layout.fillWidth: true
                        placeholderText: "在 Kirigami 应用中搜索歌曲、文档或计算公式…"
                        text: "His Mountain — owoDE YunShuang"
                    }
                    ComboBox {
                        model: ["OwoDesktop 默认", "灵动弹性过渡"]
                    }
                }

                RowLayout {
                    Layout.fillWidth: true
                    spacing: 14
                    Slider { Layout.fillWidth: true; value: 0.72 }
                    ProgressBar { Layout.preferredWidth: 160; value: 0.68 }
                }

                RowLayout {
                    Layout.fillWidth: true
                    spacing: 10
                    ItemDelegate {
                        Layout.fillWidth: true
                        text: "选中列表胶囊 · 左侧带云霜强调色竖条"
                        highlighted: true
                    }
                    Button { text: "次要操作" }
                    Button { text: "立即启用"; highlighted: true }
                }
            }
        }
    }
}
)QML";

    QQmlComponent comp(&engine);
    comp.setData(qmlSrc, QUrl(QStringLiteral("qrc:/showcase.qml")));
    if (comp.isError()) {
        for (const auto &e : comp.errors())
            qCritical() << "QQC2 Error:" << e.toString();
        return false;
    }

    QGuiApplication::setPalette(pal);
    QQuickWindow win;
    win.setColor(pal.color(QPalette::Window));
    win.resize(740, 460);

    std::unique_ptr<QObject> obj(comp.create());
    auto *rootItem = qobject_cast<QQuickItem *>(obj.get());
    if (!rootItem || !warnings.isEmpty()) {
        for (const auto &w : warnings)
            qCritical() << "QQC2 Warning:" << w;
        return false;
    }
    rootItem->setParentItem(win.contentItem());
    win.show();
    QCoreApplication::processEvents();

    if (outImage) {
        *outImage = win.grabWindow();
    }
    return warnings.isEmpty();
}

void paintKonsoleFrostedCard(QPainter *p, const QRect &rect, const QPalette &pal, bool dark) {
    p->save();
    p->setRenderHint(QPainter::Antialiasing, true);

    const QColor cardBg = dark ? QColor(18, 24, 34, 232) : QColor(24, 31, 42, 236);
    const QColor acc = pal.color(QPalette::Highlight);

    p->setBrush(cardBg);
    p->setPen(QPen(QColor(255, 255, 255, 34), 1.2));
    p->drawRoundedRect(rect, 18, 18);

    // Header pill tab bar
    const QRect header(rect.left() + 14, rect.top() + 12, rect.width() - 28, 36);
    p->setBrush(QColor(255, 255, 255, 18));
    p->setPen(Qt::NoPen);
    p->drawRoundedRect(header, 11, 11);

    const QRect activeTab(header.left() + 4, header.top() + 4, 210, 28);
    p->setBrush(QColor(255, 255, 255, 28));
    p->drawRoundedRect(activeTab, 8, 8);
    p->setBrush(acc);
    p->drawRoundedRect(QRectF(activeTab.center().x() - 14, activeTab.bottom() - 3, 28, 2.6), 1.3,
                       1.3);

    QFont uiFont = p->font();
    uiFont.setPixelSize(13);
    uiFont.setBold(true);
    p->setFont(uiFont);
    p->setPen(QColor(245, 248, 252));
    p->drawText(activeTab, Qt::AlignCenter, QStringLiteral("konsole · owoDE 云霜毛玻璃"));

    uiFont.setBold(false);
    p->setFont(uiFont);
    p->setPen(QColor(186, 198, 214));
    p->drawText(QRect(activeTab.right() + 14, header.top() + 4, 180, 28),
                Qt::AlignVCenter | Qt::AlignLeft, QStringLiteral("+  zsh · ~/YunShuang"));

    // Window buttons (Aurorae pill circles)
    const int bx = header.right() - 84;
    for (int i = 0; i < 3; ++i) {
        p->setBrush(i == 2 ? QColor(217, 83, 79, 210) : QColor(255, 255, 255, 28));
        p->drawEllipse(QRect(bx + i * 26, header.top() + 8, 20, 20));
    }

    // Terminal text
    QFont mono(QStringLiteral("Monospace"));
    mono.setPixelSize(13);
    p->setFont(mono);

    int y = header.bottom() + 28;
    const int x = rect.left() + 22;
    const auto line = [&](const QColor &c, const QString &s) {
        p->setPen(c);
        p->drawText(x, y, s);
        y += 23;
    };
    line(QColor(129, 189, 218),
         QStringLiteral("colomovo@owode ~/YunShuang $ sudo apt install ./owode-kde-integration_1.0.0-1_amd64.deb"));
    line(QColor(152, 228, 186),
         QStringLiteral("✔ 已启用 OwoStyle (KStyle QWidget) + OwoDesktop (Kirigami QQC2) + Aurorae 圆角顶栏"));
    line(QColor(232, 238, 246),
         QStringLiteral("  • Dolphin / Kate / Ark / Okular   -> 自动隐藏传统菜单栏 + 圆角胶囊侧边栏 + KWin 毛玻璃"));
    line(QColor(232, 238, 246),
         QStringLiteral("  • Konsole (owoDE.profile)         -> 84% 烟熏毛玻璃背景 + 12px 呼吸边距 + 云霜配色"));
    line(QColor(232, 238, 246),
         QStringLiteral("  • Elisa / Kalk / Kirigami 套件    -> 实时同步 kdeglobals Monet 动态取色与胶囊开关"));
    line(QColor(252, 216, 144),
         QStringLiteral("colomovo@owode ~/YunShuang $ echo \"零源码侵入，KDE 全家桶秒变原生云霜风格 ✨\""));
    line(QColor(245, 248, 252),
         QStringLiteral("零源码侵入，KDE 全家桶秒变原生云霜风格 ✨"));
    p->restore();
}

} // namespace

int main(int argc, char *argv[]) {
    const QString binDir = QFileInfo(QString::fromLocal8Bit(argv[0])).absolutePath();
    const QString buildRoot = QDir(binDir).filePath(QStringLiteral(".."));
    QCoreApplication::addLibraryPath(QDir(buildRoot).filePath(QStringLiteral("plugins")));

    QApplication app(argc, argv);
    QCommandLineParser parser;
    parser.addHelpOption();
    QCommandLineOption selfTestOpt(QStringLiteral("self-test"),
                                   QStringLiteral("Run automated KStyle + QQC2 style checks"));
    QCommandLineOption darkOpt(QStringLiteral("dark"),
                               QStringLiteral("Render with dark YunShuang Monet palette"));
    QCommandLineOption captureOpt(QStringLiteral("capture"),
                                  QStringLiteral("Save 1920x1080 KDE suite showcase PNG"),
                                  QStringLiteral("path"));
    parser.addOptions({selfTestOpt, darkOpt, captureOpt});
    parser.process(app);

    const QStringList keys = QStyleFactory::keys();
    if (!keys.contains(QStringLiteral("owode"), Qt::CaseInsensitive)) {
        qCritical() << "Failed to discover 'owode' QStylePlugin! Available:" << keys;
        return 1;
    }

    QStyle *owo = QStyleFactory::create(QStringLiteral("owode"));
    if (!owo) {
        qCritical() << "Failed to instantiate 'owode' style!";
        return 1;
    }
    app.setStyle(owo);

    const bool dark = parser.isSet(darkOpt);
    const QPalette pal = makeOwoMonetPalette(dark);
    app.setPalette(pal);

    std::unique_ptr<QMainWindow> dolphin(buildDolphinShowcaseWindow(pal));
    // Exercise QMenu rendering too
    QMenu popupMenu;
    popupMenu.setPalette(pal);
    popupMenu.addAction(QStringLiteral("在云霜终端中打开\tF4"));
    popupMenu.addAction(QStringLiteral("复制到桌面文件抽屉\tCtrl+C"));
    popupMenu.addSeparator();
    QAction *chkAct = popupMenu.addAction(QStringLiteral("显示隐藏文件\tCtrl+H"));
    chkAct->setCheckable(true);
    chkAct->setChecked(true);
    popupMenu.ensurePolished();
    QPixmap menuPix(260, 148);
    menuPix.fill(Qt::transparent);
    popupMenu.resize(260, 148);
    popupMenu.render(&menuPix);

    QImage qqc2Img;
    const QString qmlDir = QDir(buildRoot).filePath(QStringLiteral("qml"));
    if (!verifyAndRenderQqc2Card(qmlDir, pal, parser.isSet(captureOpt) ? &qqc2Img : nullptr)) {
        qCritical() << "OwoDesktop QQC2 style verification failed!";
        return 1;
    }

    dolphin->show();
    QCoreApplication::processEvents();
    const QPixmap dolphinPix = dolphin->grab();

    if (dolphinPix.isNull() || dolphinPix.width() < 800) {
        qCritical() << "Failed to grab QWidget showcase window!";
        return 1;
    }

    if (parser.isSet(captureOpt)) {
        QImage canvas(1920, 1080, QImage::Format_ARGB32_Premultiplied);
        QPainter p(&canvas);
        p.setRenderHint(QPainter::Antialiasing, true);
        p.setRenderHint(QPainter::SmoothPixmapTransform, true);

        // Backdrop gradient matching YunShuang / 2027 3D diorama mood
        QLinearGradient bg(0, 0, 1920, 1080);
        if (dark) {
            bg.setColorAt(0.0, QColor(14, 21, 32));
            bg.setColorAt(1.0, QColor(24, 34, 49));
        } else {
            bg.setColorAt(0.0, QColor(244, 236, 230));
            bg.setColorAt(1.0, QColor(233, 221, 213));
        }
        p.fillRect(canvas.rect(), bg);

        // Title banner
        QFont titleFont = app.font();
        titleFont.setPixelSize(22);
        titleFont.setBold(true);
        p.setFont(titleFont);
        p.setPen(pal.color(QPalette::WindowText));
        p.drawText(QRect(44, 24, 1832, 34), Qt::AlignVCenter | Qt::AlignLeft,
                   dark ? QStringLiteral("owoDE × KDE 应用套件原生主题引擎 (owode-kde-integration · 云霜深色模式)")
                        : QStringLiteral("owoDE × KDE 应用套件原生主题引擎 (owode-kde-integration · 2027 暖瓷浅色模式)"));

        // Rounded Dolphin window card on left
        const QRect leftCard(44, 76, 1060, 960);
        QPainterPath clipLeft;
        clipLeft.addRoundedRect(leftCard, 18, 18);
        p.save();
        p.setClipPath(clipLeft);
        p.drawPixmap(leftCard.topLeft(), dolphinPix.scaled(leftCard.size(), Qt::IgnoreAspectRatio,
                                                           Qt::SmoothTransformation));
        p.restore();
        p.setPen(QPen(QColor(dark ? 255 : 40, dark ? 255 : 30, dark ? 255 : 30, 32), 1.2));
        p.setBrush(Qt::NoBrush);
        p.drawRoundedRect(leftCard, 18, 18);

        // Overlay floating context menu preview on Dolphin
        p.drawPixmap(leftCard.right() - 290, leftCard.top() + 260, menuPix);

        // Top-right: Konsole frosted glass preview
        paintKonsoleFrostedCard(&p, QRect(1132, 76, 744, 468), pal, dark);

        // Bottom-right: Kirigami / QQC2 OwoDesktop live grab
        const QRect rightBottom(1132, 568, 744, 468);
        QPainterPath clipRight;
        clipRight.addRoundedRect(rightBottom, 18, 18);
        p.save();
        p.setClipPath(clipRight);
        p.drawImage(rightBottom, qqc2Img);
        p.restore();
        p.setPen(QPen(QColor(dark ? 255 : 40, dark ? 255 : 30, dark ? 255 : 30, 32), 1.2));
        p.drawRoundedRect(rightBottom, 18, 18);
        p.end();

        const QString outPath = parser.value(captureOpt);
        QDir().mkpath(QFileInfo(outPath).absolutePath());
        if (!canvas.save(outPath)) {
            qCritical() << "Failed to save showcase PNG to" << outPath;
            return 1;
        }
    }

    return 0;
}
