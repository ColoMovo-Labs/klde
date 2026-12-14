const page = document.documentElement;
const topBar = document.querySelector(".top-bar");
const motionPreference = matchMedia("(prefers-reduced-motion: reduce)");
const mobileQuery = matchMedia("(max-width: 720px)");
const finePointer = matchMedia("(pointer: fine)");
const arch = document.querySelector(".architecture-transition");
const target = arch?.querySelector(".arch-target");
const monitorRunway = document.getElementById("features");
const monitorSlides = [...document.querySelectorAll(".scene-slide")];
const monitorTabs = [...document.querySelectorAll("[data-monitor-tab]")];
const monitorCaption = document.getElementById("monitor-caption");
const monitorControlGroups = [...document.querySelectorAll("[data-scene-controls]")];
const parallaxStages = [...document.querySelectorAll("[data-parallax-stage]")];
const navLinks = [...document.querySelectorAll("nav a[data-nav]")];
const flyIns = document.querySelectorAll(".collage-stage .piece");
const collageStage = document.getElementById("collage-stage");
const reveals = [...document.querySelectorAll(".monitor-runway, .story-swap, .plugin")];

let revealObserver;
let intro;
let pendingFrame;
let cardTimer;
let settleTimer;
let titleTimer;
let splashTimer;
let loadHandled = false;
let activeSlideIndex = 0;

const monitorCaptions = [
  "第一次登录，从 Hello, owo 设置外观、输入法和窗口布局。常用应用放在 Dock，最小化的窗口也能从这里打开。",
  "同一片雪山有昼夜两副颜色。雪山后方的景深时钟随本机时间实时走动，壁纸与时序胶囊皆可分别调整。",
  "每个工作区可在浮动与平铺间随时切换，最小化的窗口点一下 Dock 就回来。"
];

const clamp = (value, min = 0, max = 1) => Math.min(max, Math.max(min, value));
const smoothstep = (value) => value * value * (3 - 2 * value);
const easeOutCubic = (value) => 1 - Math.pow(1 - value, 3);

flyIns.forEach((item, index) => {
  item.style.setProperty("--order", index);
  const depth = Number(item.dataset.depth || 1);
  item.style.setProperty("--depth", depth);
});

/* 1. Subtle pointer depth drift on Hero Collage + frost cursor sheen on cards */
if (finePointer.matches) {
  if (collageStage && !motionPreference.matches) {
    collageStage.addEventListener("pointermove", (e) => {
      if (mobileQuery.matches) return;
      const rect = collageStage.getBoundingClientRect();
      const nx = ((e.clientX - rect.left) / rect.width - 0.5) * 2;
      const ny = ((e.clientY - rect.top) / rect.height - 0.5) * 2;
      collageStage.style.setProperty("--px", `${(-nx * 6.5).toFixed(2)}px`);
      collageStage.style.setProperty("--py", `${(-ny * 4.5).toFixed(2)}px`);
    });
    collageStage.addEventListener("pointerleave", () => {
      collageStage.style.setProperty("--px", "0px");
      collageStage.style.setProperty("--py", "0px");
    });
  }
  document.querySelectorAll("[data-sheen]").forEach((card) => {
    card.addEventListener("pointermove", (e) => {
      const rect = card.getBoundingClientRect();
      card.style.setProperty("--mx", `${(e.clientX - rect.left).toFixed(1)}px`);
      card.style.setProperty("--my", `${(e.clientY - rect.top).toFixed(1)}px`);
    });
  });
}

/* 2. Full-site Light / Dark theme controller (Hero capsules + Header button + Monitor chin) + Mascot greeting */
const heroCover = document.getElementById("hero-cover");
const heroSettingsImg = document.getElementById("hero-settings-img");
const siteThemeBtn = document.getElementById("site-theme-btn");
const heroModeBtns = [...document.querySelectorAll("[data-hero-mode]")];
const heroMascotBtn = document.getElementById("hero-mascot-btn");
const heroMascotImg = document.getElementById("hero-mascot-img");
const mascotToast = document.getElementById("mascot-toast");
const heroMascotCycle = [
  "scene-assets/mascot-badge.webp?v=14",
  "scene-assets/mascot-welcome.webp?v=14",
  "scene-assets/mascot-night.webp?v=14"
];
let mascotToastTimer;
let mascotLineIndex = 0;
const mascotDayLines = [
  "欢迎来到云霜～",
  "让我们开始接下来的旅行吧～",
  "点上方 22:40 看看全站雪夜模式 ❄"
];
const mascotNightLines = [
  "全站雪夜模式已开启 ❄",
  "晚安，星空下的雪山也很安静～",
  "点 15:21 可以回到晴朗早晨 ☀"
];

