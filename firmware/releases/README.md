# Binari Pronti al Flash (`firmware/releases/`)

Questa cartella contiene i binari precompilati e pronti all'uso per **ESP32-S3 (Profilo DIY, `v0.2.0`)**:

| File | Uso | Indirizzo Flash |
| :--- | :--- | :---: |
| **`dobsonpilot-diy-merged.bin`** | **Primo flash via USB** (ESP32 Web Flasher / `esptool.py`) — include *Bootloader + Partizioni Dual-OTA + Firmware v0.2.0 + PWA in SPIFFS* | **`0x0`** |
| **`dobsonpilot-diy-ota.bin`** | **Aggiornamento WiFi OTA** da browser su `http://192.168.4.1/update` | *(automatico OTA)* |

### Flash Rapido da Browser (Consigliato)
Apri da **Chrome / Edge**:
👉 **https://debartoloa.github.io/DobsonPilot/flasher/**

### Flash Manuale con `esptool.py`
```bash
esptool.py --chip esp32s3 write_flash 0x0 dobsonpilot-diy-merged.bin
```
