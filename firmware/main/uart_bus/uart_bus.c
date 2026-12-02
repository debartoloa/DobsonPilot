/**
 * @file    uart_bus.c
 * @brief   Non-blocking hardware UART2 bus (Meade LX200 + :DP extensions)
 *          with stateful parser, unified command queue dispatch, and watchdog.
 */

#include "uart_bus.h"

#include "config.h"
#include "config/hw_config.h"
#include "mobile_app/headers/mobile_app_command_buffer.h"
#include "mobile_app/headers/mobile_app_commands.h"
#include "telescope/headers/telescope_coordinates.h"
#include "telescope/headers/telescope_stepper.h"
#include "wifi/wifi_server.h"

#include "driver/uart.h"
#include "esp_log.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#include <ctype.h>
#include <math.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static const char *TAG = "UART_BUS";

typedef enum
{
    PARSE_WAIT_START = 0,
    PARSE_IN_CMD,
    PARSE_OVERFLOW
} uart_parse_state_t;

static portMUX_TYPE s_diag_lock = portMUX_INITIALIZER_UNLOCKED;
static uart_bus_diag_t s_diag = {
    .state = UART_BUS_IDLE,
    .last_error = UART_ERR_NONE,
    .valid_packets = 0,
    .malformed_packets = 0,
    .last_cmd = "NONE",
    .speed_level = 3,
    .baud_rate = EXT_UART_BAUD_RATE,
    .tx_pin = EXT_UART_TX_PIN,
    .rx_pin = EXT_UART_RX_PIN,
};

/* Target coordinates set via :Sr and :Sd */
static bool s_target_ra_set = false;
static bool s_target_dec_set = false;
static int s_target_ra_h = 0, s_target_ra_m = 0, s_target_ra_s = 0;
static int s_target_dec_sign = 1;
static int s_target_dec_d = 0, s_target_dec_m = 0, s_target_dec_s = 0;

/* Manual motion axes & safety watchdog */
static int8_t s_axis_alt = 0; /* +1 North/Up, -1 South/Down */
static int8_t s_axis_az = 0;  /* +1 East/Right, -1 West/Left */
static bool s_manual_session_started = false;
static bool s_ka_mode = false;
static int64_t s_move_last_us = 0;
static int64_t s_last_app_ka_us = 0;

const char *uart_bus_state_name(uart_bus_state_t st)
{
    switch (st)
    {
        case UART_BUS_IDLE:   return "IDLE";
        case UART_BUS_ACTIVE: return "ACTIVE";
        case UART_BUS_MOVING: return "MOVING";
        case UART_BUS_ERROR:  return "ERROR";
        default:              return "UNKNOWN";
    }
}

static void uart_fsm_transition(uart_bus_state_t next, const char *reason)
{
    uart_bus_state_t prev;
    portENTER_CRITICAL(&s_diag_lock);
    prev = s_diag.state;
    s_diag.state = next;
    portEXIT_CRITICAL(&s_diag_lock);
    if (prev != next)
    {
        ESP_LOGI(TAG, "FSM: %s -> %s (%s)",
                 uart_bus_state_name(prev),
                 uart_bus_state_name(next),
                 reason ? reason : "");
    }
}

static void record_valid_cmd(const char *cmd)
{
    portENTER_CRITICAL(&s_diag_lock);
    s_diag.valid_packets++;
    s_diag.last_error = UART_ERR_NONE;
    strncpy(s_diag.last_cmd, cmd, sizeof(s_diag.last_cmd) - 1);
    s_diag.last_cmd[sizeof(s_diag.last_cmd) - 1] = '\0';
    portEXIT_CRITICAL(&s_diag_lock);
}

static void record_malformed(uart_bus_err_t err, const char *cmd)
{
    portENTER_CRITICAL(&s_diag_lock);
    s_diag.malformed_packets++;
    s_diag.last_error = err;
    if (cmd)
    {
        strncpy(s_diag.last_cmd, cmd, sizeof(s_diag.last_cmd) - 1);
        s_diag.last_cmd[sizeof(s_diag.last_cmd) - 1] = '\0';
    }
    portEXIT_CRITICAL(&s_diag_lock);
    uart_fsm_transition(UART_BUS_ERROR, "Malformed or overflow UART frame");
}