function showMascotToast(text) {
  if (!mascotToast) return;
  mascotToast.textContent = text;
  mascotToast.classList.add("is-visible");
  window.clearTimeout(mascotToastTimer);
  mascotToastTimer = window.setTimeout(() => mascotToast.classList.remove("is-visible"), 2600);
}

function boopMascot(customLine) {
  if (!heroMascotBtn) return;
  heroMascotBtn.classList.remove("is-boop");
  void heroMascotBtn.offsetWidth;
  heroMascotBtn.classList.add("is-boop");
  const isNight = page.dataset.theme === "dark";
  const pool = isNight ? mascotNightLines : mascotDayLines;
  const idx = mascotLineIndex++;
  if (heroMascotImg) heroMascotImg.src = heroMascotCycle[idx % heroMascotCycle.length];
  const line = customLine || pool[idx % pool.length];
  showMascotToast(line);
}

function setSiteTheme(mode, notify = true) {
  const isNight = mode === "night" || mode === "dark";
  page.dataset.theme = isNight ? "dark" : "light";
  if (heroCover) heroCover.dataset.heroTheme = isNight ? "night" : "day";
  if (heroSettingsImg) {
    heroSettingsImg.src = isNight ? "scene-assets/settings.png" : "scene-assets/settings-light.webp";
  }
  heroModeBtns.forEach((btn) => {
    const active = btn.dataset.heroMode === (isNight ? "night" : "day");
    btn.classList.toggle("is-active", active);
    btn.setAttribute("aria-pressed", String(active));
  });
  if (siteThemeBtn) {
    siteThemeBtn.setAttribute("aria-pressed", String(isNight));
    siteThemeBtn.textContent = isNight ? "☀ 晴昼" : "☾ 雪夜";
  }
  if (notify) {
    showMascotToast(isNight ? "全站雪夜模式已开启 ❄" : "早安，晴昼云霜 ☀");
  }
}
heroModeBtns.forEach((btn) => {
  btn.addEventListener("click", () => setSiteTheme(btn.dataset.heroMode, true));
});
siteThemeBtn?.addEventListener("click", () => {
  setSiteTheme(page.dataset.theme === "dark" ? "day" : "night", false);
});
heroMascotBtn?.addEventListener("click", () => boopMascot());

/* 3. Semi-skeuomorphic Monitor Showcase slide controller */
function setMonitorSlide(index) {
  const clamped = clamp(index, 0, monitorSlides.length - 1);
  if (clamped === activeSlideIndex && monitorSlides[clamped]?.classList.contains("is-active")) return;
  activeSlideIndex = clamped;
  monitorSlides.forEach((slide, i) => {
    slide.classList.toggle("is-active", i === clamped);
  });
  monitorTabs.forEach((tab, i) => {
    tab.setAttribute("aria-selected", String(i === clamped));
  });
  if (monitorCaption && monitorCaptions[clamped]) {
    monitorCaption.textContent = monitorCaptions[clamped];
  }
  monitorControlGroups.forEach((group) => {
    group.hidden = Number(group.dataset.sceneControls) !== clamped;
  });
}

monitorTabs.forEach((tab) => {
  tab.addEventListener("click", () => {
    const targetIdx = Number(tab.dataset.monitorTab);
    setMonitorSlide(targetIdx);
    monitorRunway?.classList.add("in-view");
    if (monitorRunway?.hasAttribute("data-monitor-sticky") && !mobileQuery.matches) {
      const runwayTop = monitorRunway.offsetTop - 58;
      const travel = Math.max(0, monitorRunway.offsetHeight - (innerHeight - 58));
      const stops = [0.06, 0.5, 0.94];
      const targetY = runwayTop + travel * stops[targetIdx];
      window.scrollTo({ top: targetY, behavior: motionPreference.matches ? "auto" : "smooth" });
    }
  });
});

