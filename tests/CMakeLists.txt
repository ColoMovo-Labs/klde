find_package(Python3 REQUIRED COMPONENTS Interpreter)
qt_add_executable(owode-clock-font-test test_clock_fonts.cpp)
target_link_libraries(owode-clock-font-test PRIVATE klde_backends Qt6::Test)
add_test(NAME clock-font-import COMMAND owode-clock-font-test)
set_tests_properties(clock-font-import PROPERTIES LABELS unit TIMEOUT 30
    ENVIRONMENT "QT_QPA_PLATFORM=offscreen")
qt_add_executable(owode-wallpaper-matting-test test_wallpaper_matting.cpp)
target_link_libraries(owode-wallpaper-matting-test PRIVATE klde_backends Qt6::Test)
add_test(NAME wallpaper-matting COMMAND owode-wallpaper-matting-test)
set_tests_properties(wallpaper-matting PROPERTIES LABELS unit TIMEOUT 60
    ENVIRONMENT "QT_QPA_PLATFORM=offscreen")
qt_add_executable(owode-display-scale-test test_display_scale.cpp)
target_link_libraries(owode-display-scale-test PRIVATE klde_backends Qt6::Test)
add_test(NAME display-scaling COMMAND owode-display-scale-test)
set_tests_properties(display-scaling PROPERTIES LABELS unit TIMEOUT 45)
find_program(OWODE_NOTIFICATION_DBUS_RUN_SESSION dbus-run-session REQUIRED)
qt_add_executable(owode-settings-portal-test test_settings_portal.cpp)
target_link_libraries(owode-settings-portal-test PRIVATE owode_settings_portal Qt6::Test)
target_compile_definitions(owode-settings-portal-test PRIVATE OWODE_SETTINGS_PORTAL_BIN="$<TARGET_FILE:owode-settings-portal>")
add_dependencies(owode-settings-portal-test owode-settings-portal)
add_test(NAME headless-settings-portal COMMAND "${OWODE_NOTIFICATION_DBUS_RUN_SESSION}" -- $<TARGET_FILE:owode-settings-portal-test>)
set_tests_properties(headless-settings-portal PROPERTIES LABELS unit TIMEOUT 30)
qt_add_executable(owode-appearance-test test_appearance.cpp)
target_link_libraries(owode-appearance-test PRIVATE klde_backends Qt6::Test)
if(OWODE_HAVE_KCONFIG)
    target_compile_definitions(owode-appearance-test PRIVATE OWODE_TEST_KCONFIG=1)
endif()
add_test(NAME appearance-policy COMMAND "${OWODE_NOTIFICATION_DBUS_RUN_SESSION}" -- $<TARGET_FILE:owode-appearance-test>)
set_tests_properties(appearance-policy PROPERTIES LABELS unit TIMEOUT 30)
qt_add_executable(owode-fcitx-test test_fcitx.cpp)
target_link_libraries(owode-fcitx-test PRIVATE klde_backends Qt6::Test)
add_test(NAME fcitx-controller COMMAND "${OWODE_NOTIFICATION_DBUS_RUN_SESSION}" -- $<TARGET_FILE:owode-fcitx-test>)
set_tests_properties(fcitx-controller PROPERTIES LABELS unit TIMEOUT 30)
qt_add_executable(owode-status-notifier-test test_status_notifier.cpp)
target_link_libraries(owode-status-notifier-test PRIVATE klde_backends Qt6::Test)
add_test(NAME status-notifier-host COMMAND "${OWODE_NOTIFICATION_DBUS_RUN_SESSION}" -- $<TARGET_FILE:owode-status-notifier-test>)
set_tests_properties(status-notifier-host PROPERTIES LABELS unit TIMEOUT 30
    ENVIRONMENT "QT_QPA_PLATFORM=offscreen")
qt_add_executable(owode-notifications-test test_notifications.cpp)
target_link_libraries(owode-notifications-test PRIVATE klde_backends Qt6::Test)
add_test(NAME notification-service COMMAND "${OWODE_NOTIFICATION_DBUS_RUN_SESSION}" -- $<TARGET_FILE:owode-notifications-test>)
set_tests_properties(notification-service PROPERTIES LABELS unit TIMEOUT 45
    ENVIRONMENT "QT_QPA_PLATFORM=offscreen")
