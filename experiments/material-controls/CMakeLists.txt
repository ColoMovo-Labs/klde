# SPDX-License-Identifier: GPL-3.0-or-later
option(OWODE_BUILD_CONTROLS_GALLERY "Build the independent basic-controls gallery" ON)
if(NOT OWODE_BUILD_CONTROLS_GALLERY)
    return()
endif()
add_library(owode_controls_audit_palette STATIC audit_palette.cpp "${PROJECT_SOURCE_DIR}/src/theme/MaterialPalette.cpp")
target_include_directories(owode_controls_audit_palette PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}" "${PROJECT_SOURCE_DIR}/src")
target_link_libraries(owode_controls_audit_palette PUBLIC owode_material_colors Qt6::Gui)
qt_add_executable(owode-controls-gallery main.cpp)
qt_add_qml_module(owode-controls-gallery
    URI Owo.ControlsGallery VERSION 1.0
    RESOURCE_PREFIX /qt/qml
    QML_FILES Gallery.qml)
target_link_libraries(owode-controls-gallery PRIVATE owode_controls_audit_palette owode_controlsplugin Qt6::Quick Qt6::QuickControls2)
qt_add_resources(owode-controls-gallery gallery_fonts PREFIX / BASE "${PROJECT_SOURCE_DIR}"
    FILES
    "${PROJECT_SOURCE_DIR}/assets/fonts/rubik/Rubik[wght].ttf"
    "${PROJECT_SOURCE_DIR}/assets/fonts/glow-sans/GlowSansSC-Normal-Regular.otf"
    "${PROJECT_SOURCE_DIR}/assets/fonts/glow-sans/GlowSansSC-Normal-Medium.otf"
    "${PROJECT_SOURCE_DIR}/assets/fonts/google-sans-flex/GoogleSansFlex[ROND,opsz,slnt,wdth,wght].ttf"
    )
if(BUILD_TESTING)
    find_package(Qt6 6.8 REQUIRED COMPONENTS QuickTest)
    qt_add_executable(owode-controls-test test_main.cpp)
    target_link_libraries(owode-controls-test PRIVATE owode_controls_audit_palette owode_controlsplugin Qt6::QuickTest Qt6::QuickControls2)
    target_compile_definitions(owode-controls-test PRIVATE QUICK_TEST_SOURCE_DIR="${CMAKE_CURRENT_SOURCE_DIR}/tests")
    qt_add_resources(owode-controls-test controls_test_fonts PREFIX / BASE "${PROJECT_SOURCE_DIR}"
        FILES
        "${PROJECT_SOURCE_DIR}/assets/fonts/rubik/Rubik[wght].ttf"
    "${PROJECT_SOURCE_DIR}/assets/fonts/glow-sans/GlowSansSC-Normal-Regular.otf"
        "${PROJECT_SOURCE_DIR}/assets/fonts/glow-sans/GlowSansSC-Normal-Medium.otf"
        "${PROJECT_SOURCE_DIR}/assets/fonts/google-sans-flex/GoogleSansFlex[ROND,opsz,slnt,wdth,wght].ttf")
    add_test(NAME material-controls-interaction COMMAND owode-controls-test)
    set_tests_properties(material-controls-interaction PROPERTIES LABELS qml TIMEOUT 45
        ENVIRONMENT "QT_QPA_PLATFORM=offscreen;QT_QUICK_BACKEND=software")
endif()

# Optional external research plugin. Never linked into the desktop or required at runtime.
set(OWODE_M3SHAPES_IMPORT_PATH "" CACHE PATH "Audited M3Shapes build QML import path for isolated tests")
if(BUILD_TESTING AND OWODE_M3SHAPES_IMPORT_PATH)
    find_program(OWODE_CONTROLS_XVFB xvfb-run REQUIRED)
    foreach(scale IN ITEMS 1 1.5)
        add_test(NAME material-shapes-motion-${scale}
            COMMAND "${OWODE_CONTROLS_XVFB}" -a $<TARGET_FILE:owode-controls-test>
                -input "${CMAKE_CURRENT_SOURCE_DIR}/morph-tests")
        set_tests_properties(material-shapes-motion-${scale} PROPERTIES LABELS "qml;optional-graphics" TIMEOUT 45
            ENVIRONMENT "QT_QPA_PLATFORM=xcb;QSG_RHI_BACKEND=opengl;LIBGL_ALWAYS_SOFTWARE=1;QT_SCALE_FACTOR=${scale};QML_IMPORT_PATH=${OWODE_M3SHAPES_IMPORT_PATH}")
    endforeach()
endif()

if(BUILD_TESTING)
    find_program(OWODE_CONTROLS_XVFB xvfb-run)
    if(OWODE_CONTROLS_XVFB)
        add_test(NAME material-controls-opengl
            COMMAND "${OWODE_CONTROLS_XVFB}" -a $<TARGET_FILE:owode-controls-test>)
        set_tests_properties(material-controls-opengl PROPERTIES LABELS "qml;graphics" TIMEOUT 45
            ENVIRONMENT "QT_QPA_PLATFORM=xcb;QT_QUICK_BACKEND=;QSG_RHI_BACKEND=opengl;LIBGL_ALWAYS_SOFTWARE=1")
    endif()
endif()
