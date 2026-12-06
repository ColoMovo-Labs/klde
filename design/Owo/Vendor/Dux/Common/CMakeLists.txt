# SPDX-License-Identifier: GPL-3.0-or-later
set_source_files_properties(Anims.qml Appearance.qml Fonts.qml I18n.qml SpringSolver.qml Style.qml PROPERTIES QT_QML_SINGLETON_TYPE TRUE)
set_source_files_properties(Accents.js Contrast.js Hct.js Shape.js SpringMath.js Surface.js
    PROPERTIES QT_QML_SKIP_QMLDIR_ENTRY TRUE)
qt_add_qml_module(owode_dux_common STATIC
    URI Owo.Vendor.Dux.Common VERSION 1.0
    RESOURCE_PREFIX /qt/qml
    OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/qml/Owo/Vendor/Dux/Common"
    QML_FILES
        Anims.qml
        Appearance.qml
        DAnim.qml
        DColorAnim.qml
        Fonts.qml
        I18n.qml
        SpringMotion.qml
        SpringSolver.qml
        Style.qml
        Accents.js
        Contrast.js
        Hct.js
        Shape.js
        SpringMath.js
        Surface.js
)
target_link_libraries(owode_dux_common PUBLIC Qt6::Quick Qt6::QuickControls2 owode_visuals)

qt_add_resources(owode_dux_common material_symbols PREFIX / BASE "${PROJECT_SOURCE_DIR}"
    FILES "${PROJECT_SOURCE_DIR}/assets/fonts/material-symbols/MaterialSymbolsRounded-static.woff2")
