# Dobson Pilot 🔭

**Dobson Pilot** è un sistema completo **Open-Source** (Licenza **MIT**) composto da **Firmware ESP32-S3** e **Progressive Web App (PWA) Mobile-First** per il controllo GoTo/Push-To e l'inseguimento di telescopi Dobson motorizzati fai-da-te (2 motori stepper NEMA17 e driver TMC2209).

> [!TIP]
> ### ⚡ Flash Rapido Firmware ESP32-S3 (`v0.2.0` — Profilo DIY)
> - 🌐 **ESP32 Web Flasher (1 Clic da Chrome/Edge):** [https://debartoloa.github.io/DobsonPilot/flasher/](https://debartoloa.github.io/DobsonPilot/flasher/)
> - 📦 **Cartella Binari Pronti al Flash:** [`firmware/releases/`](firmware/releases/)
>   - `dobsonpilot-diy-merged.bin` → **1 solo file** da flashare a offset **`0x0`** (include Bootloader + Partizioni Dual-OTA + Firmware `v0.2.0` + PWA in SPIFFS).
>   - `dobsonpilot-diy-ota.bin` → file per aggiornamenti **OTA WiFi** su `http://192.168.4.1/update`.
> - 📶 Dopo il flash: collega lo smartphone al WiFi **`DobsonPilot-AP`** (password `dobsonpilot`) e apri **`http://192.168.4.1`** in Safari/Chrome.

---

## 🌌 Caratteristiche Principali

### Firmware ESP32-S3 (`firmware/`)
- **WiFi Access Point + WebSocket (`/ws`):** crea la rete `DobsonPilot-AP` (`192.168.4.1`, gateway `0.0.0.0` per mantenere attivi i dati cellulari 4G/5G su iOS) e serve direttamente la PWA da SPIFFS senza blocchi *Mixed Content* su Safari iOS.
- **Dual-OTA WiFi (`/update`):** aggiornamenti firmware direttamente dal browser con arresto di sicurezza dei motori prima della scrittura in Flash e firma versione `FW_VER=0.2.0` incorporata nel binario.
- **Bus Seriale Esterno UART2 (`GPIO 15` TX / `GPIO 16` RX, `9600` baud 8N1):** parser non bloccante compatibile **Meade LX200** (`0x06`, `:GVP#`, `:GVN#`, `:GA#`, `:GZ#`, `:GR#`, `:GD#`, `:Sr#`, `:Sd#`, `:MS#`, `:RG/C/M/S#`, `:Mn/s/e/w#`, `:Qn/s/e/w#`, `:Q#`) + estensioni proprietarie **`:DPSTAT#`**, **`:DPTRK1/0#`**, **`:DPKA#`** con watchdog di sicurezza per pulsantiere filari, autoguide e planetari (Stellarium / N.I.N.A.).
- **Bluetooth Low Energy (BLE):** attivo in parallelo per connessioni Web Bluetooth da Android/Desktop.
- **Profili Hardware:** `diy` *(default)* e `pcb_v1_2` configurabili in `firmware/platformio.ini`.

### Progressive Web App (Root `/`)
- **Observatory Cockpit Mobile-First:** Home Dashboard telemetrica, radar zenitale animato, lettura live `RA / DEC`, barra stato a 3 fasi (`CONN`, `SYNC`, `ALIGN`, `TRK`) e dock inferiore ottimizzata per l'uso con una mano.
- **100% Vanilla Stack (Zero Build Step):** HTML5, CSS3 e JavaScript ES6+ (`type="module"`), completamente offline con effemeridi locali (`astronomy-engine`).
- **Doppio Trasporto + Simulatore Mock:** WiFi WebSocket automatico su `http://192.168.4.1`, Web Bluetooth (BLE) su HTTPS e simulatore Mock integrato per test senza hardware.
- **Cataloghi & Funzionalità:** Messier, Stelle brillanti, Galassie, Nebulose, Sistema Solare, Tour osservativi, allineamento a 1/2 stelle, calibrazioni hardware (Gear Ratio, Backlash, Joystick, Direzioni), Night Mode rosso e 5 lingue (`IT`, `EN`, `ES`, `FR`, `PT`).

---

## 📁 Struttura del Progetto

```text
DobsonPilot/
├── index.html                   # Entrypoint PWA
├── manifest.json                # Configurazione PWA installabile
├── sw.js                        # Service Worker (Network-First offline)
├── css/style.css                # Stili Observatory Cockpit & Night Vision
├── js/                          # Logica PWA (transport WS/BLE/Mock, UI, astro, i18n)
├── assets/                      # Icone PWA e risorse grafiche
├── vendor/                      # Libreria effemeridi astronomiche offline
├── flasher/                     # Pagina ESP32 Web Flasher (ESP Web Tools)
├── firmware/                    # Firmware ESP32-S3 (PlatformIO + ESP-IDF)
│   ├── main/                    # Sorgenti C (motori, WiFi/WS/OTA, UART2 LX200, BLE)
│   ├── releases/                # Binari .bin pronti al flash (merged 0x0 + OTA)
│   ├── scripts/                 # sync_pwa.py e helper PlatformIO
│   ├── platformio.ini           # Ambienti diy (default) e pcb_v1_2
│   └── partitions_4MB.csv       # Tabella partizioni Dual-OTA + SPIFFS
├── docs/ROADMAP.md              # Migliorie future (Continuous Tracking, Bus, EAA)
├── test/                        # Suite di test automatizzati Node.js
├── CHANGELOG.md
└── README.md
```

---

## 🛠️ Compilazione & Flash da Terminale (Opzionale)

```bash
cd firmware
python scripts/sync_pwa.py    # Impacchetta la PWA compressa per SPIFFS
pio run -e diy -t upload      # Flash firmware via USB
pio run -e diy -t uploadfs    # Flash filesystem SPIFFS (PWA locale su 192.168.4.1)
```

Per eseguire i test della PWA:
```bash
npm test
```

---

## ⚠️ Sicurezza & Licenza
- Il GoTo e l'inseguimento sono gestiti dal firmware sull'ESP32-S3: assicurarsi sempre che l'area attorno al telescopio sia libera da cavi o ostacoli e usare il pulsante **Stop GoTo** (o `:Q#` via UART) per l'arresto immediato.
- **Pericolo Solare:** non puntare mai il Sole senza un filtro solare certificato a tutta apertura.
- Progetto distribuito sotto **Licenza MIT** (vedi `firmware/LICENSE` per le attribuzioni delle librerie open-source incluse).
