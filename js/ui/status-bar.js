/**
 * Dobson Pilot - 3-Phase Status Bar Component
 * Displays:
 * Phase 1: Bluetooth Connected
 * Phase 2: Date, Time & Location Synced
 * Phase 3: Alignment Executed
 * Plus Tracking indicator & quick Bluetooth setup shortcut.
 */

import { appState } from "../state.js";
import { i18n } from "../i18n/i18n.js";

export class StatusBar {
  constructor(container) {
    this.container = container;
    this.init();
  }

  init() {
    const curLang = appState.settings.language || "it";
    this.container.innerHTML = `
      <div class="status-bar-wrapper">
        <div class="status-phases">
          <div class="phase-segment phase-1" title="Fase 1: Connesso">
            <span class="phase-dot"></span>
            <span class="phase-label">CONN</span>
          </div>
          <div class="phase-connector connector-1"></div>
          <div class="phase-segment phase-2" title="Fase 2: Ora/Data/Pos Sincronizzati">
            <span class="phase-dot"></span>
            <span class="phase-label">SYNC</span>
          </div>
          <div class="phase-connector connector-2"></div>
          <div class="phase-segment phase-3" title="Fase 3: Allineamento Eseguito">
            <span class="phase-dot"></span>
            <span class="phase-label">ALIGN</span>
          </div>
        </div>

        <div class="status-extras">
          <select id="top-lang-select" class="lang-pill-select" title="Lingua / Language" aria-label="Language">
            <option value="it" ${curLang === "it" ? "selected" : ""}>🇮🇹 IT</option>
            <option value="en" ${curLang === "en" ? "selected" : ""}>🇬🇧 EN</option>
            <option value="es" ${curLang === "es" ? "selected" : ""}>🇪🇸 ES</option>
            <option value="fr" ${curLang === "fr" ? "selected" : ""}>🇫🇷 FR</option>
            <option value="pt" ${curLang === "pt" ? "selected" : ""}>🇵🇹 PT</option>
          </select>
          <span class="tracking-badge" id="tracking-indicator" title="Inseguimento siderale">TRK</span>
          <button class="ble-pill-btn" id="btn-ble-status" title="Stato / Connessione Telescopio">
            <svg class="ble-icon" id="conn-status-icon" viewBox="0 0 24 24" width="16" height="16">
              <path fill="currentColor" d="M12 18c1.1 0 2 .9 2 2s-.9 2-2 2-2-.9-2-2 .9-2 2-2zm-4.9-2.3l1.4 1.4C9.5 16.4 10.7 16 12 16s2.5.4 3.5 1.1l1.4-1.4C15.5 14.6 13.8 14 12 14s-3.5.6-4.9 1.7zm-2.8-2.8l1.4 1.4C7.5 13 9.7 12.2 12 12.2s4.5.8 6.3 2.1l1.4-1.4C17.5 11.1 14.9 10 12 10s-5.5 1.1-7.7 2.9zM1.5 10.1l1.4 1.4C5.4 9.5 8.6 8.2 12 8.2s6.6 1.3 9.1 3.3l1.4-1.4C19.6 7.6 16 6 12 6S4.4 7.6 1.5 10.1z"/>
            </svg>
            <span id="ble-status-text">OFF</span>
          </button>
        </div>
      </div>
    `;

    // Listen for state changes
    appState.on("status_changed", (summary) => this.render(summary));
    appState.on("connection_changed", () => this.render(appState.getStatusSummary()));

    // Hook language selector
    const langSel = this.container.querySelector("#top-lang-select");
    if (langSel) {
      langSel.addEventListener("change", (e) => {
        i18n.setLocale(e.target.value);
      });
    }

    // Hook click to open bluetooth page
    const btn = this.container.querySelector("#btn-ble-status");
    btn.addEventListener("click", () => {
      window.router?.navigate("config-bluetooth");
    });

    this.render(appState.getStatusSummary());
  }

  render(summary) {
    const seg1 = this.container.querySelector(".phase-1");
    const seg2 = this.container.querySelector(".phase-2");
    const seg3 = this.container.querySelector(".phase-3");
    const conn1 = this.container.querySelector(".connector-1");
    const conn2 = this.container.querySelector(".connector-2");
    const trkBadge = this.container.querySelector("#tracking-indicator");
    const bleText = this.container.querySelector("#ble-status-text");
    const bleBtn = this.container.querySelector("#btn-ble-status");
    const connIcon = this.container.querySelector("#conn-status-icon");

    const WIFI_PATH = '<path fill="currentColor" d="M12 18c1.1 0 2 .9 2 2s-.9 2-2 2-2-.9-2-2 .9-2 2-2zm-4.9-2.3l1.4 1.4C9.5 16.4 10.7 16 12 16s2.5.4 3.5 1.1l1.4-1.4C15.5 14.6 13.8 14 12 14s-3.5.6-4.9 1.7zm-2.8-2.8l1.4 1.4C7.5 13 9.7 12.2 12 12.2s4.5.8 6.3 2.1l1.4-1.4C17.5 11.1 14.9 10 12 10s-5.5 1.1-7.7 2.9zM1.5 10.1l1.4 1.4C5.4 9.5 8.6 8.2 12 8.2s6.6 1.3 9.1 3.3l1.4-1.4C19.6 7.6 16 6 12 6S4.4 7.6 1.5 10.1z"/>';
    const BLE_PATH = '<path fill="currentColor" d="M7 12l5 5V7l-5 5zm5-9.5v6.09L8.41 5 7 6.41 11.59 11 7 15.59 8.41 17 12 13.41V19.5l5.5-5.5L13.41 10 17.5 5.91 12 2.5z"/>';
    const isWifiMode = summary.transportType === "wifi" || (!summary.connected && window.transportManager?.isLocalWifiHosted?.());
    if (connIcon) {
      connIcon.innerHTML = isWifiMode ? WIFI_PATH : BLE_PATH;
    }

    // Phase 1: Connected
    if (summary.connected) {
      seg1.classList.add("active");
      bleBtn.classList.add("connected");
      if (summary.isMock) bleText.textContent = "MOCK";
      else if (summary.transportType === "wifi") bleText.textContent = "WIFI";
      else bleText.textContent = "BLE";
    } else {
      seg1.classList.remove("active");
      bleBtn.classList.remove("connected");
      bleText.textContent = "OFF";
    }

    // Phase 2: Synced (time + date + loc)
    if (summary.isSynced) {
      seg2.classList.add("active");
      conn1.classList.add("active");
    } else {
      seg2.classList.remove("active");
      conn1.classList.remove("active");
    }

    // Phase 3: Aligned
    if (summary.aligned) {
      seg3.classList.add("active");
      conn2.classList.add("active");
    } else {
      seg3.classList.remove("active");
      conn2.classList.remove("active");
    }

    // Tracking indicator
    if (summary.tracking) {
      trkBadge.classList.add("active");
    } else {
      trkBadge.classList.remove("active");
    }
  }
}
