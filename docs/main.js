(function () {
  const REPO = "cifertech/nrfbox";
  const REPO_API = `https://api.github.com/repos/${REPO}`;

  // Through v2.7.2 = Classic ESP32 + OLED. After that = C5 + TFT.
  const CLASSIC_LAST_VERSION = "2.7.2";

  const BOARD_CONFIG = {
    c5: {
      prefix: "nRFBox-c5",
      manifestName: "nRFBox C5",
      chipFamily: "ESP32-C5",
      fallbackVersion: "2.8.0",
      // From v2.8.0 onward, generic nRFBox-vX.Y.Z-merged.bin is the C5 image.
      aliases: (v) =>
        cmpSemver(v, CLASSIC_LAST_VERSION) > 0 ? [`nRFBox-v${v}-merged.bin`] : [],
      tipBoard:
        "<strong>C5 / TFT:</strong> flash with chip <code>esp32c5</code>.",
      tipPort:
        "Use the <strong>UART / USB-Serial</strong> port on ESP32-C5 (not native USB-JTAG).",
    },
    oled: {
      prefix: "nRFBox-oled",
      manifestName: "nRFBox Classic",
      chipFamily: "ESP32",
      fallbackVersion: CLASSIC_LAST_VERSION,
      // Historic Arduino export name used on classic releases.
      extraNames: ["nRFBox_V2.ino.node32s.bin"],
      // Through v2.7.2, generic merged bins belong to the OLED line.
      aliases: (v) =>
        cmpSemver(v, CLASSIC_LAST_VERSION) <= 0
          ? [`nRFBox-esp32-v${v}-merged.bin`, `nRFBox-v${v}-merged.bin`]
          : [`nRFBox-esp32-v${v}-merged.bin`],
      tipBoard:
        "<strong>Classic / OLED:</strong> flash with chip <code>esp32</code>.",
      tipPort:
        "Use the <strong>CP2102 USB</strong> port on the classic ESP32 board.",
    },
  };

  let latestVersion = "2.8.0";
  let releaseHtmlUrl = `https://github.com/${REPO}/releases`;

  /** Per-board release snapshot after sync. */
  let boardReleases = {
    c5: { version: "2.8.0", htmlUrl: releaseHtmlUrl, assets: {} },
    oled: { version: CLASSIC_LAST_VERSION, htmlUrl: releaseHtmlUrl, assets: {} },
  };

  let manifestBlobUrl = null;
  let firmwareReady = false;

  const yearEl = document.getElementById("year");
  if (yearEl) yearEl.textContent = String(new Date().getFullYear());

  function cmpSemver(a, b) {
    const pa = String(a).replace(/^v/i, "").split(".").map((n) => parseInt(n, 10) || 0);
    const pb = String(b).replace(/^v/i, "").split(".").map((n) => parseInt(n, 10) || 0);
    for (let i = 0; i < 3; i++) {
      const d = (pa[i] || 0) - (pb[i] || 0);
      if (d) return d;
    }
    return 0;
  }

  function parseTagVersion(tag) {
    const m = String(tag || "").match(/v?(\d+\.\d+\.\d+)/i);
    return m ? m[1] : null;
  }

  function mergedFileName(prefix, version) {
    return `${prefix}-v${version}-merged.bin`;
  }

  function applyVersionLabels(version) {
    const label = `v${version}`;
    document.querySelectorAll("[data-repo-version]").forEach((el) => {
      el.textContent = label;
    });
    const tag = document.getElementById("fw-tag");
    if (tag) tag.textContent = label;
  }

  async function headOk(path) {
    try {
      return (await fetch(path, { method: "HEAD", cache: "no-store" })).ok;
    } catch {
      return false;
    }
  }

  function assetsFromRelease(release) {
    const map = {};
    for (const asset of release.assets || []) {
      if (!asset.name || !asset.browser_download_url) continue;
      if (!asset.name.toLowerCase().endsWith(".bin")) continue;
      map[asset.name] = { name: asset.name, url: asset.browser_download_url };
    }
    return map;
  }

  function candidateNames(cfg, version) {
    const names = [mergedFileName(cfg.prefix, version), `${cfg.prefix}-v${version}.bin`];
    for (const alias of cfg.aliases?.(version) || []) names.push(alias);
    for (const extra of cfg.extraNames || []) names.push(extra);
    return names;
  }

  function isClassicAssetName(name) {
    return (
      /^nRFBox-oled/i.test(name) ||
      /^nRFBox-esp32/i.test(name) ||
      /^nRFBox_V2\.ino\./i.test(name) ||
      /^nRFBox-v\d+\.\d+\.\d+(-merged)?\.bin$/i.test(name)
    );
  }

  function pickBestAsset(assetsList, versionFallback) {
    if (!assetsList.length) return null;
    const best =
      assetsList.find((a) => /merged/i.test(a.name)) ||
      assetsList.find((a) => /node32s|\.ino\./i.test(a.name)) ||
      assetsList.find((a) => /-v\d+\.\d+\.\d+/i.test(a.name)) ||
      assetsList[0];
    const m = best.name.match(/-v(\d+\.\d+\.\d+)/i);
    return {
      fileName: best.name,
      binPath: best.url || `firmware/${best.name}`,
      version: m ? m[1] : versionFallback,
    };
  }

  function flashOffsetFor(fileName) {
    // Arduino app-only exports flash at 0x10000; merged images at 0x0.
    if (/merged/i.test(fileName)) return 0;
    if (/node32s|\.ino\./i.test(fileName)) return 0x10000;
    return 0;
  }

  function resolveReleaseFirmware(boardKey) {
    const cfg = BOARD_CONFIG[boardKey];
    const snap = boardReleases[boardKey];
    if (!cfg || !snap) return null;

    const version = snap.version;
    const assets = snap.assets || {};

    for (const name of candidateNames(cfg, version)) {
      const asset = assets[name];
      if (asset) {
        return {
          fileName: asset.name,
          binPath: asset.url,
          version,
          source: "release",
          htmlUrl: snap.htmlUrl,
          offset: flashOffsetFor(asset.name),
        };
      }
    }

    let matches = [];
    if (boardKey === "oled") {
      matches = Object.values(assets).filter((a) => isClassicAssetName(a.name));
    } else {
      matches = Object.values(assets).filter(
        (a) =>
          a.name.toLowerCase().startsWith(cfg.prefix.toLowerCase()) ||
          /^nRFBox-v\d+\.\d+\.\d+(-merged)?\.bin$/i.test(a.name)
      );
    }

    const picked = pickBestAsset(matches, version);
    if (!picked) return null;

    return {
      ...picked,
      source: "release",
      htmlUrl: snap.htmlUrl,
      offset: flashOffsetFor(picked.fileName),
    };
  }

  async function resolveLocalFirmware(boardKey) {
    const cfg = BOARD_CONFIG[boardKey];
    const snap = boardReleases[boardKey];
    if (!cfg) return null;

    const versions = [snap?.version, cfg.fallbackVersion, "2.5.0"].filter(Boolean);
    const tried = new Set();
    const names = [];

    for (const v of versions) {
      for (const name of candidateNames(cfg, v)) {
        if (!tried.has(name)) {
          tried.add(name);
          names.push({ name, version: v });
        }
      }
    }

    for (const { name, version } of names) {
      const path = `firmware/${name}`;
      if (await headOk(path)) {
        const m = name.match(/-v(\d+\.\d+\.\d+)/i);
        return {
          fileName: name,
          binPath: path,
          version: m ? m[1] : version,
          source: "local",
          htmlUrl: snap?.htmlUrl || releaseHtmlUrl,
          offset: flashOffsetFor(name),
        };
      }
    }
    return null;
  }

  async function resolveFirmware(boardKey) {
    return resolveReleaseFirmware(boardKey) || (await resolveLocalFirmware(boardKey));
  }

  function firmwareHref(binPath, version) {
    if (/^https?:\/\//i.test(binPath)) {
      const u = new URL(binPath);
      u.searchParams.set("cb", version || "1");
      return u.href;
    }
    const u = new URL(binPath, window.location.href);
    u.searchParams.set("cb", String(Date.now()));
    return u.href;
  }

  function setInstallManifest(boardKey, binPath, version, offset) {
    const cfg = BOARD_CONFIG[boardKey];
    if (!cfg || !installBtn) return;
    if (manifestBlobUrl) URL.revokeObjectURL(manifestBlobUrl);

    const manifest = {
      name: cfg.manifestName,
      version: version,
      new_install_prompt_erase: true,
      builds: [
        {
          chipFamily: cfg.chipFamily,
          parts: [
            {
              path: firmwareHref(binPath, version),
              offset: typeof offset === "number" ? offset : 0,
            },
          ],
        },
      ],
    };

    manifestBlobUrl = URL.createObjectURL(
      new Blob([JSON.stringify(manifest)], { type: "application/json" })
    );
    installBtn.setAttribute("manifest", manifestBlobUrl);
  }

  function updateInstallVisibility() {
    if (!installBtn) return;
    const serialOk = "serial" in navigator;
    installBtn.hidden = !(serialOk && firmwareReady);
    installBtn.style.display = serialOk && firmwareReady ? "inline-flex" : "none";
  }

  /* -- Mobile nav -- */
  const burger = document.getElementById("nav-burger");
  const links = document.getElementById("nav-links");
  burger?.addEventListener("click", () => links?.classList.toggle("is-open"));
  links?.addEventListener("click", (e) => {
    if (e.target.tagName === "A") links.classList.remove("is-open");
  });

  /* -- Step wizard -- */
  const wizard = document.getElementById("wizard");
  const track = document.getElementById("prog-track");

  function gotoStep(id) {
    const n = Number(id);
    if (!wizard || !n || n < 1 || n > 3) return;

    wizard.querySelectorAll(".prog-panel").forEach((panel) => {
      const on = panel.dataset.panel === String(n);
      panel.classList.toggle("is-active", on);
      panel.hidden = !on;
    });

    track?.querySelectorAll(".prog-track__item").forEach((item) => {
      const step = Number(item.getAttribute("data-goto"));
      item.classList.toggle("is-active", step === n);
      item.classList.toggle("is-done", step < n);
      if (step === n) item.setAttribute("aria-current", "step");
      else item.removeAttribute("aria-current");
    });

    window.scrollTo({ top: 0, behavior: "smooth" });
  }

  document.addEventListener("click", (e) => {
    const btn = e.target.closest("[data-goto]");
    if (!btn) return;
    gotoStep(btn.getAttribute("data-goto"));
  });

  /* -- Flasher -- */
  const picker = document.getElementById("board-picker");
  const installBtn = document.getElementById("install-btn");
  const dlBtn = document.getElementById("dl-btn");
  const fwName = document.getElementById("fw-name");
  const fwMeta = document.getElementById("fw-meta");
  const esptoolCmd = document.getElementById("esptool-cmd");
  const tipBoard = document.getElementById("tip-board");
  const tipPort = document.getElementById("tip-port");

  function updateEsptoolCommands(board, fileName, offset) {
    const off = typeof offset === "number" ? offset : flashOffsetFor(fileName);
    const hex = "0x" + off.toString(16);
    const cmd = `esptool.py --chip ${board.dataset.esptool} --baud 921600 write_flash ${hex} ${fileName}`;
    if (esptoolCmd) esptoolCmd.textContent = cmd;
  }

  async function selectBoard(board) {
    const boardKey = board.dataset.board;
    const cfg = BOARD_CONFIG[boardKey];
    if (!cfg) return;

    picker?.querySelectorAll(".board").forEach((b) => b.classList.remove("is-active"));
    board.classList.add("is-active");

    const resolved = await resolveFirmware(boardKey);
    const warn = document.getElementById("fw-stale-warn");
    const releaseLink = document.getElementById("release-dl-link");
    const snap = boardReleases[boardKey];

    let fileName;
    let binPath;
    let version;
    let htmlUrl = snap?.htmlUrl || releaseHtmlUrl;

    if (resolved) {
      fileName = resolved.fileName;
      binPath = resolved.binPath;
      version = resolved.version;
      htmlUrl = resolved.htmlUrl || htmlUrl;
      firmwareReady = true;
    } else {
      version = snap?.version || cfg.fallbackVersion;
      fileName = mergedFileName(cfg.prefix, version);
      binPath = `firmware/${fileName}`;
      firmwareReady = false;
    }

    applyVersionLabels(version);

    if (fwName) fwName.textContent = fileName;
    if (fwMeta) {
      const line =
        boardKey === "oled"
          ? "Classic OLED line (≤ v2.7.2)"
          : "C5 TFT line (v2.8.0+)";
      const src =
        resolved?.source === "release"
          ? "GitHub release"
          : resolved?.source === "local"
            ? "local bundle"
            : "missing";
      fwMeta.textContent = `${board.dataset.chip} · ${line} · ${src}`;
    }
    if (tipBoard) tipBoard.innerHTML = cfg.tipBoard;
    if (tipPort) tipPort.innerHTML = cfg.tipPort;

    const offset = resolved?.offset ?? flashOffsetFor(fileName);
    updateEsptoolCommands(board, fileName, offset);
    if (firmwareReady) setInstallManifest(boardKey, binPath, version, offset);
    updateInstallVisibility();

    if (warn) {
      warn.hidden = firmwareReady;
      warn.classList.toggle("is-visible", !firmwareReady);
    }
    if (releaseLink) releaseLink.href = htmlUrl;

    const releasesLink = document.getElementById("releases-link");
    if (releasesLink) releasesLink.href = htmlUrl;

    if (dlBtn) {
      if (firmwareReady) {
        dlBtn.href = binPath;
        if (resolved?.source === "local") {
          dlBtn.setAttribute("download", fileName);
          dlBtn.removeAttribute("target");
        } else {
          dlBtn.removeAttribute("download");
          dlBtn.target = "_blank";
          dlBtn.rel = "noopener";
        }
        dlBtn.innerHTML = `<i class="hn hn-download"></i> Download .bin`;
      } else {
        dlBtn.href = htmlUrl;
        dlBtn.removeAttribute("download");
        dlBtn.target = "_blank";
        dlBtn.rel = "noopener";
        dlBtn.innerHTML = `<i class="hn hn-download"></i> Get from Releases`;
      }
    }
  }

  picker?.addEventListener("click", (e) => {
    const board = e.target.closest(".board");
    if (board) selectBoard(board);
  });

  /* -- Copy -- */
  document.getElementById("copy-cmd")?.addEventListener("click", async () => {
    const btn = document.getElementById("copy-cmd");
    try {
      await navigator.clipboard.writeText(esptoolCmd?.textContent || "");
      btn.innerHTML = '<i class="ti ti-check"></i>';
      setTimeout(() => (btn.innerHTML = '<i class="ti ti-copy"></i>'), 1600);
    } catch {
      /* ignore */
    }
  });

  /* -- Browser warn -- */
  const browserWarn = document.getElementById("browser-warn");
  if (!("serial" in navigator)) {
    browserWarn?.classList.add("is-visible");
    if (browserWarn) browserWarn.hidden = false;
  } else if (browserWarn) {
    browserWarn.classList.remove("is-visible");
    browserWarn.hidden = true;
  }

  /**
   * Load releases and map:
   *  - newest release with version > 2.7.2  → C5
   *  - newest release with version ≤ 2.7.2 → Classic OLED
   */
  async function syncRepo() {
    try {
      const res = await fetch(`${REPO_API}/releases?per_page=30`);
      if (!res.ok) throw new Error("releases fetch failed");

      const releases = await res.json();
      let c5Release = null;
      let oledRelease = null;

      for (const release of releases) {
        if (release.draft || release.prerelease) continue;
        const version = parseTagVersion(release.tag_name);
        if (!version) continue;
        const bins = assetsFromRelease(release);
        const binCount = Object.keys(bins).length;

        // Newest post-2.7.2 release for C5
        if (!c5Release && cmpSemver(version, CLASSIC_LAST_VERSION) > 0) {
          c5Release = { version, release, bins };
        }

        // Newest ≤2.7.2 release that actually has a .bin (v2.7.2 currently has none)
        if (
          cmpSemver(version, CLASSIC_LAST_VERSION) <= 0 &&
          binCount > 0 &&
          (!oledRelease || cmpSemver(version, oledRelease.version) > 0)
        ) {
          oledRelease = { version, release, bins };
        }
      }

      // If classic releases with bins weren't found while scanning "newest first",
      // oledRelease already holds the newest ≤2.7.2 that has bins.

      if (c5Release) {
        boardReleases.c5 = {
          version: c5Release.version,
          htmlUrl: c5Release.release.html_url || releaseHtmlUrl,
          assets: c5Release.bins || assetsFromRelease(c5Release.release),
        };
        latestVersion = c5Release.version;
      } else {
        boardReleases.c5 = {
          version: BOARD_CONFIG.c5.fallbackVersion,
          htmlUrl: releaseHtmlUrl,
          assets: {},
        };
      }

      if (oledRelease) {
        boardReleases.oled = {
          version: oledRelease.version,
          htmlUrl: oledRelease.release.html_url || releaseHtmlUrl,
          assets: oledRelease.bins || assetsFromRelease(oledRelease.release),
        };
      } else {
        boardReleases.oled = {
          version: CLASSIC_LAST_VERSION,
          htmlUrl: `https://github.com/${REPO}/releases/tag/v${CLASSIC_LAST_VERSION}`,
          assets: {},
        };
      }

      releaseHtmlUrl =
        boardReleases.c5.htmlUrl || boardReleases.oled.htmlUrl || releaseHtmlUrl;
    } catch {
      /* keep fallbacks */
    }

    const active =
      picker?.querySelector(".board.is-active") || picker?.querySelector(".board");
    if (active) await selectBoard(active);
    else applyVersionLabels(latestVersion);
  }

  syncRepo();
})();