/* 4. Live Depth Clock in Slide 1 */
const clockH = document.getElementById("clock-h");
const clockM = document.getElementById("clock-m");
function syncDepthClock() {
  if (!clockH || !clockM) return;
  const now = new Date();
  clockH.textContent = String(now.getHours()).padStart(2, "0");
  clockM.textContent = String(now.getMinutes()).padStart(2, "0");
}
syncDepthClock();
window.setInterval(syncDepthClock, 15000);

/* 5. Slide 1 interactive Day <-> Night alpine crossfade */
const sceneDayNight = document.getElementById("scene-daynight");
const cycleBtns = [...document.querySelectorAll("[data-cycle]")];
function setSceneCycle(mode) {
  if (!sceneDayNight) return;
  const isNight = mode === "night";
  sceneDayNight.classList.toggle("is-night", isNight);
  sceneDayNight.classList.toggle("night", isNight);
  sceneDayNight.classList.toggle("day", !isNight);
  cycleBtns.forEach((btn) => btn.setAttribute("aria-pressed", String(btn.dataset.cycle === mode)));
}
cycleBtns.forEach((btn) => {
  btn.addEventListener("click", () => setSceneCycle(btn.dataset.cycle));
});

/* 6. Slide 2 interactive Tiled <-> Floating + Dock minimize/restore */
const sceneWorkspace = document.getElementById("scene-workspace");
const layoutBtns = [...document.querySelectorAll("[data-layout]")];
const btnMinimize = document.getElementById("btn-minimize");
const demoDock = document.getElementById("demo-dock");
const workspaceChip = document.getElementById("workspace-chip");
let workspaceLayout = "tiled";
let terminalMinimized = false;

function syncWorkspaceUI() {
  if (!sceneWorkspace) return;
  sceneWorkspace.classList.toggle("is-floating", workspaceLayout === "floating");
  sceneWorkspace.classList.toggle("is-minimized", terminalMinimized);
  layoutBtns.forEach((btn) => btn.setAttribute("aria-pressed", String(btn.dataset.layout === workspaceLayout)));
  if (btnMinimize) {
    btnMinimize.setAttribute("aria-pressed", String(terminalMinimized));
    btnMinimize.textContent = terminalMinimized ? "从 Dock 还原终端" : "最小化终端";
  }
  if (workspaceChip) {
    const modeLabel = workspaceLayout === "tiled" ? "平铺布局" : "浮动布局";
    workspaceChip.textContent = terminalMinimized ? `${modeLabel} · 终端已收至 Dock` : `当前：${modeLabel}`;
  }
}
layoutBtns.forEach((btn) => {
  btn.addEventListener("click", () => {
    workspaceLayout = btn.dataset.layout;
    syncWorkspaceUI();
  });
});
function toggleMinimizeTerminal() {
  terminalMinimized = !terminalMinimized;
  syncWorkspaceUI();
  if (demoDock) {
    demoDock.classList.remove("is-pulsing");
    void demoDock.offsetWidth;
    demoDock.classList.add("is-pulsing");
  }
}
btnMinimize?.addEventListener("click", toggleMinimizeTerminal);
demoDock?.addEventListener("click", toggleMinimizeTerminal);

/* 7. Interactive architecture layer pills */
const archNote = document.getElementById("arch-note");
const archPills = [...document.querySelectorAll(".arch-pill")];
function activateArchPill(pill) {
  archPills.forEach((btn) => btn.classList.toggle("is-active", btn === pill));
  if (archNote && pill.dataset.note) archNote.textContent = pill.dataset.note;
}
if (archPills.length) {
  activateArchPill(archPills[0]);
  archPills.forEach((pill) => {
    pill.addEventListener("click", () => activateArchPill(pill));
    pill.addEventListener("mouseenter", () => activateArchPill(pill));
    pill.addEventListener("focus", () => activateArchPill(pill));
  });
}

