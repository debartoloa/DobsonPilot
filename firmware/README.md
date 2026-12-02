# DobsonPilot Firmware (ESP32-S3)

Firmware GoTo/Push-To per telescopi Dobson motorizzati su **ESP32-S3** (derivato da CosmoPilot Firmware), con supporto **WiFi Access Point + WebSocket + Dual-OTA + BLE** parallelo e profilo hardware **DIY** predefinito.

## Funzionalità principali
- **WiFi Access Point (`DobsonPilot-AP`)**:
  - Password predefinita: `dobsonpilot`
  - IP: `192.168.4.1` (gateway `0.0.0.0` per mantenere attivi i dati cellulari 4G/5G su iOS)
  - WebSocket `/ws` collegato direttamente al parser comandi `mobile_app`
  - Server statico SPIFFS (`/*`, con supporto `.gz`) per servire la PWA DobsonPilot in HTTP locale senza blocchi *Mixed Content* su Safari iOS
- **Dual-OTA WiFi**:
  - Pagina aggiornamento browser su `http://192.168.4.1/update`
  - Endpoint `POST /api/ota` (con arresto motori di sicurezza prima della scrittura Flash) e `GET /api/info`
  - Firma versione `FW_VER=0.2.0` incorporata nel binario `.bin`
- **Bus Seriale Esterno UART2 (Meade LX200 + `:DP...#`)**:
  - Pin predefiniti `GPIO 15` (TX) / `GPIO 16` (RX), `9600` baud 8N1 (configurabili in `main/config/hw_config.h`)
  - Supporta pulsantiere filari, autoguide e software planetari (Stellarium/N.I.N.A.) con watchdog di sicurezza integrato.
- **Bluetooth LE**: attivo in parallelo per compatibilità con app BLE / Android / Bluefy.

## Profili Hardware (`platformio.ini`)
- `diy` *(default)*: `HW_CONFIG_DIY` (`-DHW_CONFIG=2`)
- `pcb_v1_2`: `HW_CONFIG_PCB_V1_2` (`-DHW_CONFIG=1`)

## Compilazione & Flash da Terminale (PlatformIO)
```bash
# 1. Sincronizza la PWA DobsonPilot in data/ (compressa gzip per SPIFFS)
python scripts/sync_pwa.py

# 2. Compila il firmware DIY
pio run -e diy

# 3. Primo flash via USB (Firmware + Filesystem SPIFFS)
pio run -e diy -t upload
pio run -e diy -t uploadfs
```
Dopo il primo flash via USB, gli aggiornamenti firmware successivi possono essere caricati via WiFi su `http://192.168.4.1/update`.
