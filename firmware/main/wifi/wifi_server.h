/**
 * @file    wifi_server.h
 * @brief   WiFi SoftAP, HTTP/SPIFFS static server, WebSocket bridge, and Dual-OTA interface.
 */

#ifndef WIFI_SERVER_H
#define WIFI_SERVER_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include "esp_err.h"

#ifdef __cplusplus
extern "C" {
#endif

#ifndef FW_VERSION
#define FW_VERSION "0.2.0"
#endif

#define WIFI_AP_SSID        "DobsonPilot-AP"
#define WIFI_AP_PASS        "dobsonpilot"
#define WIFI_AP_CHANNEL     6
#define WIFI_AP_MAX_CONN    4

/**
 * @brief   Finite State Machine states for the WiFi / HTTP / OTA subsystem.
 */
typedef enum
{
    WIFI_FSM_IDLE = 0,
    WIFI_FSM_AP_STARTING,
    WIFI_FSM_AP_READY,
    WIFI_FSM_CLIENT_CONNECTED,
    WIFI_FSM_OTA_IN_PROGRESS,
    WIFI_FSM_ERROR
} wifi_fsm_state_t;

/**
 * @brief   Initialize SPIFFS, WiFi SoftAP (192.168.4.1), HTTP server, WebSocket (/ws), and OTA (/update).
 * @return  ESP_OK on success, or the first initialization error.
 */
esp_err_t wifi_server_init(void);

/**
 * @brief   Broadcast a telescope notification packet to all connected WebSocket clients.
 * @param   data Pointer to payload bytes.
 * @param   len  Payload length in bytes.
 */
void wifi_ws_notify_app(const uint8_t *data, size_t len);

/**
 * @brief   Return true if at least one WebSocket client is currently connected.
 */
bool wifi_ws_has_clients(void);

/**
 * @brief   Return the current WiFi subsystem FSM state.
 */
wifi_fsm_state_t wifi_server_get_state(void);

#ifdef __cplusplus
}
#endif

#endif /* WIFI_SERVER_H */