void uart_bus_get_diag(uart_bus_diag_t *out)
{
    if (!out) return;
    portENTER_CRITICAL(&s_diag_lock);
    *out = s_diag;
    portEXIT_CRITICAL(&s_diag_lock);
}

static void uart_send_str(const char *s)
{
    if (s && s[0] != '\0')
    {
        uart_write_bytes(EXT_UART_PORT, s, strlen(s));
    }
}

static void submit_app_cmd(const char *cmd)
{
    mobile_app_command_receive((const uint8_t *)cmd, strlen(cmd));
}

static void format_dms(double deg, bool is_alt, char *out, size_t out_sz)
{
    if (!isfinite(deg))
    {
        snprintf(out, out_sz, is_alt ? "+00*00'00#" : "000*00'00#");
        return;
    }

    if (!is_alt)
    {
        while (deg < 0.0) deg += 360.0;
        while (deg >= 360.0) deg -= 360.0;
    }

    char sign = (deg < 0.0) ? '-' : '+';
    double abs_deg = fabs(deg);
    int total_sec = (int)llround(abs_deg * 3600.0);
    int d = total_sec / 3600;
    int m = (total_sec % 3600) / 60;
    int s = total_sec % 60;

    if (is_alt)
    {
        snprintf(out, out_sz, "%c%02d*%02d'%02d#", sign, d, m, s);
    }
    else
    {
        snprintf(out, out_sz, "%03d*%02d'%02d#", d % 360, m, s);
    }
}

static void format_ra(double ra_hours, char *out, size_t out_sz)
{
    if (!isfinite(ra_hours))
    {
        snprintf(out, out_sz, "00:00:00#");
        return;
    }
    while (ra_hours < 0.0) ra_hours += 24.0;
    while (ra_hours >= 24.0) ra_hours -= 24.0;
    int total_sec = (int)llround(ra_hours * 3600.0);
    int h = (total_sec / 3600) % 24;
    int m = (total_sec % 3600) / 60;
    int s = total_sec % 60;
    snprintf(out, out_sz, "%02d:%02d:%02d#", h, m, s);
}

static void format_dec(double dec_deg, char *out, size_t out_sz)
{
    if (!isfinite(dec_deg))
    {
        snprintf(out, out_sz, "+00*00:00#");
        return;
    }
    char sign = (dec_deg < 0.0) ? '-' : '+';
    int total_sec = (int)llround(fabs(dec_deg) * 3600.0);
    int d = total_sec / 3600;
    if (d > 90) d = 90;
    int m = (total_sec % 3600) / 60;
    int s = total_sec % 60;
    snprintf(out, out_sz, "%c%02d*%02d:%02d#", sign, d, m, s);
}

static bool parse_sr_ra(const char *arg)
{
    int h = 0, m = 0, s = 0;
    float m_dec = 0.0f;
    if (sscanf(arg, "%d:%d:%d", &h, &m, &s) == 3)
    {
        if (h < 0 || h > 23 || m < 0 || m > 59 || s < 0 || s > 59) return false;
    }
    else if (sscanf(arg, "%d:%f", &h, &m_dec) == 2)
    {
        if (h < 0 || h > 23 || m_dec < 0.0f || m_dec >= 60.0f) return false;
        m = (int)m_dec;
        s = (int)lroundf((m_dec - (float)m) * 60.0f);
        if (s >= 60) { s = 0; m = (m + 1) % 60; }
    }
    else
    {
        return false;
    }
    s_target_ra_h = h;
    s_target_ra_m = m;
    s_target_ra_s = s;
    s_target_ra_set = true;
    return true;
}