add_test(NAME native-protocol-parser COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/test_native_protocol.py")
set_tests_properties(native-protocol-parser PROPERTIES LABELS unit TIMEOUT 10)
add_test(NAME application-compatibility COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/test_app_compatibility.py")
set_tests_properties(application-compatibility PROPERTIES LABELS unit TIMEOUT 10)
add_test(NAME lockscreen-source-contract COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/test_lockscreen_contract.py")
set_tests_properties(lockscreen-source-contract PROPERTIES LABELS unit TIMEOUT 10)
add_test(NAME monet-seed-extractor COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/test_monet_seed.py")
set_tests_properties(monet-seed-extractor PROPERTIES LABELS unit TIMEOUT 10)

qt_add_executable(klde-backend-test test_backends.cpp)
target_link_libraries(klde-backend-test PRIVATE klde_backends Qt6::Test)
add_test(NAME backend-contracts COMMAND klde-backend-test)
set_tests_properties(backend-contracts PROPERTIES LABELS unit TIMEOUT 30)

if(OWODE_HAVE_KDE_APPLICATIONS)
    find_program(DBUS_RUN_SESSION_EXECUTABLE dbus-run-session REQUIRED)
    qt_add_executable(owode-desktop-applications-test test_desktop_applications.cpp)
    target_link_libraries(owode-desktop-applications-test PRIVATE klde_backends klde_backendsplugin Qt6::Test)
    add_test(NAME desktop-applications COMMAND "${DBUS_RUN_SESSION_EXECUTABLE}" -- $<TARGET_FILE:owode-desktop-applications-test>)
    set_tests_properties(desktop-applications PROPERTIES LABELS unit TIMEOUT 30
        ENVIRONMENT "QT_QPA_PLATFORM=offscreen")
endif()

qt_add_executable(klde-startup-test test_startup.cpp)

qt_add_executable(klde-locale-input-test test_locale_input.cpp)
target_link_libraries(klde-locale-input-test PRIVATE klde_backends Qt6::Test)
target_compile_definitions(klde-locale-input-test PRIVATE KLDE_SOURCE_DIR="${PROJECT_SOURCE_DIR}")
add_test(NAME locale-input-contracts COMMAND klde-locale-input-test)
set_tests_properties(locale-input-contracts PROPERTIES LABELS unit TIMEOUT 30)

qt_add_executable(klde-power-scene-test test_power_scenes.cpp)
target_link_libraries(klde-power-scene-test PRIVATE klde_backends Qt6::Test)
add_test(NAME power-scene-contracts COMMAND klde-power-scene-test)
set_tests_properties(power-scene-contracts PROPERTIES LABELS unit TIMEOUT 30)

qt_add_executable(klde-shortcut-test test_shortcuts.cpp)
target_link_libraries(klde-shortcut-test PRIVATE klde_backends Qt6::Test)
add_test(NAME shortcut-contracts COMMAND klde-shortcut-test)
set_tests_properties(shortcut-contracts PROPERTIES LABELS unit TIMEOUT 30)

qt_add_executable(owode-settings-test test_settings.cpp)
target_link_libraries(owode-settings-test PRIVATE klde_backends Qt6::Test)
add_test(NAME settings-store COMMAND owode-settings-test)
set_tests_properties(settings-store PROPERTIES LABELS unit TIMEOUT 30)

qt_add_executable(owode-system-settings-test test_system_settings.cpp)
target_link_libraries(owode-system-settings-test PRIVATE klde_backends Qt6::Test)
add_test(NAME system-settings-bridge COMMAND owode-system-settings-test)
set_tests_properties(system-settings-bridge PROPERTIES LABELS unit TIMEOUT 30)

qt_add_executable(klde-weather-test test_weather.cpp)
target_link_libraries(klde-weather-test PRIVATE klde_backends Qt6::Test)
add_test(NAME weather-contracts COMMAND klde-weather-test)
set_tests_properties(weather-contracts PROPERTIES LABELS unit TIMEOUT 30)
qt_add_executable(owode-updates-waydroid-test test_updates_waydroid.cpp)
target_link_libraries(owode-updates-waydroid-test PRIVATE klde_backends Qt6::Test)
add_test(NAME updates-waydroid-contracts COMMAND owode-updates-waydroid-test)
set_tests_properties(updates-waydroid-contracts PROPERTIES LABELS unit TIMEOUT 30
    ENVIRONMENT "QT_QPA_PLATFORM=offscreen")
target_link_libraries(klde-startup-test PRIVATE
    klde_ui klde_uiplugin Qt6::Quick Qt6::QuickControls2 Qt6::Test)
add_test(NAME shell-startup COMMAND klde-startup-test)
set_tests_properties(shell-startup PROPERTIES
    LABELS unit TIMEOUT 30
    ENVIRONMENT "QT_QPA_PLATFORM=offscreen;QT_QUICK_BACKEND=software;QT_QUICK_CONTROLS_STYLE=Basic;QT_QPA_PLATFORMTHEME=")

qt_add_executable(klde-qml-tests qml_test_main.cpp)
target_link_libraries(klde-qml-tests PRIVATE
    klde_uiplugin Qt6::QuickTest Qt6::QuickControls2)
target_compile_definitions(klde-qml-tests PRIVATE
    QUICK_TEST_SOURCE_DIR="${CMAKE_CURRENT_SOURCE_DIR}/qml")
add_test(NAME qml-tokens COMMAND klde-qml-tests)
set_tests_properties(qml-tokens PROPERTIES
    LABELS qml TIMEOUT 30
    ENVIRONMENT "QT_QPA_PLATFORM=offscreen;QT_QUICK_BACKEND=software;QT_QUICK_CONTROLS_STYLE=Basic;QT_QPA_PLATFORMTHEME=")

qt_add_executable(owode-live-system-test test_live_system.cpp)
target_link_libraries(owode-live-system-test PRIVATE klde_backends Qt6::Test)
add_test(NAME live-system-sources COMMAND owode-live-system-test)
set_tests_properties(live-system-sources PROPERTIES LABELS unit TIMEOUT 30)

# Private python-dbusmock system buses; host services are never contacted.
qt_add_executable(owode-live-probe live/live_probe.cpp)
target_link_libraries(owode-live-probe PRIVATE klde_backends)
set(owode_live_mocks upower)
if(OWODE_HAVE_NETWORKMANAGER)
    target_compile_definitions(owode-live-probe PRIVATE OWODE_HAVE_NETWORKMANAGER=1)
    list(APPEND owode_live_mocks networkmanager)
endif()
if(OWODE_HAVE_BLUEZ)
    target_compile_definitions(owode-live-probe PRIVATE OWODE_HAVE_BLUEZ=1)
    list(APPEND owode_live_mocks bluez)
endif()
foreach(mock IN LISTS owode_live_mocks)
    add_test(NAME live-${mock}-dbusmock
        COMMAND "${Python3_EXECUTABLE}" ${CMAKE_CURRENT_SOURCE_DIR}/live/${mock}-dbusmock.py
            $<TARGET_FILE:owode-live-probe>)
    set_tests_properties(live-${mock}-dbusmock PROPERTIES LABELS unit TIMEOUT 60)
endforeach()

qt_add_executable(klde-visual-lab-test test_visual_lab.cpp)
target_link_libraries(klde-visual-lab-test PRIVATE klde_backends Qt6::Test)
add_test(NAME visual-lab-contracts COMMAND klde-visual-lab-test)
set_tests_properties(visual-lab-contracts PROPERTIES LABELS unit TIMEOUT 30)

# Filesystem/QDS compatibility check, independent of every native/mock backend.
qt_add_executable(owode-design-workspace-test test_design_workspace.cpp)
target_link_libraries(owode-design-workspace-test PRIVATE Qt6::Quick Qt6::QuickControls2 Qt6::Test)
target_compile_definitions(owode-design-workspace-test PRIVATE
    OWODE_DESIGN_DIR="${PROJECT_SOURCE_DIR}/design")
add_test(NAME design-workspace COMMAND owode-design-workspace-test)
set_tests_properties(design-workspace PROPERTIES LABELS "qml;design" TIMEOUT 60
    ENVIRONMENT "QT_QPA_PLATFORM=offscreen;QT_QUICK_BACKEND=software;QT_QUICK_CONTROLS_STYLE=Basic;QT_QPA_PLATFORMTHEME=")

qt_add_executable(owode-wallpaper-theme-test test_wallpaper_theme.cpp ../apps/common/AppAppearance.cpp ../apps/common/AppAppearance.h)
target_link_libraries(owode-wallpaper-theme-test PRIVATE klde_backends Qt6::Test)
target_compile_definitions(owode-wallpaper-theme-test PRIVATE KLDE_SOURCE_DIR="${PROJECT_SOURCE_DIR}")
add_test(NAME wallpaper-material-theme COMMAND owode-wallpaper-theme-test)
set_tests_properties(wallpaper-material-theme PROPERTIES LABELS unit TIMEOUT 60)

# Owned wallpaper cache: real convolution and shared-cache lifecycle.
qt_add_executable(owode-ribbon-cache-test test_ribbon_cache.cpp)
target_link_libraries(owode-ribbon-cache-test PRIVATE klde_backends Qt6::Test)
add_test(NAME ribbon-wallpaper-cache COMMAND owode-ribbon-cache-test)
set_tests_properties(ribbon-wallpaper-cache PROPERTIES LABELS "unit;graphics" TIMEOUT 45)
find_program(OWODE_RIBBON_XVFB xvfb-run)
if(OWODE_RIBBON_XVFB)
    foreach(scale IN ITEMS 1 1.5)
        add_test(NAME ribbon-wallpaper-glass-${scale}
            COMMAND "${OWODE_RIBBON_XVFB}" -a -s "-screen 0 1600x1000x24" $<TARGET_FILE:klde-qml-tests>
                -input "${CMAKE_CURRENT_SOURCE_DIR}/ribbon")
        set_tests_properties(ribbon-wallpaper-glass-${scale} PROPERTIES LABELS "qml;graphics" TIMEOUT 60
            ENVIRONMENT "QT_QPA_PLATFORM=xcb;QT_QUICK_BACKEND=;QSG_RHI_BACKEND=opengl;LIBGL_ALWAYS_SOFTWARE=1;QT_SCALE_FACTOR=${scale}")
    endforeach()
endif()