/* 8. Interactive Kemono / Standard Chinese tone preview (synced with mascot sticker & bubble) */
const toneQuotes = {
  cute: "「让我们开始接下来的旅行吧～」",
  standard: "「欢迎使用 owoDE，开始设置你的桌面。」"
};
const toneStickers = {
  cute: "scene-assets/mascot-welcome.webp?v=14",
  standard: "scene-assets/mascot-pout.webp?v=14"
};
const toneQuoteEl = document.getElementById("tone-quote");
const welcomeBubbleEl = document.getElementById("welcome-bubble");
const welcomeMascotImg = document.getElementById("welcome-mascot-img");
const toneBtns = [...document.querySelectorAll(".tone-btn")];
toneBtns.forEach((btn) => {
  btn.addEventListener("click", () => {
    const mode = btn.dataset.tone;
    if (!mode || !toneQuotes[mode]) return;
    toneBtns.forEach((b) => b.setAttribute("aria-pressed", String(b === btn)));
    toneQuoteEl?.classList.add("is-switching");
    welcomeBubbleEl?.classList.add("is-switching");
    welcomeMascotImg?.classList.add("is-switching");
    window.setTimeout(() => {
      if (toneQuoteEl) {
        toneQuoteEl.textContent = toneQuotes[mode];
        toneQuoteEl.classList.remove("is-switching");
      }
      if (welcomeBubbleEl) {
        welcomeBubbleEl.textContent = toneQuotes[mode];
        welcomeBubbleEl.classList.remove("is-switching");
      }
      if (welcomeMascotImg && toneStickers[mode]) {
        welcomeMascotImg.src = toneStickers[mode];
        welcomeMascotImg.classList.remove("is-switching");
      }
    }, 130);
  });
});

/* 9. Release Install CLI Switcher + One-click Copy */
const installPresets = {
  debian: {
    cmd: [
      "unzip owoDE-0.0.1-Alpha-YunShuang-Debian13-amd64.zip -d owode-debian && cd owode-debian",
      "sha256sum -c SHA256SUMS",
      "sudo apt install ./klde-shell-preview_0.1.0-1_amd64.deb ./owode-session_0.1.0-1_all.deb"
    ].join("\n"),
    noteHtml: "恢复原桌面可在登录界面直接切回；卸载登录项：<code>sudo apt remove owode-session</code>",
    shaShort: "ZIP SHA-256: 1eb098ff…a0df33d",
    shaFull: "1eb098ffbe7a5614a1616f08cc8bfb117ce47ac67f3e12f1d2c4a58b6a0df33d  owoDE-0.0.1-Alpha-YunShuang-Debian13-amd64.zip"
  },
  fedora: {
    cmd: [
      "unzip owoDE-0.0.1-Alpha-YunShuang-Fedora45-x86_64.zip -d owode-fedora && cd owode-fedora",
      "sha256sum -c SHA256SUMS",
      "sudo dnf --setopt=localpkg_gpgcheck=False install ./klde-shell-preview-*.rpm ./owode-session-*.rpm"
    ].join("\n"),
    noteHtml: "Alpha RPM 尚未签名，该选项仅影响本次安装；卸载登录项：<code>sudo dnf remove owode-session</code>",
    shaShort: "ZIP SHA-256: 514b6495…da048bd",
    shaFull: "514b6495d16483b32f8331e49c6103ad3c5c358d13c47e52f22e2c7d6da048bd  owoDE-0.0.1-Alpha-YunShuang-Fedora45-x86_64.zip"
  }
};
let activeDistro = "debian";
const cliCode = document.getElementById("cli-code");
const cliNote = document.getElementById("cli-note");
const cliShaShort = document.getElementById("cli-sha-short");
const cliTabs = [...document.querySelectorAll("[data-cli]")];
const distroCards = [...document.querySelectorAll("[data-distro-card]")];
const copyCmdBtn = document.getElementById("copy-cmd-btn");
const copyShaBtn = document.getElementById("copy-sha-btn");

function selectDistro(distro) {
  if (!installPresets[distro]) return;
  activeDistro = distro;
  const preset = installPresets[distro];
  if (cliCode) cliCode.textContent = preset.cmd;
  if (cliNote) cliNote.innerHTML = preset.noteHtml;
  if (cliShaShort) cliShaShort.textContent = preset.shaShort;
  cliTabs.forEach((t) => t.setAttribute("aria-selected", String(t.dataset.cli === distro)));
  distroCards.forEach((c) => c.classList.toggle("is-selected", c.dataset.distroCard === distro));
}
cliTabs.forEach((tab) => tab.addEventListener("click", () => selectDistro(tab.dataset.cli)));
distroCards.forEach((card) => card.addEventListener("mouseenter", () => selectDistro(card.dataset.distroCard)));
document.querySelectorAll("[data-select-distro]").forEach((link) => {
  link.addEventListener("click", () => selectDistro(link.dataset.selectDistro));
});

