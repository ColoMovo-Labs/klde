# Native materials, maximization and legacy DPI — 2026-11-15

The existing Ribbon, Temporal Capsule, Dock and popup geometry are retained.

Native tiered Surface materials request rounded KWin blur regions through public KF6 KWindowEffects. Regions on one QQuickWindow are coalesced; unchanged requests are not resubmitted. If unavailable, one frozen full-output wallpaper texture per QQuickWindow uses the existing shared bounded CPU wallpaper cache. Text and telemetry do not capture or blur the background. No periodic background refresh or cross-window texture ownership is introduced. Existing transparency, quality and power scene settings control both paths. Off is opaque. Temporal Capsule artwork is unchanged.

Shadows now contain only the blurred shadow mask, avoiding an opaque source under transparent materials. Explicit source/effect geometry bindings preserve the prior popup resize fix.

Tiling respects maximizeMode and excludes hidden, transient and nonresizable helper windows. A restored window rejoins the selected layout. Native scale also publishes Xft.dpi through xrdb -merge, follows KWin's common XWayland scale and honors XwaylandClientsScale=false; apply and rollback update the legacy DPI without global toolkit scale variables.

Actual CNB validation: Debian 13, Qt 6.8.2, KWin 6.3.6, private Wayland session, Qt Quick OpenGL through software rendering. Native CMake/Ninja build completed. display-scaling (10/10), backend-contracts and ribbon-wallpaper-cache passed. NativeSessionTest passed 9/9 including initialization and cleanup: classic/scrolling maximization survives reflows and restores to tiling; Dock restore/focus remains covered. Tray, Quick Settings and notifications passed 24 light/dark dynamic-height alpha checks. Off/restore, actual CLI protocol and clean shutdown passed. Native CLI screenshots show cached wallpaper blur through Quick Settings and Dock.

The cloud KWin uses QPainter because no DRM render device is present. Wallpaper fallback is the path actually rendered here. Cross-application compositor blur and hardware GPU performance remain unmeasured. The conditional real-client checkerboard test is available for GPU-equipped isolated runs with OWODE_EXPECT_COMPOSITOR_BLUR=1.

Evidence outside Git: outputs/full-blur-20261115/accepted, including native-main.png, popup-background-light-quick-settings.png, native-classic-maximized.png, native-scrolling-maximized.png, native-glass.json, popup-alpha-geometry.json and native-tests.xml. This is CNB validation, not a hosted CircleCI run.
