cmake_minimum_required(VERSION 3.25)
project(OwoTerminal VERSION 0.1.1 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
find_package(Qt6 6.8 REQUIRED COMPONENTS Widgets)
find_package(qtermwidget6 2.1 REQUIRED CONFIG)
find_package(SQLite3 REQUIRED)
qt_standard_project_setup(REQUIRES 6.8)
include(GNUInstallDirs)

qt_add_executable(owode-terminal main.cpp ../common/AppAppearance.cpp ../common/AppAppearance.h)
target_link_libraries(owode-terminal PRIVATE Qt6::Widgets qtermwidget6)
target_compile_options(owode-terminal PRIVATE -Wall -Wextra -Wpedantic)
target_compile_definitions(owode-terminal PRIVATE
    OWODE_TERMINAL_VERSION="${PROJECT_VERSION}"
    OWODE_TERMINAL_FISH_PROFILE="${CMAKE_INSTALL_FULL_DATADIR}/owode-terminal/owo.fish"
    OWODE_TERMINAL_HISTORY="${CMAKE_INSTALL_FULL_LIBEXECDIR}/owode-terminal-history")

qt_add_executable(owode-terminal-history history.cpp)
target_link_libraries(owode-terminal-history PRIVATE Qt6::Core SQLite::SQLite3)
target_compile_options(owode-terminal-history PRIVATE -Wall -Wextra -Wpedantic)

set(terminal_icon "../../assets/icons/terminal.svg")
set(theme_icons "../../assets/icons/terminal-light.svg"
    "../../assets/icons/close.svg" "../../assets/icons/close-light.svg")
foreach(icon IN ITEMS "${terminal_icon}" ${theme_icons})
    get_filename_component(icon_name "${icon}" NAME)
    set_source_files_properties("${icon}" PROPERTIES QT_RESOURCE_ALIAS "${icon_name}")
endforeach()
qt_add_resources(owode-terminal appearance PREFIX /owode-terminal FILES
    owoDE-Light.colorscheme owoDE-Dark.colorscheme owoDE-SnowNight.colorscheme
    "${terminal_icon}" ${theme_icons})

install(TARGETS owode-terminal RUNTIME DESTINATION "${CMAKE_INSTALL_BINDIR}")
install(TARGETS owode-terminal-history RUNTIME DESTINATION "${CMAKE_INSTALL_LIBEXECDIR}")
install(FILES org.owode.Terminal.desktop DESTINATION "${CMAKE_INSTALL_DATAROOTDIR}/applications")
install(FILES owo.fish DESTINATION "${CMAKE_INSTALL_DATADIR}/owode-terminal")
install(FILES "${terminal_icon}"
    DESTINATION "${CMAKE_INSTALL_DATAROOTDIR}/icons/hicolor/scalable/apps"
    RENAME org.owode.Terminal.svg)
set(source_docs "${CMAKE_INSTALL_DATAROOTDIR}/doc/owode-terminal")
install(FILES README.md ../../LICENSE ../../LICENSES/CC-BY-SA-4.0.txt
    ../../LICENSES/Apache-2.0.txt DESTINATION "${source_docs}")
install(FILES CMakeLists.txt main.cpp history.cpp org.owode.Terminal.desktop
    owoDE-Light.colorscheme owoDE-Dark.colorscheme owoDE-SnowNight.colorscheme owo.fish README.md
    DESTINATION "${source_docs}/source/apps/terminal")
install(FILES ../common/AppAppearance.cpp ../common/AppAppearance.h
    DESTINATION "${source_docs}/source/apps/common")
install(FILES "${terminal_icon}" ${theme_icons} DESTINATION "${source_docs}/source/assets/icons")
install(FILES ../../LICENSES/CC-BY-SA-4.0.txt ../../LICENSES/Apache-2.0.txt
    DESTINATION "${source_docs}/source/LICENSES")
install(FILES ../../LICENSE DESTINATION "${source_docs}/source")

set(CPACK_PACKAGE_NAME owode-terminal)
set(CPACK_PACKAGE_CONTACT "owoDE contributors")
set(CPACK_PACKAGE_DESCRIPTION_SUMMARY "Themed terminal emulator for owoDE")
set(CPACK_PACKAGING_INSTALL_PREFIX /usr)
set(CPACK_DEBIAN_PACKAGE_SHLIBDEPS ON)
set(CPACK_DEBIAN_FILE_NAME DEB-DEFAULT)
set(CPACK_DEBIAN_PACKAGE_DEPENDS "qt6-qpa-plugins, qt6-wayland, qt6-svg-plugins, fonts-dejavu-core, ncurses-base, fish (>= 4.0), fzf")
include(CPack)