async function copyTextWithFeedback(text, button, doneLabel) {
  const original = button.textContent;
  try {
    if (navigator.clipboard?.writeText) {
      await navigator.clipboard.writeText(text);
    } else {
      const area = document.createElement("textarea");
      area.value = text;
      area.style.position = "fixed";
      area.style.opacity = "0";
      document.body.appendChild(area);
      area.select();
      document.execCommand("copy");
      area.remove();
    }
    button.textContent = doneLabel;
    button.classList.add("is-copied");
    window.setTimeout(() => {
      button.textContent = original;
      button.classList.remove("is-copied");
    }, 1500);
  } catch {
    button.textContent = "请手动复制";
    window.setTimeout(() => {
      button.textContent = original;
    }, 1500);
  }
}
copyCmdBtn?.addEventListener("click", () => copyTextWithFeedback(installPresets[activeDistro].cmd, copyCmdBtn, "已复制 ✓"));
copyShaBtn?.addEventListener("click", () => copyTextWithFeedback(installPresets[activeDistro].shaFull, copyShaBtn, "已复制 ✓"));

/* 10. Intro, Hero fly-in, Monitor scroll morph & sticky scenes, Architecture transition */
function showCards() {
  page.classList.add("cards-shown");
  window.clearTimeout(cardTimer);
  settleTimer = window.setTimeout(() => page.classList.add("cards-settled"), 1150);
}

function finishIntro() {
  intro?.remove();
  intro = null;
  window.clearTimeout(splashTimer);
}

function showIntro() {
  const template = document.getElementById("intro-art");
  if (!template) return;
  intro = template.content.firstElementChild.cloneNode(true);
  document.body.prepend(intro);
  intro.addEventListener("animationend", (event) => {
    if (event.target === intro && event.animationName === "intro-exit") finishIntro();
  });
  splashTimer = window.setTimeout(finishIntro, 580);
}

/* Cached layout metrics — refreshed ONLY on init & resize so scroll loop does ZERO forced reflows */
const metrics = {
  maxScroll: 1,
  viewW: 1440,
  viewH: 900,
  featuresTop: 0,
  featuresH: 0,
  detailsTop: 0,
  archTop: 0,
  archH: 0,
  targetLeft: 0,
  targetStickyTop: 0,
  targetW: 0,
  targetH: 0,
  expShiftX: 0,
  expShiftY: 0,
  expScale: 1
};

function measureLayout() {
  const sy = window.scrollY;
  metrics.viewW = document.documentElement.clientWidth;
  metrics.viewH = window.innerHeight;
  metrics.maxScroll = Math.max(1, document.documentElement.scrollHeight - metrics.viewH);

  if (monitorRunway) {
    const r = monitorRunway.getBoundingClientRect();
    metrics.featuresTop = r.top + sy;
    metrics.featuresH = r.height;
  }
  if (arch) {
    const ar = arch.getBoundingClientRect();
    metrics.archTop = ar.top + sy;
    metrics.archH = ar.height;
    metrics.detailsTop = metrics.archTop;

    const runway = arch.querySelector(".arch-runway");
    if (runway && target) {
      const rr = runway.getBoundingClientRect();
      const tr = target.getBoundingClientRect();
      metrics.targetLeft = tr.left;
      metrics.targetStickyTop = tr.top - rr.top;
      metrics.targetW = tr.width;
      metrics.targetH = tr.height;

      if (metrics.targetW > 0 && metrics.targetH > 0) {
        const topSafe = 74;
        const availH = Math.max(260, metrics.viewH - topSafe - 38);
        const expW = Math.min(metrics.viewW - 96, availH * 1.48, 1140);
        const expH = (expW * metrics.targetH) / metrics.targetW;
        const centeredY = topSafe + (availH - expH) * 0.5;
        metrics.expShiftX = (metrics.viewW - expW) * 0.5 - metrics.targetLeft;
        metrics.expShiftY = centeredY - metrics.targetStickyTop;
        metrics.expScale = expW / metrics.targetW;
      }
    }
  }
}