static bool parse_sd_dec(const char *arg)
{
    const char *p = arg;
    int sign = 1;
    if (*p == '-') { sign = -1; p++; }
    else if (*p == '+') { p++; }

    int d = 0, m = 0, s = 0;
    char sep1 = 0, sep2 = 0;
    int matched = sscanf(p, "%d%c%d%c%d", &d, &sep1, &m, &sep2, &s);
    if (matched == 5)
    {
        /* Accepted */
    }
    else if (sscanf(p, "%d%c%d", &d, &sep1, &m) == 3)
    {
        s = 0;
    }
    else
    {
        return false;
    }

    if (d < 0 || d > 90 || m < 0 || m > 59 || s < 0 || s > 59) return false;
    if (d == 90 && (m > 0 || s > 0)) return false;

    s_target_dec_sign = sign;
    s_target_dec_d = d;
    s_target_dec_m = m;
    s_target_dec_s = s;
    s_target_dec_set = true;
    return true;
}

static void dispatch_manual_axes(void)
{
    if (s_axis_alt == 0 && s_axis_az == 0)
    {
        submit_app_cmd(APP_RX_APP_DIR_STOP);
        uart_fsm_transition(UART_BUS_ACTIVE, "Manual axes stopped");
        return;
    }

    if (!s_manual_session_started)
    {
        global_standalone_mode = false;
        mobile_app_command_connected();
        submit_app_cmd(APP_RX_APP_JOYSTICK_START);
        s_manual_session_started = true;
    }

    const char *dir_cmd = APP_RX_APP_DIR_STOP;
    if (s_axis_alt > 0 && s_axis_az == 0)      dir_cmd = APP_RX_APP_DIR_UP;
    else if (s_axis_alt < 0 && s_axis_az == 0) dir_cmd = APP_RX_APP_DIR_DOWN;
    else if (s_axis_alt == 0 && s_axis_az < 0) dir_cmd = APP_RX_APP_DIR_LEFT;
    else if (s_axis_alt == 0 && s_axis_az > 0) dir_cmd = APP_RX_APP_DIR_RIGHT;
    else if (s_axis_alt > 0 && s_axis_az < 0)  dir_cmd = APP_RX_APP_DIR_ULEFT;
    else if (s_axis_alt > 0 && s_axis_az > 0)  dir_cmd = APP_RX_APP_DIR_URIGHT;
    else if (s_axis_alt < 0 && s_axis_az < 0)  dir_cmd = APP_RX_APP_DIR_DLEFT;
    else if (s_axis_alt < 0 && s_axis_az > 0)  dir_cmd = APP_RX_APP_DIR_DRIGHT;

    submit_app_cmd(dir_cmd);
    int64_t now_us = esp_timer_get_time();
    s_move_last_us = now_us;
    s_last_app_ka_us = now_us;
    uart_fsm_transition(UART_BUS_MOVING, dir_cmd);
}

static void emergency_stop_all(void)
{
    telescope_request_goto_stop();
    submit_app_cmd(APP_RX_STOP_GOTO);
    submit_app_cmd(APP_RX_APP_DIR_STOP);
    s_axis_alt = 0;
    s_axis_az = 0;
    s_manual_session_started = false;
    s_ka_mode = false;
}

