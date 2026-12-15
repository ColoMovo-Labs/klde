// SPDX-License-Identifier: GPL-3.0-or-later
pragma Singleton

import QtQuick
import Owo.Visuals

QtObject {
    readonly property ThemeValues design: ThemeValues {}
    property bool darkMode: false
    property bool reducedMotion: motionLevel === 0
    property real textScale: 1.0
    property bool transparencyEnabled: true
    property bool shadowsEnabled: true
    property int motionLevel: 2
    property int densityMode: 1
    property int shadowLevel: 1
    property bool debugGeometry: false
    property string wallpaperChoice: "snow"
    property string accentChoice: "auto"
    property var wallpaperPalette: null
    property var darkWallpaperPalette: null
    property bool glassBackdropDark: false
    readonly property bool glassDark: darkMode || (transparencyEnabled && glassBackdropDark)
    readonly property var monetPalette: MonetPalette.withAccent(wallpaperPalette && wallpaperPalette.primary ? wallpaperPalette : MonetPalette.paletteFor(wallpaperChoice, darkMode), accentChoice, darkMode)
    readonly property var glassMonetPalette: MonetPalette.withAccent(glassDark ? (darkWallpaperPalette && darkWallpaperPalette.primary ? darkWallpaperPalette : MonetPalette.paletteFor(wallpaperChoice, true)) : (wallpaperPalette && wallpaperPalette.primary ? wallpaperPalette : MonetPalette.paletteFor(wallpaperChoice, false)), accentChoice, glassDark)
    readonly property color accent: accentChoice === "teal" ? accentTeal : accentChoice === "lilac" ? accentLilac : accentChoice === "apricot" ? accentApricot : monetPalette.primary
    readonly property color glassAccent: accentChoice === "teal" ? (glassDark ? "#99d1c8" : "#22685d") : accentChoice === "lilac" ? (glassDark ? "#d6b8ed" : "#76518e") : accentChoice === "apricot" ? (glassDark ? "#efc29f" : "#885834") : glassMonetPalette.primary

    // These are Material Expressive-style semantic roles.  The seed comes from
    // the selected wallpaper so the entire shell moves together as one palette,
    // instead of recoloring individual widgets independently.
    readonly property color background: design.manualColors ? (darkMode ? design.backgroundDark : design.backgroundLight) : (monetPalette.background)
    readonly property color surface: design.manualColors ? (darkMode ? design.surfaceDark : design.surfaceLight) : (monetPalette.surface)
    readonly property color surfaceContainer: design.manualColors ? (darkMode ? design.surfaceContainerDark : design.surfaceContainerLight) : (monetPalette.surfaceContainer)
    readonly property color surfaceElevated: design.manualColors ? (darkMode ? design.surfaceElevatedDark : design.surfaceElevatedLight) : (monetPalette.surfaceElevated)
    readonly property color surfaceContainerHigh: Qt.tint(surfaceContainer, Qt.rgba(accent.r, accent.g, accent.b, darkMode ? 0.12 : 0.08))
    readonly property color surfaceContainerHighest: Qt.tint(surfaceElevated, Qt.rgba(accent.r, accent.g, accent.b, darkMode ? 0.18 : 0.10))
    readonly property color surfaceDim: darkMode ? Qt.darker(surface, 1.18) : Qt.darker(surface, 1.03)
    readonly property color surfaceBright: darkMode ? Qt.lighter(surfaceElevated, 1.12) : surfaceElevated
    readonly property color primary: design.manualColors ? (darkMode ? design.primaryDark : design.primaryLight) : (accent)
    readonly property color secondary: design.manualColors ? (darkMode ? design.secondaryDark : design.secondaryLight) : (accentChoice === "auto" ? monetPalette.secondary : darkMode ? "#dfc0ff" : "#8554bf")
    readonly property color tertiary: design.manualColors ? (darkMode ? design.tertiaryDark : design.tertiaryLight) : (monetPalette.tertiary)
    readonly property color error: design.manualColors ? (darkMode ? design.errorDark : design.errorLight) : (darkMode ? "#ffb4ab" : "#a82d3b")
    readonly property color outline: design.manualColors ? (darkMode ? design.outlineDark : design.outlineLight) : (monetPalette.outline)
    readonly property color textPrimary: design.manualColors ? (darkMode ? design.textPrimaryDark : design.textPrimaryLight) : (monetPalette.textPrimary)
    readonly property color textSecondary: design.manualColors ? (darkMode ? design.textSecondaryDark : design.textSecondaryLight) : (monetPalette.textSecondary)
    readonly property color textDisabled: design.manualColors ? (darkMode ? design.textDisabledDark : design.textDisabledLight) : (monetPalette.textDisabled)
    readonly property color textOnPrimary: design.manualColors ? (darkMode ? design.textOnPrimaryDark : design.textOnPrimaryLight) : (accentChoice === "auto" ? monetPalette.onPrimary : darkMode ? "#152633" : "#ffffff")
    readonly property color iconTint: Qt.tint(textPrimary, Qt.rgba(primary.r, primary.g, primary.b, darkMode ? 0.36 : 0.34))
    readonly property color primaryContainer: design.manualColors ? (darkMode ? design.primaryContainerDark : design.primaryContainerLight) : (accentChoice === "auto" ? monetPalette.primaryContainer : Qt.tint(surface, Qt.rgba(primary.r, primary.g, primary.b, darkMode ? 0.22 : 0.14)))
    readonly property color surfaceVariant: monetPalette.secondaryContainer
    readonly property color warning: monetPalette.warning
    readonly property color success: monetPalette.success
    readonly property color shadow: monetPalette.shadow

    // Adaptive high-contrast tokens for translucent frosted-glass popups.
    // Automatically switch to light-on-dark ink when blurring over dark app windows in Light Mode.
    readonly property color glassSurface: glassDark ? (design.manualColors ? design.surfaceDark : glassMonetPalette.surface) : surface
    readonly property color glassSurfaceContainer: glassDark ? (design.manualColors ? design.surfaceContainerDark : glassMonetPalette.surfaceContainer) : surfaceContainer
    readonly property color glassSurfaceElevated: glassDark ? (glassBackdropDark && !darkMode ? "#1c1c22" : (design.manualColors ? design.surfaceElevatedDark : glassMonetPalette.surfaceElevated)) : surfaceElevated
    readonly property color glassPrimary: glassDark ? (design.manualColors ? design.primaryDark : glassAccent) : primary
    readonly property color glassPrimaryContainer: glassDark ? (accentChoice === "auto" ? glassMonetPalette.primaryContainer : Qt.tint(glassSurface, Qt.rgba(glassPrimary.r, glassPrimary.g, glassPrimary.b, 0.24))) : primaryContainer
    readonly property color glassTextPrimary: glassDark ? (glassBackdropDark && !darkMode ? "#f7f4f3" : (design.manualColors ? design.textPrimaryDark : glassMonetPalette.textPrimary)) : textPrimary
    readonly property color glassTextSecondary: glassDark ? (glassBackdropDark && !darkMode ? "#ddd5d3" : (design.manualColors ? design.textSecondaryDark : glassMonetPalette.textSecondary)) : textSecondary
    readonly property color glassTextDisabled: glassDark ? (design.manualColors ? design.textDisabledDark : glassMonetPalette.textDisabled) : textDisabled
    readonly property color glassTextOnPrimary: glassDark ? (accentChoice === "auto" ? glassMonetPalette.onPrimary : "#152633") : textOnPrimary
    readonly property color glassOutline: glassDark ? (design.manualColors ? design.outlineDark : glassMonetPalette.outline) : outline
    readonly property color glassIconTint: Qt.tint(glassTextPrimary, Qt.rgba(glassPrimary.r, glassPrimary.g, glassPrimary.b, glassDark ? 0.36 : 0.34))
    readonly property real outlineOpacity: 0.20
    readonly property real shadowOpacity: darkMode ? 0.30 : 0.14
    readonly property real mutedOpacity: 0.35
    readonly property real popupStartScale: 0.96
    readonly property real frostedSurfaceOpacity: darkMode ? 0.66 : 0.56
    readonly property real blurScaleLow: 0.25
    readonly property real blurScaleMedium: 0.50
    readonly property real blurScaleHigh: 0.75
    readonly property int blurTextureLimit: 1024
    readonly property color accentTeal: darkMode ? "#99d1c8" : "#22685d"
    readonly property color accentLilac: darkMode ? "#d6b8ed" : "#76518e"
    readonly property color accentApricot: darkMode ? "#efc29f" : "#885834"

    readonly property real surfaceOpacityLow: design.surfaceOpacityLow
    readonly property real surfaceOpacityMedium: design.surfaceOpacityMedium
    readonly property real surfaceOpacityHigh: design.surfaceOpacityHigh
    readonly property int radiusXS: design.radiusXS
    readonly property int radiusS: design.radiusS
    readonly property int radiusM: design.radiusM
    readonly property int radiusL: design.radiusL
    readonly property int radiusXL: design.radiusXL
    readonly property int radiusPill: design.radiusPill

    readonly property int space1: design.space1
    readonly property int space2: design.space2
    readonly property int space3: design.space3
    readonly property int space4: design.space4
    readonly property int space6: design.space6
    readonly property int space8: design.space8
    readonly property int space12: design.space12
    readonly property int space16: design.space16
    readonly property int space24: design.space24
    readonly property int space32: design.space32
    readonly property int space64: design.space64

    property string locale: "zh_CN"
    readonly property bool cjk: locale === "zh_CN"
    readonly property FontLoader glowRegular: FontLoader {
        source: Assets.root + "fonts/glow-sans/GlowSansSC-Normal-Regular.otf"
    }
    readonly property FontLoader glowMedium: FontLoader {
        source: Assets.root + "fonts/glow-sans/GlowSansSC-Normal-Medium.otf"
    }
    readonly property FontLoader googleSans: FontLoader {
        source: Assets.root + "fonts/google-sans-flex/GoogleSansFlex[ROND,opsz,slnt,wdth,wght].ttf"
    }
    readonly property string fontFamily: cjk ? (glowRegular.status === FontLoader.Ready ? glowRegular.name : "Noto Sans CJK SC") : (googleSans.status === FontLoader.Ready ? googleSans.name : "Sans Serif")
    readonly property font display: Qt.font({
        family: fontFamily,
        pixelSize: design.displaySize * textScale,
        weight: Font.DemiBold
    })
    readonly property font headline: Qt.font({
        family: fontFamily,
        pixelSize: design.headlineSize * textScale,
        weight: Font.DemiBold
    })
    readonly property font title: Qt.font({
        family: fontFamily,
        pixelSize: design.titleSize * textScale,
        weight: Font.Medium
    })
    readonly property font body: Qt.font({
        family: fontFamily,
        pixelSize: design.bodySize * textScale
    })
    readonly property font notificationHeading: Qt.font({
        family: fontFamily,
        pixelSize: (design.bodySize + 1) * textScale,
        weight: Font.DemiBold
    })
    readonly property font label: Qt.font({
        family: fontFamily,
        pixelSize: (design.labelSize + (cjk ? 1 : 0)) * textScale,
        weight: Font.Medium
    })
    readonly property font caption: Qt.font({
        family: fontFamily,
        pixelSize: (design.captionSize + (cjk ? 1 : 0)) * textScale
    })

    readonly property real motionScale: motionLevel === 3 ? 0.8 : motionLevel === 2 ? 1.2 : 1.0
    readonly property int motionFast: reducedMotion ? 0 : design.motionFastMs * motionScale
    // Reduced-motion presentation uses only a short finite opacity transition.
    readonly property int motionFade: design.motionFastMs
    readonly property int motionNormal: reducedMotion ? 0 : design.motionNormalMs * motionScale
    readonly property int motionSlow: reducedMotion ? 0 : design.motionSlowMs * motionScale
    readonly property int emphasized: Easing.InOutCubic
    readonly property int emphasizedDecelerate: Easing.OutCubic
    readonly property int emphasizedAccelerate: Easing.InCubic
    readonly property int standard: Easing.InOutQuad
    readonly property int springLike: Easing.OutBack

    // Damped-spring motion from the Material Expressive physics model. Each spring
    // is baked into a finite Bezier spline, so animations keep a fixed duration,
    // honour reduced motion and settle for the idle audit like every other token.
    function springCurve(dampingRatio: real, stiffness: real): var {
        const omega = Math.sqrt(stiffness);
        const zeta = Math.min(dampingRatio, 1.0);
        const decay = zeta * omega;
        const damped = omega * Math.sqrt(Math.max(1 - zeta * zeta, 0));
        const position = t => zeta < 1 ? 1 - Math.exp(-decay * t) * (Math.cos(damped * t) + decay / damped * Math.sin(damped * t)) : 1 - Math.exp(-omega * t) * (1 + omega * t);
        const velocity = t => zeta < 1 ? omega / Math.sqrt(1 - zeta * zeta) * Math.exp(-decay * t) * Math.sin(damped * t) : omega * omega * t * Math.exp(-omega * t);
        const envelope = t => zeta < 1 ? Math.exp(-decay * t) / Math.sqrt(1 - zeta * zeta) : Math.exp(-omega * t) * (1 + omega * t);
        let settle = 0.004;
        while (envelope(settle) > springSettleError && settle < 2)
            settle += 0.004;
        // QEasingCurve's BezierSpline preallocates ten segments and writes past
        // them without bounds checks (Qt 6.10/6.11), so never exceed springSegments.
        const segments = springSegments;
        const curve = [];
        for (let i = 1; i <= segments; ++i) {
            const start = (i - 1) / segments, end = i / segments, step = 1 / segments;
            const y0 = position(start * settle), d0 = velocity(start * settle) * settle;
            const y1 = i === segments ? 1 : position(end * settle);
            const d1 = i === segments ? 0 : velocity(end * settle) * settle;
            curve.push(start + step / 3, y0 + d0 * step / 3, end - step / 3, y1 - d1 * step / 3, end, y1);
        }
        return {
            duration: Math.round(settle * 1000),
            curve: curve
        };
    }
    function spring(dampingRatio: real, stiffness: real): var {
        const baked = springCurve(dampingRatio, stiffness);
        return {
            duration: reducedMotion ? 0 : Math.round(baked.duration * springSpeed),
            curve: baked.curve
        };
    }
    readonly property real springSettleError: 0.0008
    readonly property int springSegments: 10
    readonly property bool expressiveMotion: motionLevel === 2
    readonly property real springSpeed: motionLevel === 3 ? 0.8 : 1.0
    // Spatial springs move and resize. Keep production overshoot restrained: the
    // large 9% bounce of the old fast curve read as a jelly-like UI on controls.
    readonly property var springSpatialFast: expressiveMotion ? spring(0.72, 1500) : spring(0.9, 1400)
    readonly property var springSpatialMicro: expressiveMotion ? spring(0.80, 2200) : spring(0.94, 2600)
    readonly property var springHover: expressiveMotion ? spring(0.88, 1200) : spring(0.96, 1500)
    readonly property var springPopup: expressiveMotion ? spring(0.82, 480) : spring(0.94, 650)
    readonly property var springSpatial: expressiveMotion ? spring(0.8, 380) : spring(0.9, 700)
    readonly property var springSpatialSlow: expressiveMotion ? spring(0.8, 200) : spring(0.9, 300)
    // Effect springs drive colour and opacity and are always critically damped.
    readonly property var springEffectsFast: spring(1.0, 3800)
    readonly property var springEffects: spring(1.0, 1600)
    readonly property var springEffectsSlow: spring(1.0, 800)
    readonly property int springStagger: reducedMotion ? 0 : 40
    readonly property real pressScale: reducedMotion ? 1 : 0.975
    readonly property real hoverScale: reducedMotion ? 1 : 1.012
    readonly property real hoverLift: reducedMotion ? 0 : 1

    // Material tiers for the fusion study. Mica is a calm wallpaper-tinted base,
    // Acrylic a grained transient layer with an elevation rim, Glass a refracting
    // floating control. All sample only KLDE-owned wallpaper; see blur.md.
    readonly property var materials: ({
            "mica": {
                tint: surface,
                blurRadius: 20,
                tintOpacity: darkMode ? 0.54 : 0.46,
                saturation: 1.24,
                grain: 0.0,
                rim: 0.18,
                specular: 0.0,
                refraction: 0.0,
                edge: 0.0,
                dispersion: 0.0,
                shadow: 0
            },
            "acrylic": {
                tint: glassSurfaceElevated,
                blurRadius: 16,
                tintOpacity: darkMode ? 0.56 : (glassBackdropDark ? 0.56 : 0.56),
                saturation: 1.40,
                grain: 0.012,
                rim: 0.46,
                specular: 0.0,
                refraction: 0.0,
                edge: 0.0,
                dispersion: 0.0,
                shadow: 2
            },
            "glass": {
                tint: darkMode ? "#172030" : "#ffffff",
                blurRadius: 6,
                tintOpacity: darkMode ? 0.14 : 0.10,
                saturation: 1.32,
                grain: 0.0,
                rim: 0.72,
                specular: 1.0,
                refraction: 16.0,
                edge: 22.0,
                dispersion: 0.22,
                shadow: 1
            }
        })
    readonly property point materialLight: Qt.point(-0.45, -0.89)
    readonly property real glassPressScale: 0.97
    readonly property real expressivePressScale: 0.94
    readonly property real revealScale: 0.92
    readonly property int revealLift: space24
    readonly property int materialLabelWidth: 184
    readonly property int materialSpecimenWidth: 440
    readonly property int materialFlyoutWidth: 280
    readonly property int materialPanelHeight: 212
    readonly property int materialFlyoutHeight: 148
    readonly property int materialDockHeight: 76
    readonly property int materialMotionHeight: 84
    readonly property int materialMenuRow: 36
    readonly property int materialIndicatorWidth: 3
    readonly property int materialIndicatorHeight: 16
    readonly property int materialSwitchWidth: 52
    readonly property int materialSwitchHeight: 32
    readonly property int materialThumbOff: 16
    readonly property int materialThumbOn: 24
    readonly property int materialThumbPressed: 28
    readonly property int materialHoverLift: space4
    readonly property int elevationFlat: 0
    readonly property int elevationLow: design.elevationLow
    readonly property int elevationMedium: design.elevationMedium
    readonly property int elevationHigh: design.elevationHigh
    readonly property int blurNone: 0
    readonly property int blurLow: 8
    readonly property int blurMedium: 16
    readonly property int blurHigh: 24

    readonly property int iconS: 18
    readonly property int iconM: 24
    readonly property int iconL: 40
    readonly property int dockIcon: 42
    readonly property int dockItem: 56 * densityScale
    readonly property int dockHeight: design.dockHeight
    readonly property int controlHeight: 44 * densityScale
    readonly property int panelWidth: design.panelWidth
    readonly property int settingsWidth: 600
    readonly property int settingsHeight: 664
    readonly property int settingsCenterWidth: 1080
    readonly property int settingsCenterHeight: 800
    readonly property int settingsNavWidth: 248
    readonly property int sceneCardHeight: 112
    readonly property int sliderHeight: 52 * densityScale
    readonly property int toggleHeight: 84 * densityScale
    readonly property int toggleIcon: 44 * densityScale
    readonly property real densityScale: densityMode === 0 ? 1.12 : densityMode === 2 ? 0.92 : 1.0
    readonly property int ribbonHeight: densityMode === 0 ? 44 : 40
    readonly property int rowGap: densityMode === 0 ? space16 : densityMode === 2 ? space8 : space12
    readonly property FontLoader clockFace: FontLoader {
        source: Assets.root + "fonts/rubik/Rubik[wght].ttf"
    }
    readonly property string displayClockFont: clockFace.status === FontLoader.Ready ? clockFace.name : "Sans Serif"
    readonly property int displayClockWeight: Font.ExtraBold
    readonly property real displayClockTracking: -1 * textScale
    readonly property real displayClockDigitWidth: 0.64
    readonly property real displayClockColonWidth: 0.28
    readonly property int ambientClockSize: 224
    readonly property int workingClockSize: 56
    readonly property int ambientMediaThreshold: 420
    // Keep the lower media affordance out of the central clock's short-surface budget.
    readonly property int ambientMediaMinimumHeight: 520
    readonly property int ribbonGroupGap: densityMode === 2 ? space12 : space16
    readonly property int ribbonInnerGap: space1
    readonly property int ribbonJoinRadius: radiusXS
    readonly property int ribbonGroupPadding: space3
    readonly property int telemetryCellWidth: 84
    readonly property int telemetryCompactWidth: 68
    readonly property int telemetryIcon: 14
    readonly property int ribbonCondenseThreshold: 1500
    readonly property int ribbonFoldThreshold: 1160
    readonly property int telemetryCellHeight: 18
    readonly property int temporalWidth: 208
    readonly property int temporalHeight: 48
    readonly property int temporalCompactWidth: 160
    readonly property int temporalCompactHeight: 40
    readonly property int temporalExpandedWidth: 400
    readonly property int temporalExpandedHeight: 144
    readonly property int temporalFont: 28
    readonly property int temporalCompactFont: 23
    readonly property int temporalExpandedFont: 48
    readonly property int temporalCompactInset: 12
    readonly property int temporalInset: 16
    readonly property int temporalExpandedInset: 24
    readonly property real temporalOrbRatio: 0.40
    readonly property var temporalPalettes: ({
            "clear-morning": ["#aaa1dc", "#f5d7b4"],
            "cloudy-day": ["#8dc6eb", "#d9eff6"],
            "sunset": ["#8272b3", "#f3ae9d"],
            "rainy-evening": ["#526781", "#9aafbf"],
            "starry-night": ["#111b42", "#33476e"],
            "moonlit-night": ["#163f59", "#53858c"]
        })
    readonly property color temporalDayOrb: "#fff0bb"
    readonly property color temporalSunsetOrb: "#ffcd88"
    readonly property color temporalText: "#ffffff"
    readonly property color temporalEdge: "#507f94b6"
    readonly property color surfaceEdge: Qt.rgba(outline.r, outline.g, outline.b, outlineOpacity)
    readonly property int temporalStudyWidth: 1160
    readonly property int temporalStudyCardHeight: 144
    readonly property int ribbonBandHeight: Math.max(temporalHeight, ribbonHeight + ribbonGroupPadding * 2, telemetryCellHeight * 2 + space2 + ribbonGroupPadding * 2)
    readonly property int ribbonStackThreshold: 880
    readonly property real depthLow: 0.015
    readonly property real depthMedium: 0.025
    readonly property real depthHigh: 0.035
    readonly property real displayClockLineHeight: 1.14
    readonly property real displayClockColonDot: 0.085
    readonly property real displayClockColonGap: 0.18
    readonly property real wallpaperDim: 0.16
    readonly property int ribbonIcon: 22
    readonly property int ribbonPadding: densityMode === 2 ? space6 : space8
    readonly property int capsuleBorderWidth: 1
    readonly property int capsuleHorizontalPadding: space12
    readonly property int capsuleVerticalPadding: space4
    readonly property int capsuleIconSize: 22
    readonly property int capsuleIconTextGap: space3
    readonly property int weatherWidgetSize: 184
    readonly property int weatherWidgetPadding: 20
    readonly property int weatherIcon: 32
    readonly property font weatherTemperature: Qt.font({
        family: fontFamily,
        pixelSize: 40 * textScale,
        weight: Font.DemiBold
    })
    readonly property int lockScreenEdgeMargin: 48
    readonly property int lockScreenContentWidth: 360
    readonly property int compactToggleHeight: 68
    readonly property int compactSliderHeight: 40 * densityScale
    readonly property int launcherWidth: design.launcherWidth
    readonly property int launcherHeight: design.launcherHeight
    readonly property int launcherGridMinimumCell: 112
    readonly property int launcherGridCellHeight: 100
    readonly property int launcherRow: 64 * densityScale
    readonly property int widgetSize: 224
    readonly property int desktopMargin: 28
    readonly property int blurSampleWidth: 320
    readonly property int blurSampleHeight: 180
    readonly property int previewWidth: 1440
    readonly property int previewHeight: 900
    readonly property int previewMinimumWidth: 640
    readonly property int previewMinimumHeight: 640
}
