/**
 * @file    uart_bus.h
 * @brief   Non-blocking hardware UART2 bus with Meade LX200 & :DP extensions,
 *          unified command-queue dispatch, safety watchdog, and diagnostics.
 */

#ifndef UART_BUS_H
#define UART_BUS_H

#include <stdint.h>
#include "esp_err.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief   Finite State Machine states for the external UART bus.
 */
typedef enum
{
    UART_BUS_IDLE = 0,
    UART_BUS_ACTIVE,
    UART_BUS_MOVING,
    UART_BUS_ERROR
} uart_bus_state_t;

/**
 * @brief   Explicit error codes reported by the UART bus diagnostics.
 */
typedef enum
{
    UART_ERR_NONE = 0,
    UART_ERR_OVERFLOW = 1,
    UART_ERR_PARSE = 2,
    UART_ERR_WATCHDOG = 3
} uart_bus_err_t;

/**
 * @brief   Diagnostic snapshot exposed via :DPSTAT# and HTTP /api/info.
 */
typedef struct
{
    uart_bus_state_t state;
    uart_bus_err_t last_error;
    uint32_t valid_packets;
    uint32_t malformed_packets;
    char last_cmd[32];
    uint8_t speed_level;
    int baud_rate;
    int tx_pin;
    int rx_pin;
} uart_bus_diag_t;

/**
 * @brief   Initialize UART2 peripheral and start the non-blocking parser/watchdog task.
 */
esp_err_t uart_bus_init(void);

/**
 * @brief   Copy a thread-safe snapshot of the current UART bus diagnostics.
 */
void uart_bus_get_diag(uart_bus_diag_t *out);

/**
 * @brief   Return human-readable FSM state name.
 */
const char *uart_bus_state_name(uart_bus_state_t st);

#ifdef __cplusplus
}
#endif

#endif /* UART_BUS_H */
