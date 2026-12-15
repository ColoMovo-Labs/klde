cmake_minimum_required(VERSION 3.25)
project(owode-kde-integration VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_AUTOMOC ON)

find_package(Qt6 6.8 REQUIRED COMPONENTS Core Gui Widgets Qml Quick QuickControls2)
qt_standard_project_setup(REQUIRES 6.8)
include(GNUInstallDirs)
include(CTest)

find_package(KF6WindowSystem 6.0 CONFIG QUIET)

# Query distro-exact Qt6 plugin and QML directories (Debian 13 vs Fedora 45)
find_program(OWODE_QTPATHS NAMES qtpaths6 qtpaths qmake6)
if(OWODE_QTPATHS)
    execute_process(COMMAND "${OWODE_QTPATHS}" --query QT_INSTALL_PLUGINS
                    OUTPUT_VARIABLE _qt_plugins_raw OUTPUT_STRIP_TRAILING_WHITESPACE
                    ERROR_QUIET)
    execute_process(COMMAND "${OWODE_QTPATHS}" --query QT_INSTALL_QML
                    OUTPUT_VARIABLE _qt_qml_raw OUTPUT_STRIP_TRAILING_WHITESPACE
                    ERROR_QUIET)
    if(NOT _qt_plugins_raw)
        execute_process(COMMAND "${OWODE_QTPATHS}" -query QT_INSTALL_PLUGINS
                        OUTPUT_VARIABLE _qt_plugins_raw OUTPUT_STRIP_TRAILING_WHITESPACE)
        execute_process(COMMAND "${OWODE_QTPATHS}" -query QT_INSTALL_QML
                        OUTPUT_VARIABLE _qt_qml_raw OUTPUT_STRIP_TRAILING_WHITESPACE)
    endif()
endif()

if(_qt_plugins_raw MATCHES "^/usr/(.+)$")
    set(OWODE_QT_PLUGINS_DIR "${CMAKE_MATCH_1}")
else()
    set(OWODE_QT_PLUGINS_DIR "${CMAKE_INSTALL_LIBDIR}/qt6/plugins")
endif()

if(_qt_qml_raw MATCHES "^/usr/(.+)$")
    set(OWODE_QT_QML_DIR "${CMAKE_MATCH_1}")
else()
    set(OWODE_QT_QML_DIR "${CMAKE_INSTALL_LIBDIR}/qt6/qml")
endif()

message(STATUS "owode-kde-integration Qt6 plugins dir: /usr/${OWODE_QT_PLUGINS_DIR}")
message(STATUS "owode-kde-integration Qt6 QML dir:     /usr/${OWODE_QT_QML_DIR}")

# 1. Qt 6 QStylePlugin (widgetStyle=owode) for Dolphin / Konsole / Kate / Ark / Okular / Gwenview
add_library(owode_kstyle MODULE
    style/OwoStyle.h
    style/OwoStyle.cpp
    style/OwoStylePlugin.cpp
)
target_link_libraries(owode_kstyle PRIVATE Qt6::Core Qt6::Gui Qt6::Widgets)
if(TARGET KF6::WindowSystem)
    target_link_libraries(owode_kstyle PRIVATE KF6::WindowSystem)
    target_compile_definitions(owode_kstyle PRIVATE OWODE_HAVE_KWINDOWSYSTEM=1)
endif()
target_compile_options(owode_kstyle PRIVATE -Wall -Wextra -Wpedantic)
set_target_properties(owode_kstyle PROPERTIES
    LIBRARY_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/plugins/styles"
)

install(TARGETS owode_kstyle
    LIBRARY DESTINATION "${OWODE_QT_PLUGINS_DIR}/styles"
)

# 2. Qt Quick Controls 2 Style (OwoDesktop) for Kirigami & Qt6 QML KDE apps
qt_add_qml_module(owode_qqc2_style
    URI OwoDesktop
    VERSION 1.0
    OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/qml/OwoDesktop"
    IMPORTS QtQuick.Controls.Basic
    QML_FILES
        qqc2/Button.qml
        qqc2/ToolButton.qml
        qqc2/Switch.qml
        qqc2/CheckBox.qml
        qqc2/RadioButton.qml
        qqc2/Slider.qml
        qqc2/ProgressBar.qml
        qqc2/TextField.qml
        qqc2/ComboBox.qml
        qqc2/ItemDelegate.qml
        qqc2/TabBar.qml
        qqc2/TabButton.qml
        qqc2/Menu.qml
        qqc2/MenuItem.qml
        qqc2/Pane.qml
        qqc2/Frame.qml
        qqc2/ToolBar.qml
        qqc2/ScrollBar.qml
)
target_link_libraries(owode_qqc2_style PRIVATE Qt6::Quick Qt6::QuickControls2)

install(TARGETS owode_qqc2_style owode_qqc2_styleplugin
    LIBRARY DESTINATION "${OWODE_QT_QML_DIR}/OwoDesktop"
    RUNTIME DESTINATION "${OWODE_QT_QML_DIR}/OwoDesktop"
)
install(DIRECTORY "${CMAKE_BINARY_DIR}/qml/OwoDesktop/"
    DESTINATION "${OWODE_QT_QML_DIR}/OwoDesktop"
    FILES_MATCHING
    PATTERN "qmldir"
    PATTERN "*.qmltypes"
    PATTERN "*.qml"
)

