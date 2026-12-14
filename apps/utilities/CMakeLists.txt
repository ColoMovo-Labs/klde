cmake_minimum_required(VERSION 3.25)
project(OwoUtilities VERSION 0.2.0 LANGUAGES CXX)
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin")
find_package(Qt6 6.8 REQUIRED COMPONENTS Core Gui Qml Quick QuickControls2)
qt_standard_project_setup(REQUIRES 6.8)
include(CTest)
include(GNUInstallDirs)

set_source_files_properties(../common/AppWindow.qml PROPERTIES QT_RESOURCE_ALIAS AppWindow.qml)
set_source_files_properties(../../design/Owo/Visuals/MonetPalette.qml PROPERTIES
    QT_QML_SINGLETON_TYPE TRUE QT_RESOURCE_ALIAS MonetPalette.qml)
qt_add_qml_module(owode_utilities_ui STATIC
    URI OwoDE.Utilities CLASS_NAME OwoUtilitiesPlugin
    OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/qml/OwoDE/Utilities"
    QML_FILES UtilityWindow.qml Editor.qml Viewer.qml MetroList.qml
        ../common/AppWindow.qml ../../design/Owo/Visuals/MonetPalette.qml
    SOURCES Utilities.h Utilities.cpp ../common/AppAppearance.h ../common/AppAppearance.cpp)
target_link_libraries(owode_utilities_ui PUBLIC Qt6::Quick Qt6::QuickControls2)
target_compile_options(owode_utilities_ui PRIVATE -Wall -Wextra -Wpedantic)

qt_add_executable(owode-utilities main.cpp)
target_link_libraries(owode-utilities PRIVATE owode_utilities_ui owode_utilities_uiplugin)

if(BUILD_TESTING)
    find_package(Qt6 REQUIRED COMPONENTS Test)
    qt_add_executable(owode-utilities-test test_utilities.cpp)
    target_link_libraries(owode-utilities-test PRIVATE
        owode_utilities_ui owode_utilities_uiplugin Qt6::Test)
    add_test(NAME utilities-documents-and-windows COMMAND owode-utilities-test)
    set_tests_properties(utilities-documents-and-windows PROPERTIES TIMEOUT 35
        ENVIRONMENT "QT_QPA_PLATFORM=offscreen;QT_QUICK_BACKEND=software;QT_QUICK_CONTROLS_STYLE=Basic;QT_QPA_PLATFORMTHEME=")
    find_package(Python3 REQUIRED COMPONENTS Interpreter)
    add_test(NAME metrolist-local-integration
        COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/test_metrolist.py")
endif()

install(TARGETS owode-utilities RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
install(PROGRAMS owode-metrolist DESTINATION ${CMAKE_INSTALL_BINDIR})
install(FILES org.owode.Editor.desktop org.owode.ImageViewer.desktop
    org.owode.MetroListSetup.desktop DESTINATION ${CMAKE_INSTALL_DATAROOTDIR}/applications)
set(source_docs "${CMAKE_INSTALL_DATAROOTDIR}/doc/owode-utilities")
install(FILES README.md ../../LICENSE DESTINATION "${source_docs}")
install(DIRECTORY . DESTINATION "${source_docs}/source/apps/utilities")
install(DIRECTORY ../common/ DESTINATION "${source_docs}/source/apps/common")
install(FILES ../../design/Owo/Visuals/MonetPalette.qml DESTINATION "${source_docs}/source/design/Owo/Visuals")
install(FILES ../../LICENSE DESTINATION "${source_docs}/source")
set(CPACK_PACKAGE_NAME owode-utilities)
set(CPACK_PACKAGE_CONTACT "owoDE contributors")
set(CPACK_PACKAGE_DESCRIPTION_SUMMARY "owoDE Text Editor, Image Viewer and optional MetroList integration")
set(CPACK_PACKAGING_INSTALL_PREFIX /usr)
set(CPACK_DEBIAN_PACKAGE_SHLIBDEPS ON)
set(CPACK_DEBIAN_PACKAGE_DEPENDS "python3, papirus-icon-theme, qt6-svg-plugins, qt6-image-formats-plugins, qml6-module-qtquick, qml6-module-qtquick-controls, qml6-module-qtquick-layouts, qml6-module-qtquick-templates, qml6-module-qtquick-window, qml6-module-qtquick-dialogs, qml6-module-qtqml, qml6-module-qtqml-models, qml6-module-qtqml-workerscript")
include(CPack)