let lastNavActive = "";
let lastHasScrolled = false;
let archSettledState = -1; // -1 unknown, 0 expanded, 1 animating, 2 settled

function updateScrollVisuals() {
  pendingFrame = undefined;
  const sy = window.scrollY;
  const vh = metrics.viewH;

  /* 1. Progress bar & sticky header state (zero layout reads!) */
  const scrollRatio = clamp(sy / metrics.maxScroll);
  page.style.setProperty("--scroll-progress", scrollRatio.toFixed(4));
  const scrolled = sy > 12;
  if (scrolled !== lastHasScrolled) {
    lastHasScrolled = scrolled;
    page.classList.toggle("has-scrolled", scrolled);
    topBar?.classList.toggle("is-scrolled", scrolled);
  }

  /* 2. Active nav highlight using cached offsets */
  const probeY = sy + vh * 0.32;
  let activeId = "";
  if (metrics.detailsTop > 0 && metrics.detailsTop <= probeY) activeId = "details";
  else if (metrics.featuresTop > 0 && metrics.featuresTop <= probeY) activeId = "features";
  if (activeId !== lastNavActive) {
    lastNavActive = activeId;
    navLinks.forEach((link) => link.classList.toggle("is-active", link.dataset.nav === activeId));
  }

  if (!page.hasAttribute("data-scroll-effects") || mobileQuery.matches) return;

  /* 3. Semi-skeuomorphic Monitor entry morph & sticky 3-scene progression */
  if (monitorRunway && monitorRunway.hasAttribute("data-monitor-sticky") && metrics.featuresH > 0) {
    const rectTop = metrics.featuresTop - sy;
    const rectBottom = rectTop + metrics.featuresH;
    if (rectTop <= vh + 40 && rectBottom >= -40) {
      const stickTop = 58;
      const travel = Math.max(1, metrics.featuresH - (vh - stickTop));
      const entryProgress = easeOutCubic(clamp((vh - rectTop) / (vh * 0.72)));
      const scale = 1.045 - 0.045 * entryProgress;
      const monY = 22 * (1 - entryProgress);
      const standAlpha = smoothstep(clamp((entryProgress - 0.42) / 0.58));
      const standY = 12 * (1 - standAlpha);

      monitorRunway.style.setProperty("--mon-scale", scale.toFixed(4));
      monitorRunway.style.setProperty("--mon-y", `${monY.toFixed(1)}px`);
      monitorRunway.style.setProperty("--stand-alpha", standAlpha.toFixed(3));
      monitorRunway.style.setProperty("--stand-y", `${standY.toFixed(1)}px`);

      const runwayProgress = clamp((stickTop - rectTop) / travel);
      const targetSlide = runwayProgress < 0.34 ? 0 : runwayProgress < 0.68 ? 1 : 2;
      setMonitorSlide(targetSlide);

      /* Update depth parallax ONLY on the currently visible slide */
      const activeStage = parallaxStages[targetSlide];
      if (activeStage) {
        const localPhase = ((runwayProgress * 3) % 1) * 2 - 1;
        activeStage.style.setProperty("--parallax", clamp(localPhase * 0.5, -1, 1).toFixed(3));
      }
    }
  }

  /* 4. Sticky architecture shrink transition — pure GPU transform from cached sticky geometry */
  if (!arch || !arch.hasAttribute("data-shrink") || metrics.targetW <= 0) return;
  const archRectTop = metrics.archTop - sy;
  const archRectBottom = archRectTop + metrics.archH;
  const runwayLength = Math.max(1, metrics.archH - vh);

  if (archRectTop >= 0) {
    /* Waiting to stick: hold smoothly in centered expanded position inside .arch-runway (NO jumping!) */
    if (archSettledState !== 0) {
      archSettledState = 0;
      arch.style.setProperty("--shift-x", `${metrics.expShiftX.toFixed(1)}px`);
      arch.style.setProperty("--shift-y", `${metrics.expShiftY.toFixed(1)}px`);
      arch.style.setProperty("--desktop-scale", metrics.expScale.toFixed(4));
      arch.style.setProperty("--arch-copy", "0");
      arch.style.setProperty("--arch-y", "22px");
      arch.style.setProperty("--arch-stack", "0");
      arch.style.setProperty("--arch-stack-y", "14px");
    }
    return;
  }

  if (archRectBottom < -40) {
    if (archSettledState !== 2) {
      archSettledState = 2;
      arch.style.setProperty("--shift-x", "0px");
      arch.style.setProperty("--shift-y", "0px");
      arch.style.setProperty("--desktop-scale", "1");
      arch.style.setProperty("--arch-copy", "1");
      arch.style.setProperty("--arch-y", "0px");
      arch.style.setProperty("--arch-stack", "1");
      arch.style.setProperty("--arch-stack-y", "0px");
    }
    return;
  }

  archSettledState = 1;
  const progress = clamp(-archRectTop / runwayLength);
  const shrink = 1 - easeOutCubic(clamp(progress / 0.62));
  const shiftX = metrics.expShiftX * shrink;
  const shiftY = metrics.expShiftY * shrink;
  const scale = 1 + (metrics.expScale - 1) * shrink;

  const copy = smoothstep(clamp((progress - 0.45) / 0.35));
  const stack = smoothstep(clamp((progress - 0.56) / 0.32));

  arch.style.setProperty("--shift-x", `${shiftX.toFixed(1)}px`);
  arch.style.setProperty("--shift-y", `${shiftY.toFixed(1)}px`);
  arch.style.setProperty("--desktop-scale", scale.toFixed(4));
  arch.style.setProperty("--arch-copy", copy.toFixed(3));
  arch.style.setProperty("--arch-y", `${(22 * (1 - copy)).toFixed(1)}px`);
  arch.style.setProperty("--arch-stack", stack.toFixed(3));
  arch.style.setProperty("--arch-stack-y", `${(14 * (1 - stack)).toFixed(1)}px`);
}

