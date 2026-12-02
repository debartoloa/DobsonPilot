/**
 * Dobson Pilot - Screen Templates
 * Renders views with high-fidelity gold/amber iconography and consistent navigation.
 */

import { APP_NAME, APP_VERSION, APP_CREDITS, GITHUB_REPO } from "../config.js";
import { appState } from "../state.js";

// Common SVG Icons
export const ICONS = {
  goto: `<svg viewBox="0 0 24 24"><path d="M7.5 5.6L5 7l1.4-2.5L5 2l2.5 1.4L10 2l-1.4 2.5L10 7 7.5 5.6zm12 9.8L22 14l-1.4 2.5L22 19l-2.5-1.4L17 19l1.4-2.5L17 14l2.5 1.4zM22 2l-2.5 1.4L17 2l1.4 2.5L17 7l2.5-1.4L22 7l-1.4-2.5L22 2zm-7.63 5.29c-.39-.39-1.02-.39-1.41 0L1.29 18.96c-.39.39-.39 1.02 0 1.41l2.34 2.34c.39.39 1.02.39 1.41 0L16.7 11.05c.39-.39.39-1.02 0-1.41l-2.33-2.35zm-1.06 3.47l-1.41-1.41 1.06-1.06 1.41 1.41-1.06 1.06z"/></svg>`,
  calib: `<svg viewBox="0 0 24 24"><path d="M12 2C6.48 2 2 6.48 2 12s4.48 10 10 10 10-4.48 10-10S17.52 2 12 2zm1 17.93c-3.95-.49-7-3.85-7-7.93 0-.62.08-1.21.21-1.79L9 15v1c0 1.1.9 2 2 2v1.93zm6.9-2.54c-.26-.81-1-1.39-1.9-1.39h-1v-3c0-.55-.45-1-1-1H8v-2h2c.55 0 1-.45 1-1V7h2c1.1 0 2-.9 2-2v-.41c2.93 1.19 5 4.06 5 7.41 0 2.08-.8 3.97-2.1 5.39z"/><polygon points="12,8 13.5,11 17,11.5 14.5,14 15,17.5 12,16 9,17.5 9.5,14 7,11.5 10.5,11"/></svg>`,
  free: `<svg viewBox="0 0 24 24"><path d="M13 6.99h3L12 3 8 6.99h3v3.02H8v-3L4 11l4 4.01v-3.02h3v3.02H8L12 21l4-3.99h-3v-3.02h3v3.02L20 13l-4-4.01v3.02h-3V6.99z"/></svg>`,
  config: `<svg viewBox="0 0 24 24"><path d="M19.14 12.94c.04-.3.06-.61.06-.94 0-.32-.02-.64-.07-.94l2.03-1.58c.18-.14.23-.41.12-.61l-1.92-3.32c-.12-.22-.37-.29-.59-.22l-2.39.96c-.5-.38-1.03-.7-1.62-.94l-.36-2.54c-.04-.24-.24-.41-.48-.41h-3.84c-.24 0-.43.17-.47.41l-.36 2.54c-.59.24-1.13.57-1.62.94l-2.39-.96c-.22-.08-.47 0-.59.22L2.74 8.87c-.12.21-.08.47.12.61l2.03 1.58c-.05.3-.09.63-.09.94s.02.64.07.94l-2.03 1.58c-.18.14-.23.41-.12.61l1.92 3.32c.12.22.37.29.59.22l2.39-.96c.5.38 1.03.7 1.62.94l.36 2.54c.05.24.24.41.48.41h3.84c.24 0 .44-.17.47-.41l.36-2.54c.59-.24 1.13-.56 1.62-.94l2.39.96c.22.08.47 0 .59-.22l1.92-3.32c.12-.22.07-.47-.12-.61l-2.01-1.58zM12 15.6c-1.98 0-3.6-1.62-3.6-3.6s1.62-3.6 3.6-3.6 3.6 1.62 3.6 3.6-1.62 3.6-3.6 3.6z"/></svg>`,
  about: `<svg viewBox="0 0 24 24"><path d="M18 2H6c-1.1 0-2 .9-2 2v16c0 1.1.9 2 2 2h12c1.1 0 2-.9 2-2V4c0-1.1-.9-2-2-2zM6 4h5v8l-2.5-1.5L6 12V4zm0 16v-2h12v2H6zm12-4H6v-2h12v2zm0-4h-5V4h5v8z"/><circle cx="12" cy="14" r="1.5"/><path d="M12 17v2"/></svg>`,
  ble: `<svg viewBox="0 0 24 24"><path d="M7 12l5 5V7l-5 5zm5-9.5v6.09L8.41 5 7 6.41 11.59 11 7 15.59 8.41 17 12 13.41V19.5l5.5-5.5L13.41 10 17.5 5.91 12 2.5z"/></svg>`,
  wifi: `<svg viewBox="0 0 24 24"><path d="M12 18c1.1 0 2 .9 2 2s-.9 2-2 2-2-.9-2-2 .9-2 2-2zm-4.9-2.3l1.4 1.4C9.5 16.4 10.7 16 12 16s2.5.4 3.5 1.1l1.4-1.4C15.5 14.6 13.8 14 12 14s-3.5.6-4.9 1.7zm-2.8-2.8l1.4 1.4C7.5 13 9.7 12.2 12 12.2s4.5.8 6.3 2.1l1.4-1.4C17.5 11.1 14.9 10 12 10s-5.5 1.1-7.7 2.9zM1.5 10.1l1.4 1.4C5.4 9.5 8.6 8.2 12 8.2s6.6 1.3 9.1 3.3l1.4-1.4C19.6 7.6 16 6 12 6S4.4 7.6 1.5 10.1z"/></svg>`,
  home: `<svg viewBox="0 0 24 24"><path d="M10 20v-6h4v6h5v-8h3L12 3 2 12h3v8z"/></svg>`,
  back: `<svg viewBox="0 0 24 24" width="20" height="20"><path fill="currentColor" d="M20 11H7.83l5.59-5.59L12 4l-8 8 8 8 1.41-1.41L7.83 13H20v-2z"/></svg>`
};

