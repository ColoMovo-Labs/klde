// SPDX-License-Identifier: GPL-3.0-or-later
pragma Singleton
import QtQuick
import Owo.Visuals
import Owo.Vendor.Dux.Common as Dux

QtObject {
    id: root
    property bool ready: false
    // Roles come from the existing MCU palette. Old authored previews retain
    // their semantic fallbacks; no palette generation happens inside a control.
    readonly property var roles: ({
            primary: Tokens.primary,
            onPrimary: ControlColors.readableOn(Tokens.textOnPrimary, Tokens.primary),
            primaryContainer: Tokens.primaryContainer,
            onPrimaryContainer: Tokens.monetPalette.onPrimaryContainer || Tokens.textPrimary,
            secondaryContainer: Tokens.monetPalette.secondaryContainer,
            onSecondaryContainer: ControlColors.readableOn(Tokens.monetPalette.onSecondaryContainer || Tokens.textPrimary, Tokens.monetPalette.secondaryContainer),
            onSurface: Tokens.textPrimary,
            onSurfaceVariant: Tokens.textSecondary,
            surface: Tokens.surface,
            surfaceContainerLow: Tokens.monetPalette.surfaceContainerLow || Tokens.surface,
            surfaceContainerHigh: Tokens.monetPalette.surfaceContainerHigh || Tokens.surfaceContainerHigh,
            surfaceContainerHighest: Tokens.monetPalette.surfaceContainerHighest || Tokens.surfaceContainerHighest,
            outline: Tokens.outline,
            outlineVariant: Tokens.monetPalette.outlineVariant || Tokens.outline,
            error: Tokens.monetPalette.error || Tokens.error,
            onError: Tokens.monetPalette.onError || (Tokens.darkMode ? Tokens.background : Tokens.surface),
            errorContainer: Tokens.monetPalette.errorContainer || Qt.tint(Tokens.surface, Qt.rgba(Tokens.error.r, Tokens.error.g, Tokens.error.b, 0.18)),
            onErrorContainer: Tokens.monetPalette.onErrorContainer || Tokens.textPrimary
        })
    // A value map avoids QML on<Role> declarations being interpreted as signal handlers.
    readonly property var palette: ({
            isLightMode: !Tokens.darkMode,
            primary: Tokens.primary,
            primaryText: Tokens.textOnPrimary,
            primaryContainer: Tokens.primaryContainer,
            onPrimary: root.roles.onPrimary,
            onPrimaryContainer: root.roles.onPrimaryContainer,
            secondary: Tokens.secondary,
            secondaryContainer: Tokens.monetPalette.secondaryContainer,
            onSecondaryContainer: root.roles.onSecondaryContainer,
            tertiary: Tokens.tertiary,
            tertiaryContainer: Tokens.monetPalette.tertiaryContainer || Tokens.primaryContainer,
            onTertiaryContainer: Tokens.monetPalette.onTertiaryContainer || Tokens.textPrimary,
            surface: Tokens.surface,
            surfaceText: Tokens.textPrimary,
            surfaceVariant: Tokens.surfaceVariant,
            surfaceVariantText: Tokens.textSecondary,
            onSurface: root.roles.onSurface,
            onSurfaceVariant: root.roles.onSurfaceVariant,
            background: Tokens.background,
            surfaceContainer: Tokens.surfaceContainer,
            surfaceContainerLow: root.roles.surfaceContainerLow,
            surfaceContainerHigh: root.roles.surfaceContainerHigh,
            surfaceContainerHighest: root.roles.surfaceContainerHighest,
            outline: Tokens.outline,
            outlineVariant: root.roles.outlineVariant,
            error: root.roles.error,
            onError: root.roles.onError,
            errorContainer: root.roles.errorContainer,
            onErrorContainer: root.roles.onErrorContainer,
            fontFamily: Tokens.fontFamily,
            displayFontFamily: Tokens.display.family,
            fontSizeMedium: Tokens.body.pixelSize,
            fontSizeLarge: Tokens.title.pixelSize,
            buttonHeightS: Math.max(40, Tokens.controlHeight),
            currentAnimationSpeed: Tokens.reducedMotion ? Dux.Style.AnimationSpeed.None : Dux.Style.AnimationSpeed.Short,
            currentAnimationBaseDuration: Tokens.reducedMotion ? 0 : Tokens.motionSlow,
            springMotionDisabled: Tokens.reducedMotion,
            densityLevel: 1 - Tokens.densityMode,
            fontSizeSmall: Tokens.caption.pixelSize,
            shortDuration: Tokens.motionFast,
            shorterDuration: Tokens.motionFast,
            shapeMorph: !Tokens.reducedMotion,
            accents: [],
            expressiveDurations: ({
                    normal: Tokens.motionNormal,
                    expressiveEffects: Tokens.motionFast,
                    expressiveFastSpatial: Tokens.springSpatialMicro.duration,
                    expressiveDefaultSpatial: Tokens.springSpatial.duration
                })
        })
    readonly property QtObject preferences: QtObject {
        readonly property bool reduceMotion: Tokens.reducedMotion
        readonly property bool enableRippleEffects: !Tokens.reducedMotion
    }
    Component.onCompleted: {
        Dux.Style.theme = Qt.binding(() => root.palette);
        Dux.Style.settings = root.preferences;
        root.ready = true;
    }
}