# 3. Color Schemes, Konsole Frosted Profile, Session-Isolated KDE Gear Presets, Aurorae & Icons
install(DIRECTORY configs/color-schemes/
    DESTINATION "${CMAKE_INSTALL_DATAROOTDIR}/color-schemes"
)
install(DIRECTORY configs/konsole/
    DESTINATION "${CMAKE_INSTALL_DATAROOTDIR}/konsole"
)
install(DIRECTORY configs/defaults/
    DESTINATION "${CMAKE_INSTALL_DATAROOTDIR}/owode/defaults"
)
install(DIRECTORY aurorae/owode-yunshuang
    DESTINATION "${CMAKE_INSTALL_DATAROOTDIR}/aurorae/themes"
)
install(DIRECTORY icons/owode-papirus icons/owode-papirus-dark
    DESTINATION "${CMAKE_INSTALL_DATAROOTDIR}/icons"
)
install(FILES "${CMAKE_CURRENT_SOURCE_DIR}/../../LICENSE"
    DESTINATION "${CMAKE_INSTALL_DATAROOTDIR}/doc/owode-kde-integration"
    RENAME copyright
)
install(FILES "${CMAKE_CURRENT_SOURCE_DIR}/../../LICENSE"
    DESTINATION "${CMAKE_INSTALL_DATAROOTDIR}/licenses/owode-kde-integration"
)

# 4. Automated Test & 1080p Visual Showcase Binary
if(BUILD_TESTING)
    add_executable(owode-kde-showcase tests/showcase_main.cpp)
    target_link_libraries(owode-kde-showcase PRIVATE
        Qt6::Core Qt6::Gui Qt6::Widgets Qt6::Qml Qt6::Quick Qt6::QuickControls2
    )
    add_dependencies(owode-kde-showcase owode_kstyle owode_qqc2_style owode_qqc2_styleplugin)
    target_compile_options(owode-kde-showcase PRIVATE -Wall -Wextra -Wpedantic)
    set_target_properties(owode-kde-showcase PROPERTIES
        RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin"
    )
    add_test(NAME kde-suite-theme-self-test
        COMMAND "${CMAKE_COMMAND}" -E env QT_QPA_PLATFORM=offscreen
                "$<TARGET_FILE:owode-kde-showcase>" --self-test
    )
endif()

# 5. CPack (Debian 13 DEB + Fedora 45 RPM)
set(CPACK_PACKAGE_NAME "owode-kde-integration")
set(CPACK_PACKAGE_VENDOR "owoDE contributors")
set(CPACK_PACKAGE_CONTACT "https://github.com/ColoMovo-Labs/klde/issues")
set(CPACK_PACKAGE_HOMEPAGE_URL "https://github.com/ColoMovo-Labs/klde")
set(CPACK_PACKAGE_VERSION "${PROJECT_VERSION}")
set(CPACK_PACKAGING_INSTALL_PREFIX "/usr")
set(CPACK_PACKAGE_DESCRIPTION_SUMMARY "owoDE YunShuang Material Expressive 3 theme engine for KDE Gear applications")
set(CPACK_PACKAGE_DESCRIPTION
    "Native Qt 6 QStyle (owode), Kirigami/QtQuick Controls 2 style (OwoDesktop), frosted-glass Konsole profile, Aurorae rounded window decoration, rounded icon overlay and clean session defaults for KDE Gear applications in owoDE.")
set(CPACK_STRIP_FILES TRUE)

set(CPACK_DEBIAN_PACKAGE_NAME "owode-kde-integration")
set(CPACK_DEBIAN_PACKAGE_MAINTAINER "owoDE contributors")
set(CPACK_DEBIAN_PACKAGE_SECTION "x11")
set(CPACK_DEBIAN_PACKAGE_PRIORITY "optional")
set(CPACK_DEBIAN_PACKAGE_SHLIBDEPS ON)
set(CPACK_DEBIAN_PACKAGE_RELEASE "1")
set(CPACK_DEBIAN_FILE_NAME DEB-DEFAULT)
set(CPACK_DEBIAN_PACKAGE_DEPENDS "papirus-icon-theme, qml6-module-qtquick-controls, qml6-module-qtquick-templates, qml6-module-qtquick-layouts")

set(CPACK_RPM_PACKAGE_NAME "owode-kde-integration")
set(CPACK_RPM_PACKAGE_LICENSE "GPL-3.0-or-later")
set(CPACK_RPM_PACKAGE_GROUP "User Interface/Desktops")
set(CPACK_RPM_PACKAGE_RELEASE "1")
set(CPACK_RPM_FILE_NAME RPM-DEFAULT)
set(CPACK_RPM_PACKAGE_REQUIRES "papirus-icon-theme, qt6-qtbase-gui, qt6-qtdeclarative")
set(CPACK_RPM_EXCLUDE_FROM_AUTO_FILELIST_ADDITION
    /usr/lib /usr/lib64
    "/usr/${OWODE_QT_PLUGINS_DIR}"
    "/usr/${OWODE_QT_PLUGINS_DIR}/styles"
    "/usr/${OWODE_QT_QML_DIR}"
    /usr/share /usr/share/doc /usr/share/licenses /usr/share/icons
    /usr/share/color-schemes /usr/share/konsole
    /usr/share/aurorae /usr/share/aurorae/themes
    /usr/share/owode /usr/share/owode/defaults
)

include(CPack)