function renderHeader(title, showBack = true) {
  return `
    <div class="screen-header">
      ${showBack ? `
        <button class="btn-header-back" data-action="back">
          ${ICONS.back} <span>Indietro</span>
        </button>
      ` : ""}
      <h2 class="screen-title">${title}</h2>
    </div>
    <div class="screen-divider"></div>
  `;
}

function renderFooterHome() {
  return `
    <div class="screen-footer-home">
      <button class="btn-footer-home" data-action="home" title="Torna alla Home">
        ${ICONS.home}
      </button>
    </div>
  `;
}

export const Screens = {
  // 1. HOME SCREEN — Observatory Cockpit Dashboard
  home() {
    const el = document.createElement("div");
    el.className = "screen-container cockpit-home";
    const status = appState.getStatusSummary();
    const pad = (n) => String(Math.abs(n ?? 0)).padStart(2, "0");
    const ra = appState.currentRa || { h: 0, m: 0, s: 0 };
    const dec = appState.currentDec || { deg: 0, min: 0, sec: 0 };
    const raStr = `${pad(ra.h)}h ${pad(ra.m)}m ${pad(ra.s)}s`;
    const decSign = dec.deg < 0 ? "-" : "+";
    const decStr = `${decSign}${pad(dec.deg)}° ${pad(dec.min)}' ${pad(dec.sec)}"`;

    const connLabel = status.connected
      ? (status.isMock ? "Simulatore Mock" : "Connesso")
      : "Non Connesso";

    el.innerHTML = `
      <div class="cockpit-top-brand">
        <div>
          <h1 class="home-logo-title cockpit-title">${APP_NAME}</h1>
          <div class="cockpit-subtitle">Observatory Cockpit • WiFi AP</div>
        </div>
        <button class="cockpit-ble-chip ${status.connected ? "is-online" : ""}" data-route="config-bluetooth" title="Stato Connessione">
          <span class="chip-dot"></span>
          <span>${connLabel}</span>
        </button>
      </div>

      <!-- Live Telescope Telemetry Hero Card -->
      <div class="cockpit-hero-card">
        <div class="cockpit-hero-radar" aria-hidden="true">
          <svg viewBox="0 0 120 120" class="radar-svg">
            <circle cx="60" cy="60" r="54" class="radar-ring"/>
            <circle cx="60" cy="60" r="36" class="radar-ring radar-ring-dashed"/>
            <circle cx="60" cy="60" r="18" class="radar-ring"/>
            <line x1="60" y1="4" x2="60" y2="116" class="radar-axis"/>
            <line x1="4" y1="60" x2="116" y2="60" class="radar-axis"/>
            <circle cx="76" cy="42" r="5" class="radar-target-dot"/>
            <circle cx="76" cy="42" r="11" class="radar-target-pulse"/>
          </svg>
        </div>

        <div class="cockpit-hero-data">
          <div class="cockpit-hero-label">Telemetria Telescopio</div>
          <div class="cockpit-coords-grid">
            <div class="coord-pill">
              <span class="coord-k">RA</span>
              <strong class="coord-v" id="cockpit-ra-val">${raStr}</strong>
            </div>
            <div class="coord-pill">
              <span class="coord-k">DEC</span>
              <strong class="coord-v" id="cockpit-dec-val">${decStr}</strong>
            </div>
          </div>

          <div class="cockpit-readiness-row">
            <span class="ready-badge ${status.connected ? "ok" : ""}">CONN</span>
            <span class="ready-badge ${status.synced ? "ok" : ""}">SYNC</span>
            <span class="ready-badge ${status.aligned ? "ok" : ""}">ALIGN</span>
            <span class="ready-badge ${status.tracking ? "trk" : ""}">TRK ${status.tracking ? "ON" : "OFF"}</span>
          </div>
        </div>
      </div>

      <!-- 2x2 Observatory Bento Grid -->
      <div class="cockpit-bento-grid">
        <button class="bento-card bento-sky" data-route="goto-menu">
          <div class="bento-icon-wrap">${ICONS.goto}</div>
          <div class="bento-title">Cielo & GoTo</div>
          <div class="bento-desc">Cataloghi, Pianeti, Tour, Manuale</div>
        </button>

        <button class="bento-card bento-drive" data-route="free-menu">
          <div class="bento-icon-wrap">${ICONS.free}</div>
          <div class="bento-title">Guida Libera</div>
          <div class="bento-desc">Joystick App, Scope, Tubo Libero</div>
        </button>

        <button class="bento-card bento-align" data-route="calib-menu">
          <div class="bento-icon-wrap">${ICONS.calib}</div>
          <div class="bento-title">Allineamento</div>
          <div class="bento-desc">Auto Sync, 1-Stella, 2-Stelle</div>
        </button>

        <button class="bento-card bento-setup" data-route="config-menu">
          <div class="bento-icon-wrap">${ICONS.config}</div>
          <div class="bento-title">Setup & Hardware</div>
          <div class="bento-desc">Bluetooth, Telescopio, Calibrazioni</div>
        </button>
      </div>

      <!-- Quick-Launch Strip -->
      <div class="cockpit-quick-strip">
        <button class="quick-chip" data-route="solar-system">
          <span>🪐</span><span>Sistema Solare</span>
        </button>
        <button class="quick-chip" data-route="random">
          <span>🎲</span><span>Casuale</span>
        </button>
        <button class="quick-chip" data-route="tours">
          <span>🗺️</span><span>Tour</span>
        </button>
        <button class="quick-chip" data-route="about">
          <span>ℹ️</span><span>Info</span>
        </button>
      </div>
    `;
    return el;
  },

  // 2. GOTO MENU
  gotoMenu() {
    const el = document.createElement("div");
    el.className = "screen-container";
    el.innerHTML = `
      ${renderHeader("GoTo Menu")}
      <div class="menu-list">
        <button class="menu-btn" data-route="catalog">
          <div class="menu-btn-icon">${ICONS.about}</div>
          <div class="menu-btn-text">Catalog</div>
        </button>

        <button class="menu-btn" data-route="tours">
          <div class="menu-btn-icon">${ICONS.goto}</div>
          <div class="menu-btn-text">Observing Tours</div>
        </button>

        <button class="menu-btn" data-route="game">
          <div class="menu-btn-icon">🎯</div>
          <div class="menu-btn-text">Game</div>
        </button>

        <button class="menu-btn" data-route="random">
          <div class="menu-btn-icon">🎲</div>
          <div class="menu-btn-text">Random</div>
        </button>

        <button class="menu-btn" data-route="manual">
          <div class="menu-btn-icon">📐</div>
          <div class="menu-btn-text">Manual</div>
        </button>
      </div>
      ${renderFooterHome()}
    `;
    return el;
  },

  // 3. CALIB MENU
  calibMenu() {
    const el = document.createElement("div");
    el.className = "screen-container";
    el.innerHTML = `
      ${renderHeader("Calib Menu")}
      <div class="menu-list">
        <button class="menu-btn" data-route="calib-auto-sync">
          <div class="menu-btn-icon">🔄</div>
          <div class="menu-btn-text">Auto Sync</div>
        </button>

        <button class="menu-btn" data-route="calib-1star">
          <div class="menu-btn-icon">⭐</div>
          <div class="menu-btn-text">1-Star Align</div>
        </button>

        <button class="menu-btn" data-route="calib-2star">
          <div class="menu-btn-icon">✨</div>
          <div class="menu-btn-text">2-Star Align</div>
        </button>
      </div>
      ${renderFooterHome()}
    `;
    return el;
  },

  // 4. FREE MENU
  freeMenu() {
    const el = document.createElement("div");
    el.className = "screen-container";
    el.innerHTML = `
      ${renderHeader("Free Movement")}
      <div class="menu-list">
        <button class="menu-btn" data-route="free-app-joystick">
          <div class="menu-btn-icon">${ICONS.free}</div>
          <div class="menu-btn-text">App Joystick</div>
        </button>

        <button class="menu-btn" data-route="free-analog-joystick">
          <div class="menu-btn-icon">🕹️</div>
          <div class="menu-btn-text">Scope Joystick</div>
        </button>

        <button class="menu-btn" data-route="free-hand-move">
          <div class="menu-btn-icon">✋</div>
          <div class="menu-btn-text">Hand Move</div>
        </button>
      </div>
      ${renderFooterHome()}
    `;
    return el;
  },

  // 5. CONFIG MENU
  configMenu() {
    const el = document.createElement("div");
    el.className = "screen-container";
    el.innerHTML = `
      ${renderHeader("Config")}
      <div class="menu-list">
        <button class="menu-btn" data-route="config-bluetooth">
          <div class="menu-btn-icon">${ICONS.wifi}</div>
          <div class="menu-btn-text">WiFi &amp; Bluetooth</div>
        </button>

        <button class="menu-btn" data-route="config-telescope">
          <div class="menu-btn-icon">🔭</div>
          <div class="menu-btn-text">Telescope</div>
        </button>

        <button class="menu-btn" data-route="config-app">
          <div class="menu-btn-icon">📱</div>
          <div class="menu-btn-text">App Settings</div>
        </button>

        <button class="menu-btn" data-route="debug">
          <div class="menu-btn-icon">⚙️</div>
          <div class="menu-btn-text">Console Debug &amp; Log</div>
        </button>
      </div>
      ${renderFooterHome()}
    `;
    return el;
  },

  // 6. TELESCOPE CONFIG
  configTelescope() {
    const el = document.createElement("div");
    el.className = "screen-container";
    el.innerHTML = `
      ${renderHeader("Telescope")}
      <div class="menu-list">
        <button class="menu-btn" data-route="config-calendar">
          <div class="menu-btn-icon">📅</div>
          <div class="menu-btn-text">Calendar & Location</div>
        </button>

        <button class="menu-btn" data-route="config-calibrations">
          <div class="menu-btn-icon">${ICONS.config}</div>
          <div class="menu-btn-text">Calibrations</div>
        </button>

        <button class="menu-btn" data-route="config-other">
          <div class="menu-btn-icon">⚙️</div>
          <div class="menu-btn-text">Other</div>
        </button>

        <button class="menu-btn" data-route="config-show-settings">
          <div class="menu-btn-icon">📋</div>
          <div class="menu-btn-text">Show Settings</div>
        </button>
      </div>
      ${renderFooterHome()}
    `;
    return el;
  },

  // 7. CALIBRATIONS MENU
  configCalibrations() {
    const el = document.createElement("div");
    el.className = "screen-container";
    el.innerHTML = `
      ${renderHeader("Calibrations")}
      <div class="menu-list">
        <button class="menu-btn" data-route="calib-joystick">
          <div class="menu-btn-icon">🎯</div>
          <div class="menu-btn-text">Joystick Calib</div>
        </button>

        <button class="menu-btn" data-route="calib-directions">
          <div class="menu-btn-icon">🧭</div>
          <div class="menu-btn-text">Directions</div>
        </button>

        <button class="menu-btn" data-route="calib-gear-ratio">
          <div class="menu-btn-icon">⚙️</div>
          <div class="menu-btn-text">Gear Ratio</div>
        </button>

        <button class="menu-btn" data-route="calib-backlash">
          <div class="menu-btn-icon">🔄</div>
          <div class="menu-btn-text">Backlash</div>
        </button>

        <button class="menu-btn" data-route="calib-gear-check">
          <div class="menu-btn-icon">⏱️</div>
          <div class="menu-btn-text">Gear Ratio Check</div>
        </button>

        <button class="menu-btn" data-route="calib-factory-reset">
          <div class="menu-btn-icon">⚠️</div>
          <div class="menu-btn-text">Factory Reset</div>
        </button>
      </div>
      ${renderFooterHome()}
    `;
    return el;
  },

  // 8. BLUETOOTH SETUP
  configBluetooth(transportManager) {
    const el = document.createElement("div");
    el.className = "screen-container";
    const status = appState.getStatusSummary();

    el.innerHTML = `
      ${renderHeader("Connessione")}

      <div class="config-card">
        <div class="card-title">
          <span>Stato Connessione:</span>
          <strong style="color: ${status.connected ? 'var(--gold-highlight)' : 'var(--danger-color)'}">
            ${status.connected ? (status.isMock ? 'Simulatore Mock Attivo' : 'Connesso') : 'Non Connesso'}
          </strong>
        </div>
        <div class="card-description">
          ${status.connected 
            ? `Dispositivo: <strong>${appState.deviceName}</strong><br>Handshake READY/BUSY attivo.` 
            : 'Nessun telescopio connesso. Connettiti via WiFi AP, Web Bluetooth oppure attiva il simulatore Mock.'}
        </div>

        <div style="display: flex; flex-direction: column; gap: 10px;">
          ${!status.connected ? `
            <button class="btn-gold btn-block" id="btn-connect-wifi">
              <span>Connetti WiFi AP (iOS / 192.168.4.1)</span>
            </button>
            <button class="btn-sm btn-block" id="btn-start-scan" style="min-height: 44px;">
              ${ICONS.ble} <span>Start Scan (Web Bluetooth)</span>
            </button>
            <button class="btn-sm btn-block" id="btn-toggle-mock" style="min-height: 44px;">
              Attiva Simulatore Mock (Test senza hardware)
            </button>
          ` : `
            <button class="btn-gold btn-block" id="btn-disconnect" style="border-color: var(--danger-color); color: var(--danger-color);">
              Disconnetti
            </button>
          `}
          <div id="conn-error-box" style="display: none; padding: 10px 12px; border-radius: 10px; background: rgba(239, 68, 68, 0.14); border: 1px solid var(--danger-color); color: #fca5a5; font-size: 0.85rem;"></div>
        </div>
      </div>

      <div class="config-card">
        <div class="card-title">Impostazioni WiFi AP (ESP32-S3)</div>
        <div class="card-description" style="margin-bottom: 0;">
          • <strong>SSID Access Point:</strong> <code>DobsonPilot-AP</code> (Password: <code>dobsonpilot</code>)<br>
          • <strong>Indirizzo Web &amp; WebSocket:</strong> <code>http://192.168.4.1</code> (<code>/ws</code>)<br>
          • <strong>Bluetooth LE:</strong> attivo in parallelo sull'ESP32-S3 per dispositivi Android/Desktop.
        </div>
        ${transportManager.isLocalWifiHosted() ? `
          <a href="/update" class="btn-sm btn-block" style="margin-top: 12px; text-align: center; text-decoration: none; display: block; line-height: 36px;">
            Aggiorna Firmware OTA (/update)
          </a>
        ` : ""}
      </div>

      ${transportManager.isLocalWifiHosted() ? `
      <div class="config-card">
        <div class="card-title">
          <span>Bus Seriale UART (LX200)</span>
          <strong style="color: ${appState.telescopeSettings.uartDiag?.state === 'ERROR' ? 'var(--danger-color)' : 'var(--gold-highlight)'}">
            ${appState.telescopeSettings.uartDiag?.state || "IDLE"}
          </strong>
        </div>
        <div class="card-description" id="uart-diag-body" style="margin-bottom: 10px;">
          ${appState.telescopeSettings.uartDiag ? `
            Baud: <strong>${appState.telescopeSettings.uartDiag.baud} 8N1</strong> (TX GPIO${appState.telescopeSettings.uartDiag.tx} / RX GPIO${appState.telescopeSettings.uartDiag.rx})<br>
            Ultimo comando: <code>${appState.telescopeSettings.uartDiag.last_cmd}</code><br>
            Pacchetti validi: <strong>${appState.telescopeSettings.uartDiag.valid}</strong> · Malformati: <strong>${appState.telescopeSettings.uartDiag.malformed}</strong> (Err: ${appState.telescopeSettings.uartDiag.error})
          ` : "Caricamento diagnostica UART..."}
        </div>
        <button class="btn-sm btn-block" id="btn-refresh-uart">Aggiorna Diagnostica UART</button>
      </div>
      ` : ""}

      <div class="config-card">
        <div class="card-title">Console & Diagnostica</div>
        <button class="btn-sm btn-block" data-route="debug">
          Apri Console di Debug BLE & Log
        </button>
      </div>

      ${renderFooterHome()}
    `;

    // Hook events
    const errBox = el.querySelector("#conn-error-box");
    const showConnError = (msg) => {
      if (errBox) {
        errBox.textContent = msg;
        errBox.style.display = "block";
      }
    };

    const btnWifi = el.querySelector("#btn-connect-wifi");
    if (btnWifi) {
      btnWifi.addEventListener("click", async () => {
        try {
          if (errBox) errBox.style.display = "none";
          btnWifi.disabled = true;
          btnWifi.textContent = "Connessione WiFi in corso...";
          await transportManager.connectWifi();
          window.router.render();
        } catch (err) {
          btnWifi.disabled = false;
          btnWifi.textContent = "Connetti WiFi AP (iOS / 192.168.4.1)";
          showConnError(err.message);
        }
      });
    }

    const btnScan = el.querySelector("#btn-start-scan");
    if (btnScan) {
      btnScan.addEventListener("click", async () => {
        try {
          if (errBox) errBox.style.display = "none";
          btnScan.disabled = true;
          btnScan.textContent = "Scansione in corso...";
          await transportManager.connectBle();
          window.router.render();
        } catch (err) {
          btnScan.disabled = false;
          btnScan.textContent = "Start Scan (Web Bluetooth)";
          showConnError(`Errore Bluetooth: ${err.message}`);
        }
      });
    }

    const btnRefreshUart = el.querySelector("#btn-refresh-uart");
    if (btnRefreshUart) {
      btnRefreshUart.addEventListener("click", async () => {
        btnRefreshUart.disabled = true;
        btnRefreshUart.textContent = "Aggiornamento...";
        if (window.dobsonApp?.loadFirmwareInfo) {
          await window.dobsonApp.loadFirmwareInfo();
        }
        window.router.render();
      });
    }

    const btnMock = el.querySelector("#btn-toggle-mock");
    if (btnMock) {
      btnMock.addEventListener("click", async () => {
        await transportManager.setUseMock(true);
        window.router.render();
      });
    }

    const btnDisc = el.querySelector("#btn-disconnect");
    if (btnDisc) {
      btnDisc.addEventListener("click", async () => {
        await transportManager.disconnect();
        window.router.render();
      });
    }

    return el;
  },

  // 9. ABOUT SCREEN
  about() {
    const el = document.createElement("div");
    el.className = "screen-container";
    el.innerHTML = `
      ${renderHeader("About")}

      <div class="config-card" style="text-align: center;">
        <h3 style="font-family: var(--font-title); font-size: 20px; color: var(--gold-primary); margin-bottom: 6px;">
          ${APP_NAME}
        </h3>
        <p style="font-size: 13px; color: var(--text-muted); margin-bottom: 12px;">
          Versione ${APP_VERSION} (Licenza MIT)
        </p>
        <p style="font-size: 14px; line-height: 1.6; color: var(--gold-text); margin-bottom: 16px;">
          ${APP_CREDITS} (2 motori stepper NEMA17, driver TMC2209, WiFi AP, Dual-OTA, BLE e bus seriale UART2 LX200).
        </p>
        <div style="display: flex; flex-direction: column; gap: 10px; align-items: center;">
          <a href="${GITHUB_REPO}" target="_blank" rel="noopener" class="btn-gold btn-block" style="text-decoration: none;">
            Repository DobsonPilot (GitHub)
          </a>
        </div>
      </div>

      <div class="config-card">
        <div class="card-title">Avvertenze di Sicurezza</div>
        <div class="card-description" style="margin-bottom: 0;">
          • Il GoTo e l'inseguimento sono processi autonomi gestiti dal firmware ESP32. Possono continuare anche a telefono disconnesso.<br>
          • Chiudere l'app o spegnere lo schermo NON ferma i motori: usa il pulsante <strong>Stop GoTo</strong>.<br>
          • <strong>Sicurezza Solare:</strong> Non puntare MAI il Sole senza filtro solare a tutta apertura certificato. Pericolo di cecità istantanea e danni al telescopio.
        </div>
      </div>

      ${renderFooterHome()}
    `;
    return el;
  }
};