static void handle_lx200_frame(const char *cmd)
{
    char resp[192];

    /* 1. Emergency stop (:Q#) - highest priority */
    if (strcmp(cmd, "Q") == 0)
    {
        emergency_stop_all();
        record_valid_cmd(":Q#");
        uart_fsm_transition(UART_BUS_IDLE, "Emergency stop :Q#");
        return;
    }

    /* 2. Handshake & Info */
    if (strcmp(cmd, "GVP") == 0)
    {
        record_valid_cmd(":GVP#");
        uart_send_str("DobsonPilot#");
        if (s_diag.state == UART_BUS_IDLE) uart_fsm_transition(UART_BUS_ACTIVE, ":GVP#");
        return;
    }
    if (strcmp(cmd, "GVN") == 0)
    {
        record_valid_cmd(":GVN#");
        snprintf(resp, sizeof(resp), "v%s#", FW_VERSION);
        uart_send_str(resp);
        return;
    }

    /* 3. Current coordinates */
    if (strcmp(cmd, "GA") == 0)
    {
        record_valid_cmd(":GA#");
        format_dms(global_possition.alt, true, resp, sizeof(resp));
        uart_send_str(resp);
        return;
    }
    if (strcmp(cmd, "GZ") == 0)
    {
        record_valid_cmd(":GZ#");
        format_dms(global_possition.az, false, resp, sizeof(resp));
        uart_send_str(resp);
        return;
    }
    if (strcmp(cmd, "GR") == 0 || strcmp(cmd, "GD") == 0)
    {
        RADec eq = altaz_to_radec(global_possition, global_latitude, global_lst);
        if (cmd[1] == 'R')
        {
            record_valid_cmd(":GR#");
            format_ra(eq.ra, resp, sizeof(resp));
        }
        else
        {
            record_valid_cmd(":GD#");
            format_dec(eq.dec, resp, sizeof(resp));
        }
        uart_send_str(resp);
        return;
    }

    /* 4. Target Set & GoTo */
    if (strncmp(cmd, "Sr", 2) == 0)
    {
        bool ok = parse_sr_ra(cmd + 2);
        record_valid_cmd(":Sr#");
        uart_send_str(ok ? "1" : "0");
        return;
    }
    if (strncmp(cmd, "Sd", 2) == 0)
    {
        bool ok = parse_sd_dec(cmd + 2);
        record_valid_cmd(":Sd#");
        uart_send_str(ok ? "1" : "0");
        return;
    }
    if (strcmp(cmd, "MS") == 0)
    {
        record_valid_cmd(":MS#");
        if (!s_target_ra_set || !s_target_dec_set)
        {
            uart_send_str("1Target not set#");
            return;
        }
        if (global_esp_busy)
        {
            uart_send_str("1Telescope busy#");
            return;
        }

        double ra_h = hms_to_double(s_target_ra_h, s_target_ra_m, s_target_ra_s);
        double dec_d = dms_to_double(s_target_dec_sign * s_target_dec_d, s_target_dec_m, s_target_dec_s);
        if (s_target_dec_sign < 0 && s_target_dec_d == 0)
        {
            dec_d = -dms_to_double(0, s_target_dec_m, s_target_dec_s);
        }
        AltAz target_aa = radec_to_altaz((RADec){.ra = ra_h, .dec = dec_d}, global_latitude, global_lst);
        if (isfinite(target_aa.alt) && target_aa.alt < 0.0)
        {
            uart_send_str("1Below horizon#");
            return;
        }

        int d_out = s_target_dec_d;
        int m_out = s_target_dec_m;
        int s_out = s_target_dec_s;
        if (s_target_dec_sign < 0)
        {
            if (d_out > 0) d_out = -d_out;
            else if (m_out > 0) m_out = -m_out;
            else if (s_out > 0) s_out = -s_out;
        }

        char goto_cmd[MAX_COMMAND_LENGTH];
        snprintf(goto_cmd, sizeof(goto_cmd), "%s%s %d %d %d %d %d %d",
                 APP_COMMAND_PREFIX, APP_CMD_GOTO_ANY_OBJECT,
                 s_target_ra_h, s_target_ra_m, s_target_ra_s,
                 d_out, m_out, s_out);
        submit_app_cmd(goto_cmd);
        uart_fsm_transition(UART_BUS_ACTIVE, "GoTo started via :MS#");
        uart_send_str("0");
        return;
    }

    /* 5. Speed Profiles */
    if (strcmp(cmd, "RG") == 0 || strcmp(cmd, "RC") == 0 ||
        strcmp(cmd, "RM") == 0 || strcmp(cmd, "RS") == 0)
    {
        uint8_t lvl = 3;
        if (cmd[1] == 'G') lvl = 1;
        else if (cmd[1] == 'C') lvl = 2;
        else if (cmd[1] == 'M') lvl = 4;
        else if (cmd[1] == 'S') lvl = 5;

        portENTER_CRITICAL(&s_diag_lock);
        s_diag.speed_level = lvl;
        portEXIT_CRITICAL(&s_diag_lock);

        char spd_cmd[32];
        snprintf(spd_cmd, sizeof(spd_cmd), "%s %u", APP_RX_APP_SPEED, (unsigned)lvl);
        submit_app_cmd(spd_cmd);
        record_valid_cmd(cmd[1] == 'G' ? ":RG#" : cmd[1] == 'C' ? ":RC#" : cmd[1] == 'M' ? ":RM#" : ":RS#");
        return;
    }

    /* 6. Directional Move & Axis Stop */
    if (strcmp(cmd, "Mn") == 0) { s_axis_alt = 1;  record_valid_cmd(":Mn#"); dispatch_manual_axes(); return; }
    if (strcmp(cmd, "Ms") == 0) { s_axis_alt = -1; record_valid_cmd(":Ms#"); dispatch_manual_axes(); return; }
    if (strcmp(cmd, "Me") == 0) { s_axis_az = 1;   record_valid_cmd(":Me#"); dispatch_manual_axes(); return; }
    if (strcmp(cmd, "Mw") == 0) { s_axis_az = -1;  record_valid_cmd(":Mw#"); dispatch_manual_axes(); return; }

    if (strcmp(cmd, "Qn") == 0 || strcmp(cmd, "Qs") == 0)
    {
        s_axis_alt = 0;
        record_valid_cmd(cmd[1] == 'n' ? ":Qn#" : ":Qs#");
        dispatch_manual_axes();
        return;
    }
    if (strcmp(cmd, "Qe") == 0 || strcmp(cmd, "Qw") == 0)
    {
        s_axis_az = 0;
        record_valid_cmd(cmd[1] == 'e' ? ":Qe#" : ":Qw#");
        dispatch_manual_axes();
        return;
    }

    /* 7. Custom DobsonPilot Extensions (:DP...#) */
    if (strcmp(cmd, "DPSTAT") == 0)
    {
        record_valid_cmd(":DPSTAT#");
        uart_bus_diag_t d;
        uart_bus_get_diag(&d);
        snprintf(resp, sizeof(resp),
                 "{\"fsm\":\"%s\",\"trk\":\"%s\",\"spd\":%u,\"bus\":\"%s\","
                 "\"err\":%d,\"ok\":%lu,\"bad\":%lu,\"batt\":null}#",
                 uart_bus_state_name(d.state),
                 global_status_is_tracking_active ? "TRACKING_ON" : "TRACKING_OFF",
                 (unsigned)d.speed_level,
                 uart_bus_state_name(d.state),
                 (int)d.last_error,
                 (unsigned long)d.valid_packets,
                 (unsigned long)d.malformed_packets);
        uart_send_str(resp);
        return;
    }
    if (strcmp(cmd, "DPTRK1") == 0)
    {
        record_valid_cmd(":DPTRK1#");
        submit_app_cmd(APP_RX_APP_START_TRACKING);
        uart_send_str("1#");
        return;
    }
    if (strcmp(cmd, "DPTRK0") == 0)
    {
        record_valid_cmd(":DPTRK0#");
        submit_app_cmd(APP_RX_NONE);
        uart_send_str("1#");
        return;
    }
    if (strcmp(cmd, "DPKA") == 0)
    {
        s_ka_mode = true;
        s_move_last_us = esp_timer_get_time();
        record_valid_cmd(":DPKA#");
        uart_send_str("1#");
        return;
    }

    /* Unknown command */
    record_malformed(UART_ERR_PARSE, cmd);
}

