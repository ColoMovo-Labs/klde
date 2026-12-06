# SPDX-License-Identifier: GPL-3.0-or-later
# Distribution packages use system Qt; KLDE resources remain embedded in the binary.
set(CPACK_PACKAGE_NAME "klde-shell-preview")
set(CPACK_PACKAGE_VENDOR "owoDE contributors")
set(CPACK_PACKAGE_CONTACT "https://github.com/ColoMovo-Labs/klde/issues")
set(CPACK_PACKAGE_HOMEPAGE_URL "https://github.com/ColoMovo-Labs/klde")
set(CPACK_PACKAGE_DESCRIPTION_SUMMARY "owoDE desktop shell")
set(CPACK_PACKAGE_DESCRIPTION
    "Qt Quick desktop shell with native Wayland surfaces, system services and a standalone visual preview.\n Install the matching owode-session package for the KWin login session.")
set(CPACK_PACKAGE_VERSION "${PROJECT_VERSION}")
set(CPACK_PACKAGING_INSTALL_PREFIX "/usr")
set(CPACK_STRIP_FILES TRUE)
set(CPACK_DEBIAN_PACKAGE_NAME "klde-shell-preview")
set(CPACK_DEBIAN_PACKAGE_MAINTAINER "KLDE contributors")
set(CPACK_DEBIAN_PACKAGE_SECTION "x11")
set(CPACK_DEBIAN_PACKAGE_PRIORITY "optional")
set(CPACK_DEBIAN_PACKAGE_SHLIBDEPS ON)
set(CPACK_DEBIAN_FILE_NAME DEB-DEFAULT)
# These imports/plugins are loaded at runtime and cannot all be inferred from ELF.
set(CPACK_DEBIAN_PACKAGE_DEPENDS
    "papirus-icon-theme, qml6-module-qtcore, qml6-module-qtqml, qml6-module-qtqml-models, qml6-module-qtqml-workerscript, qml6-module-qtquick, qml6-module-qtquick-controls, qml6-module-qtquick-dialogs, qml6-module-qtquick-effects, qml6-module-qtquick-layouts, qml6-module-qtquick-templates, qml6-module-qtquick-window, qt6-qpa-plugins, qt6-svg-plugins, qt6-image-formats-plugins, qt6-wayland, fonts-dejavu-core, fonts-noto-cjk, fonts-noto-color-emoji, ca-certificates, python3, python3-numpy, python3-onnxruntime, python3-pil")

# Fedora's cloud job also emits an experimental native RPM. The package keeps
# the technical klde-shell-preview name for compatibility while the installed
# desktop entry and UI use the public owoDE brand.
set(CPACK_RPM_PACKAGE_NAME "klde-shell-preview")
set(CPACK_RPM_PACKAGE_LICENSE "GPL-3.0-or-later AND Apache-2.0")
set(CPACK_RPM_PACKAGE_GROUP "User Interface/Desktops")
set(CPACK_RPM_PACKAGE_REQUIRES
    "papirus-icon-theme, qt6-qtbase-gui, qt6-qtdeclarative, qt6-qtsvg, qt6-qtimageformats, qt6-qtwayland, layer-shell-qt, dejavu-sans-fonts, google-noto-sans-cjk-vf-fonts, google-noto-color-emoji-fonts")
if(CMAKE_VERSION VERSION_GREATER_EQUAL 4.1)
    set(CPACK_RPM_PACKAGE_RECOMMENDS "python3-onnxruntime, python3-pillow")
else()
    set(CPACK_RPM_PACKAGE_SUGGESTS "python3-onnxruntime, python3-pillow")
endif()
set(CPACK_RPM_FILE_NAME RPM-DEFAULT)
# These directories belong to Fedora's filesystem/icon/Plasma packages. Own
# our files and org.owode.shell subtree, not another package's shared parents.
set(CPACK_RPM_EXCLUDE_FROM_AUTO_FILELIST_ADDITION
    /usr/share/applications /usr/share/icons /usr/share/icons/hicolor
    /usr/share/icons/hicolor/scalable /usr/share/icons/hicolor/scalable/apps
    /usr/share/licenses /usr/share/pixmaps /usr/share/plasma /usr/share/plasma/shells)

install(FILES "${CMAKE_SOURCE_DIR}/packaging/debian/copyright"
    DESTINATION "${CMAKE_INSTALL_DATAROOTDIR}/doc/klde-shell-preview")
install(FILES "${CMAKE_SOURCE_DIR}/packaging/README.md"
    DESTINATION "${CMAKE_INSTALL_DATAROOTDIR}/doc/klde-shell-preview"
    RENAME README.md)
install(FILES "${CMAKE_SOURCE_DIR}/LICENSE" "${CMAKE_SOURCE_DIR}/LICENSES/CC-BY-SA-4.0.txt" "${CMAKE_SOURCE_DIR}/LICENSES/OFL-1.1.txt"
    DESTINATION "${CMAKE_INSTALL_DATAROOTDIR}/doc/klde-shell-preview")
install(FILES "${CMAKE_SOURCE_DIR}/assets/fonts/comfortaa/OFL.txt"
    DESTINATION "${CMAKE_INSTALL_DATAROOTDIR}/doc/klde-shell-preview"
    RENAME Comfortaa-OFL.txt)
install(FILES "${CMAKE_SOURCE_DIR}/assets/fonts/rubik/OFL.txt"
    DESTINATION "${CMAKE_INSTALL_DATAROOTDIR}/doc/klde-shell-preview"
    RENAME Rubik-OFL.txt)
install(FILES "${CMAKE_SOURCE_DIR}/assets/fonts/roboto-condensed/OFL.txt"
    DESTINATION "${CMAKE_INSTALL_DATAROOTDIR}/doc/klde-shell-preview"
    RENAME RobotoCondensed-OFL.txt)
include(CPack)

install(FILES "${CMAKE_SOURCE_DIR}/assets/fonts/google-sans-flex/OFL.txt"
    DESTINATION ${CMAKE_INSTALL_DATAROOTDIR}/licenses/klde
    RENAME GoogleSansFlex-OFL.txt)

install(FILES "${CMAKE_SOURCE_DIR}/third_party/material-color-utilities/LICENSE"
    DESTINATION ${CMAKE_INSTALL_DATAROOTDIR}/licenses/klde RENAME MaterialColorUtilities-Apache-2.0.txt)
