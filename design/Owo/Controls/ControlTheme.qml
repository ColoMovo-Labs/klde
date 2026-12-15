// SPDX-License-Identifier: GPL-3.0-or-later
pragma Singleton
import QtQuick
import Owo.Visuals
import Owo.Vendor.Dux.Common as Dux

QtObject {
    id: root
    property bool ready: false
    readonly property bool adaptiveGlass: Tokens.transparencyEnabled && Tokens.glassBackdropDark && !Tokens.darkMode
    readonly property var activeMonet: adaptiveGlass ? Tokens.glassMonetPalette : Tokens.monetPalette
    // Roles come from the existing MCU palette. Old authored previews retain
    // their semantic fallbacks; no palette generation happens inside a control.
    readonly property var roles: ({
            primary: adaptiveGlass ? Tokens.glassPrimary : Tokens.primary,
            onPrimary: ControlColors.readableOn(adaptiveGlass ? Tokens.glassTextOnPrimary : Tokens.textOnPrimary, adaptiveGlass ? Tokens.glassPrimary : Tokens.primary),
            primaryContainer: adaptiveGlass ? Tokens.glassPrimaryContainer : Tokens.primaryContainer,
            onPrimaryContainer: activeMonet.onPrimaryContainer || (adaptiveGlass ? Tokens.glassTextPrimary : Tokens.textPrimary),
            secondaryContainer: activeMonet.secondaryContainer,
            onSecondaryContainer: ControlColors.readableOn(activeMonet.onSecondaryContainer || (adaptiveGlass ? Tokens.glassTextPrimary : Tokens.textPrimary), activeMonet.secondaryContainer),
            onSurface: adaptiveGlass ? Tokens.glassTextPrimary : Tokens.textPrimary,
            onSurfaceVariant: adaptiveGlass ? Tokens.glassTextSecondary : Tokens.textSecondary,
            surface: adaptiveGlass ? Tokens.glassSurface : Tokens.surface,
            surfaceContainerLow: activeMonet.surfaceContainerLow || (adaptiveGlass ? Tokens.glassSurface : Tokens.surface),
            surfaceContainerHigh: activeMonet.surfaceContainerHigh || (adaptiveGlass ? Qt.tint(Tokens.glassSurfaceContainer, Qt.rgba(1, 1, 1, 0.10)) : Tokens.surfaceContainerHigh),
            surfaceContainerHighest: activeMonet.surfaceContainerHighest || (adaptiveGlass ? Qt.tint(Tokens.glassSurfaceElevated, Qt.rgba(1, 1, 1, 0.14)) : Tokens.surfaceContainerHighest),
            outline: adaptiveGlass ? Tokens.glassOutline : Tokens.outline,
            outlineVariant: activeMonet.outlineVariant || (adaptiveGlass ? Tokens.glassOutline : Tokens.outline),
            error: activeMonet.error || Tokens.error,
            onError: activeMonet.onError || (Tokens.glassDark ? Tokens.glassSurface : Tokens.surface),
            errorContainer: activeMonet.errorContainer || Qt.tint(adaptiveGlass ? Tokens.glassSurface : Tokens.surface, Qt.rgba(Tokens.error.r, Tokens.error.g, Tokens.error.b, 0.18)),
            onErrorContainer: activeMonet.onErrorContainer || (adaptiveGlass ? Tokens.glassTextPrimary : Tokens.textPrimary)
        })
    // A value map avoids QML on<Role> declarations being interpreted as signal handlers.
    readonly property var palette: ({
            isLightMode: !Tokens.glassDark,
            primary: root.roles.primary,
            primaryText: adaptiveGlass ? Tokens.glassTextOnPrimary : Tokens.textOnPrimary,
            primaryContainer: root.roles.primaryContainer,
            onPrimary: root.roles.onPrimary,
            onPrimaryContainer: root.roles.onPrimaryContainer,
            secondary: adaptiveGlass ? (activeMonet.secondary || Tokens.secondary) : Tokens.secondary,
            secondaryContainer: activeMonet.secondaryContainer,
            onSecondaryContainer: root.roles.onSecondaryContainer,
            tertiary: adaptiveGlass ? (activeMonet.tertiary || Tokens.tertiary) : Tokens.tertiary,
            tertiaryContainer: activeMonet.tertiaryContainer || root.roles.primaryContainer,
            onTertiaryContainer: activeMonet.onTertiaryContainer || root.roles.onSurface,
            surface: root.roles.surface,
            surfaceText: root.roles.onSurface,
            surfaceVariant: activeMonet.secondaryContainer,
            surfaceVariantText: root.roles.onSurfaceVariant,
            onSurface: root.roles.onSurface,
            onSurfaceVariant: root.roles.onSurfaceVariant,
            background: adaptiveGlass ? (activeMonet.background || "#131317") : Tokens.background,
            surfaceContainer: adaptiveGlass ? Tokens.glassSurfaceContainer : Tokens.surfaceContainer,
            surfaceContainerLow: root.roles.surfaceContainerLow,
            surfaceContainerHigh: root.roles.surfaceContainerHigh,
            surfaceContainerHighest: root.roles.surfaceContainerHighest,
            outline: root.roles.outline,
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
