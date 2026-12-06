# SPDX-License-Identifier: GPL-3.0-or-later
qt_add_qml_module(owode_dux_widgets STATIC
    URI Owo.Vendor.Dux.Widgets VERSION 1.0
    RESOURCE_PREFIX /qt/qml
    OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/qml/Owo/Vendor/Dux/Widgets"
    QML_FILES
        DButton.qml
        DIcon.qml
        DRipple.qml
        DSpinner.qml
        DToggle.qml
        DTooltipHost.qml
        DTooltipV2.qml
        FocusRing.qml
        StateLayer.qml
        StyledButton.qml
        StyledRect.qml
        StyledText.qml
)
target_link_libraries(owode_dux_widgets PUBLIC Qt6::Quick Qt6::QuickControls2 owode_dux_common owode_dux_commonplugin)

# Build the real upstream ripple shader for this Qt version.
qt_add_shaders(owode_dux_widgets dux_ripple
    PREFIX /qt/qml/Owo/Vendor/Dux/Shaders/qsb
    BASE "${CMAKE_CURRENT_SOURCE_DIR}/../Shaders/frag"
    FILES "${CMAKE_CURRENT_SOURCE_DIR}/../Shaders/frag/ripple.frag")