static void uart_bus_task(void *arg)
{
    uint8_t rx_chunk[64];
    char line_buf[EXT_UART_LINE_MAX];
    size_t line_len = 0;
    uart_parse_state_t pstate = PARSE_WAIT_START;

    while (1)
    {
        int len = uart_read_bytes(EXT_UART_PORT, rx_chunk, sizeof(rx_chunk), pdMS_TO_TICKS(10));
        for (int i = 0; i < len; i++)
        {
            uint8_t ch = rx_chunk[i];

            if (pstate == PARSE_WAIT_START)
            {
                if (ch == 0x06) /* ACK */
                {
                    record_valid_cmd("ACK");
                    uart_send_str("A");
                    if (s_diag.state == UART_BUS_IDLE)
                    {
                        uart_fsm_transition(UART_BUS_ACTIVE, "ACK received");
                    }
                }
                else if (ch == ':')
                {
                    line_len = 0;
                    pstate = PARSE_IN_CMD;
                }
            }
            else if (pstate == PARSE_IN_CMD)
            {
                if (ch == '#')
                {
                    line_buf[line_len] = '\0';
                    pstate = PARSE_WAIT_START;
                    if (line_len > 0)
                    {
                        handle_lx200_frame(line_buf);
                    }
                    else
                    {
                        record_malformed(UART_ERR_PARSE, "EMPTY");
                    }
                }
                else if (ch == ':')
                {
                    /* Restart frame cleanly on unexpected ':' */
                    line_len = 0;
                }
                else if (line_len < sizeof(line_buf) - 1)
                {
                    line_buf[line_len++] = (char)ch;
                }
                else
                {
                    pstate = PARSE_OVERFLOW;
                    record_malformed(UART_ERR_OVERFLOW, "OVERFLOW");
                }
            }
            else /* PARSE_OVERFLOW */
            {
                if (ch == '#')
                {
                    pstate = PARSE_WAIT_START;
                    line_len = 0;
                }
            }
        }

        /* Non-blocking safety watchdog & internal app keep-alive */
        if (s_axis_alt != 0 || s_axis_az != 0)
        {
            int64_t now_us = esp_timer_get_time();
            int64_t timeout_us = (int64_t)(s_ka_mode ? EXT_UART_WATCHDOG_KA_MS : EXT_UART_WATCHDOG_MAX_MS) * 1000LL;
            if ((now_us - s_move_last_us) >= timeout_us)
            {
                emergency_stop_all();
                portENTER_CRITICAL(&s_diag_lock);
                s_diag.last_error = UART_ERR_WATCHDOG;
                portEXIT_CRITICAL(&s_diag_lock);
                uart_fsm_transition(UART_BUS_ERROR, "UART manual move safety watchdog expired");
                ESP_LOGW(TAG, "Watchdog stopped UART manual motion after timeout");
            }
            else if ((now_us - s_last_app_ka_us) >= 1000000LL)
            {
                submit_app_cmd(APP_RX_APP_KEEPALIVE);
                s_last_app_ka_us = now_us;
            }
        }
    }
}

