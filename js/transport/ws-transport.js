/**
 * Dobson Pilot - WiFi WebSocket Transport
 * Connects to the ESP32-S3 SoftAP WebSocket endpoint (ws://192.168.4.1/ws)
 * using the exact same protocol frames as BleTransport.
 */

import { Transport } from "./transport.js";
import { ProtocolParser } from "./protocol.js";

export class WsTransport extends Transport {
  constructor() {
    super();
    this.ws = null;
    this.wakeLock = null;
    this.wsUrl = null;
    this._manualDisconnect = false;
    this._reconnectTimer = null;
  }

  static getDefaultUrl() {
    if (typeof window !== "undefined" && window.location && window.location.protocol === "http:") {
      return `ws://${window.location.host}/ws`;
    }
    return "ws://192.168.4.1/ws";
  }

  async connect(customUrl) {
    if (typeof window !== "undefined" && window.location && window.location.protocol === "https:") {
      throw new Error(
        "Safari/Chrome blocca ws:// da pagine HTTPS. Collegati al WiFi 'DobsonPilot-AP' e apri http://192.168.4.1 nel browser."
      );
    }

    const url = customUrl || WsTransport.getDefaultUrl();
    this.wsUrl = url;
    this._manualDisconnect = false;
    if (this._reconnectTimer) {
      clearTimeout(this._reconnectTimer);
      this._reconnectTimer = null;
    }

    if (this.ws) {
      try {
        this.ws.close();
      } catch (e) {
        // Ignore cleanup close errors
      }
      this.ws = null;
    }

    await new Promise((resolve, reject) => {
      let settled = false;
      const ws = new WebSocket(url);
      ws.binaryType = "arraybuffer";

      const timer = setTimeout(() => {
        if (settled) return;
        settled = true;
        try { ws.close(); } catch (e) {}
        reject(new Error(`Timeout connessione WiFi (${url}). Verifica di essere collegato a 'DobsonPilot-AP'.`));
      }, 6000);

      ws.onopen = () => {
        if (settled) return;
        settled = true;
        clearTimeout(timer);
        this.ws = ws;
        this.isConnected = true;
        this.deviceName = "DobsonPilot WiFi AP";
        this.emit("connected", { deviceName: this.deviceName, deviceId: url });
        this.requestScreenWakeLock();
        resolve();
      };

      ws.onerror = () => {
        if (settled) return;
        settled = true;
        clearTimeout(timer);
        reject(new Error(`Impossibile raggiungere ${url}. Verifica il collegamento alla rete WiFi 'DobsonPilot-AP'.`));
      };

      ws.onclose = () => {
        const wasConnected = this.isConnected;
        this.isConnected = false;
        this.ws = null;
        this.releaseScreenWakeLock();
        if (!settled) {
          settled = true;
          clearTimeout(timer);
          reject(new Error(`Connessione WebSocket chiusa (${url}).`));
        } else if (wasConnected) {
          this.emit("disconnected", { deviceName: this.deviceName || "DobsonPilot WiFi AP" });
          if (!this._manualDisconnect && !this._reconnectTimer) {
            this._reconnectTimer = setTimeout(() => {
              this._reconnectTimer = null;
              if (!this._manualDisconnect && !this.isConnected) {
                this.connect(this.wsUrl).catch(() => {});
              }
            }, 1500);
          }
        }
      };

      ws.onmessage = (event) => {
        this.onMessageReceived(event.data);
      };
    });
  }

  onMessageReceived(payload) {
    let bytes;
    if (payload instanceof ArrayBuffer) {
      bytes = new Uint8Array(payload);
    } else if (typeof payload === "string") {
      bytes = new TextEncoder().encode(payload);
    } else {
      return;
    }

    const view = new DataView(bytes.buffer, bytes.byteOffset, bytes.byteLength);
    this.emit("rx", bytes);
    const parsed = ProtocolParser.parse(view);
    this.emit("packet", parsed);

    if (parsed.type === "STATUS_BINARY") {
      this.emit("status", parsed);
    } else if (parsed.type === "READY") {
      this.emit("ready");
    } else if (parsed.type === "BUSY") {
      this.emit("busy");
    }
  }

  async disconnect() {
    this._manualDisconnect = true;
    if (this._reconnectTimer) {
      clearTimeout(this._reconnectTimer);
      this._reconnectTimer = null;
    }
    this.releaseScreenWakeLock();
    if (this.ws) {
      const ws = this.ws;
      this.ws = null;
      this.isConnected = false;
      try { ws.close(); } catch (e) {}
    } else {
      this.isConnected = false;
    }
    this.emit("disconnected", { deviceName: this.deviceName || "DobsonPilot WiFi AP" });
  }

  async send(data) {
    if (!this.isConnected || !this.ws || this.ws.readyState !== WebSocket.OPEN) {
      throw new Error("Telescopio WiFi non connesso.");
    }

    let bytes;
    let text;
    if (typeof data === "string") {
      text = data;
      bytes = new TextEncoder().encode(data);
    } else {
      bytes = data;
      text = new TextDecoder().decode(data);
    }

    this.emit("tx", text);
    this.ws.send(bytes);
  }

  async requestScreenWakeLock() {
    if (typeof navigator !== "undefined" && "wakeLock" in navigator && !this.wakeLock) {
      try {
        this.wakeLock = await navigator.wakeLock.request("screen");
        this.wakeLock.addEventListener("release", () => {
          this.wakeLock = null;
        });
      } catch (err) {
        console.warn("Screen Wake Lock could not be acquired:", err);
      }
    }
  }

  releaseScreenWakeLock() {
    if (this.wakeLock) {
      this.wakeLock.release().catch(() => {});
      this.wakeLock = null;
    }
  }
}