function scheduleFrame() {
  if (pendingFrame === undefined) pendingFrame = requestAnimationFrame(updateScrollVisuals);
}

function onScroll() {
  if (scrollY > 10) showCards();
  scheduleFrame();
}

function syncStickyModes() {
  if (motionPreference.matches) {
    arch?.removeAttribute("data-shrink");
    monitorRunway?.removeAttribute("data-monitor-sticky");
    return;
  }
  if (mobileQuery.matches) {
    arch?.removeAttribute("data-shrink");
    monitorRunway?.removeAttribute("data-monitor-sticky");
  } else {
    arch?.setAttribute("data-shrink", "");
    monitorRunway?.setAttribute("data-monitor-sticky", "");
  }
}

function configureMotion() {
  if (motionPreference.matches) {
    loadHandled = true;
    page.removeAttribute("data-scroll-effects");
    syncStickyModes();
    revealObserver?.disconnect();
    finishIntro();
    window.clearTimeout(titleTimer);
    window.clearTimeout(cardTimer);
    window.clearTimeout(settleTimer);
    monitorRunway?.classList.add("in-view");
    return;
  }

  page.setAttribute("data-scroll-effects", "");
  syncStickyModes();

  if (!loadHandled && !location.hash && scrollY < 16) {
    showIntro();
    /* Title reveals first; scattered pieces fly in on first scroll or after 1.25s */
    titleTimer = window.setTimeout(() => page.classList.add("title-shown"), 460);
    cardTimer = window.setTimeout(showCards, 1250);
  } else {
    page.classList.add("title-shown");
    showCards();
    page.classList.add("cards-settled");
  }
  loadHandled = true;

  revealObserver?.disconnect();
  if ("IntersectionObserver" in window) {
    revealObserver = new IntersectionObserver(
      (entries) => {
        for (const { isIntersecting, target: section } of entries) {
          if (!isIntersecting) continue;
          section.classList.add("in-view");
          revealObserver.unobserve(section);
        }
      },
      { rootMargin: "0px 0px -8% 0px", threshold: 0.06 }
    );
    reveals.forEach((section) => revealObserver.observe(section));
  } else {
    reveals.forEach((section) => section.classList.add("in-view"));
  }
  measureLayout();
  scheduleFrame();
}

window.addEventListener("scroll", onScroll, { passive: true });
window.addEventListener("resize", () => {
  syncStickyModes();
  archSettledState = -1;
  measureLayout();
  scheduleFrame();
}, { passive: true });
window.addEventListener("load", () => {
  archSettledState = -1;
  measureLayout();
  scheduleFrame();
}, { once: true });
motionPreference.addEventListener("change", configureMotion);
configureMotion();
