# SPDX-License-Identifier: GPL-3.0-or-later
set_source_files_properties(ControlTheme.qml PROPERTIES QT_QML_SINGLETON_TYPE TRUE)
qt_add_qml_module(owode_controls STATIC
    URI Owo.Controls VERSION 1.0
    RESOURCE_PREFIX /qt/qml
    OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/qml/Owo/Controls"
    SOURCES ControlColors.h ControlColors.cpp
    QML_FILES ControlTheme.qml OwoButton.qml OwoSwitch.qml OwoSelect.qml OwoElevatedButton.qml OwoTextField.qml OwoTextArea.qml OwoSlider.qml OwoCheckBox.qml OwoMenu.qml OwoMenuItem.qml)
target_link_libraries(owode_controls PUBLIC Qt6::Quick Qt6::QuickControls2
    owode_material_colors owode_visuals owode_visualsplugin owode_dux_widgets owode_dux_widgetsplugin)