esp_err_t uart_bus_init(void)
{
    const uart_config_t uart_cfg = {
        .baud_rate = EXT_UART_BAUD_RATE,
        .data_bits = UART_DATA_8_BITS,
        .parity    = UART_PARITY_DISABLE,
        .stop_bits = UART_STOP_BITS_1,
        .flow_ctrl = UART_HW_FLOWCTRL_DISABLE,
        .source_clk = UART_SCLK_DEFAULT,
    };

    esp_err_t ret = uart_driver_install(EXT_UART_PORT, EXT_UART_RX_BUF_SIZE, 0, 0, NULL, 0);
    if (ret != ESP_OK)
    {
        ESP_LOGE(TAG, "uart_driver_install failed: %s", esp_err_to_name(ret));
        return ret;
    }

    ret = uart_param_config(EXT_UART_PORT, &uart_cfg);
    if (ret != ESP_OK)
    {
        ESP_LOGE(TAG, "uart_param_config failed: %s", esp_err_to_name(ret));
        return ret;
    }

    ret = uart_set_pin(EXT_UART_PORT, EXT_UART_TX_PIN, EXT_UART_RX_PIN, UART_PIN_NO_CHANGE, UART_PIN_NO_CHANGE);
    if (ret != ESP_OK)
    {
        ESP_LOGE(TAG, "uart_set_pin failed: %s", esp_err_to_name(ret));
        return ret;
    }

    BaseType_t ok = xTaskCreate(uart_bus_task, "uart_bus_task", 4096, NULL, 6, NULL);
    if (ok != pdPASS)
    {
        ESP_LOGE(TAG, "Failed to create uart_bus_task");
        return ESP_ERR_NO_MEM;
    }

    ESP_LOGI(TAG, "UART2 LX200/:DP bus ready (TX=GPIO%d, RX=GPIO%d, %d 8N1)",
             EXT_UART_TX_PIN, EXT_UART_RX_PIN, EXT_UART_BAUD_RATE);
    return ESP_OK;
}
