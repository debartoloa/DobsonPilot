# Changelog

## [0.2.0] - 2026-12-02
### Added
- Bus seriale hardware UART2 (`GPIO 15` TX / `GPIO 16` RX, 9600 baud 8N1) non bloccante con parser a stati Meade LX200 (`0x06`, `:GVP#`, `:GVN#`, `:GA#`, `:GZ#`, `:GR#`, `:GD#`, `:Sr...#`, `:Sd...#`, `:MS#`, `:RG/C/M/S#`, `:Mn/s/e/w#`, `:Qn/s/e/w#`, `:Q#`) ed estensioni `:DPSTAT#`, `:DPTRK1/0#`, `:DPKA#`.
- Watchdog di sicurezza per movimenti manuali via UART (`1500 ms` con keep-alive, `10 s` max continuo) e diagnostica UART in `/api/info`.

## [0.1.0] - 2026-12-02
### Added
- Setup PlatformIO ESP-IDF (`diy` default e `pcb_v1_2`) con tabella partizioni Dual-OTA 4MB (`partitions_4MB.csv`).
- Modulo `wifi_server` con Macchina a Stati Finiti (`WIFI_FSM_*`), SoftAP `DobsonPilot-AP` (`192.168.4.1`, gateway `0.0.0.0`), WebSocket `/ws`, `GET /api/info`, `GET /update` e `POST /api/ota` con blocco motori di sicurezza.
- Server file statici SPIFFS con supporto `.gz` per servire la PWA DobsonPilot direttamente da ESP32-S3.
- Firma `FW_VER=0.1.0` incorporata nel binario `.bin`.
