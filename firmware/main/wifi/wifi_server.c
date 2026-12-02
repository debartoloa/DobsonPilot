/**
 * @file    wifi_server.c
 * @brief   WiFi SoftAP, SPIFFS static PWA server, WebSocket bridge, and Dual-OTA updater.
 */

#include "wifi_server.h"

#include "uart_bus/uart_bus.h"

#include "config.h"
#include "config/hw_config.h"
#include "mobile_app/headers/mobile_app_command_buffer.h"
#include "telescope/headers/telescope_stepper.h"

#include "driver/gpio.h"
#include "esp_event.h"
#include "esp_http_server.h"
#include "esp_log.h"
#include "esp_mac.h"
#include "esp_netif.h"
#include "esp_ota_ops.h"
#include "esp_spiffs.h"
#include "esp_system.h"
#include "esp_wifi.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "lwip/ip4_addr.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

static const char *TAG = "WIFI_SERVER";

/* Embedded firmware version signature extractable directly from .bin */
static const char __attribute__((used)) FW_VERSION_SIGNATURE[] = "FW_VER=" FW_VERSION;

#define MAX_WS_CLIENTS 4
#define OTA_BUF_SIZE   4096

extern bool global_ble_is_connected;

static httpd_handle_t s_httpd = NULL;
static int s_ws_fds[MAX_WS_CLIENTS] = {-1, -1, -1, -1};
static portMUX_TYPE s_ws_lock = portMUX_INITIALIZER_UNLOCKED;
static wifi_fsm_state_t s_fsm_state = WIFI_FSM_IDLE;
static bool s_spiffs_mounted = false;

static const char *fsm_state_name(wifi_fsm_state_t state)
{
    switch (state)
    {
        case WIFI_FSM_IDLE:             return "IDLE";
        case WIFI_FSM_AP_STARTING:      return "AP_STARTING";
        case WIFI_FSM_AP_READY:         return "AP_READY";
        case WIFI_FSM_CLIENT_CONNECTED: return "CLIENT_CONNECTED";
        case WIFI_FSM_OTA_IN_PROGRESS:  return "OTA_IN_PROGRESS";
        case WIFI_FSM_ERROR:            return "ERROR";
        default:                        return "UNKNOWN";
    }
}

static void wifi_fsm_transition(wifi_fsm_state_t next_state, const char *reason)
{
    wifi_fsm_state_t prev = s_fsm_state;
    if (prev != next_state)
    {
        s_fsm_state = next_state;
        ESP_LOGI(TAG, "FSM: %s -> %s (%s)",
                 fsm_state_name(prev),
                 fsm_state_name(next_state),
                 reason ? reason : "");
    }
}

wifi_fsm_state_t wifi_server_get_state(void)
{
    return s_fsm_state;
}

static int ws_count_locked(void)
{
    int count = 0;
    for (int i = 0; i < MAX_WS_CLIENTS; i++)
    {
        if (s_ws_fds[i] >= 0) count++;
    }
    return count;
}

static void ws_add_fd(int fd)
{
    bool first_client = false;
    portENTER_CRITICAL(&s_ws_lock);
    bool already = false;
    int empty_idx = -1;
    for (int i = 0; i < MAX_WS_CLIENTS; i++)
    {
        if (s_ws_fds[i] == fd)
        {
            already = true;
            break;
        }
        if (s_ws_fds[i] < 0 && empty_idx < 0)
        {
            empty_idx = i;
        }
    }
    if (!already && empty_idx >= 0)
    {
        int before = ws_count_locked();
        s_ws_fds[empty_idx] = fd;
        first_client = (before == 0);
    }
    portEXIT_CRITICAL(&s_ws_lock);

    if (first_client)
    {
        global_standalone_mode = false;
        mobile_app_command_connected();
        wifi_fsm_transition(WIFI_FSM_CLIENT_CONNECTED, "WebSocket client connected");
    }
}

static void ws_remove_fd(int fd)
{
    bool was_present = false;
    int remaining = 0;
    portENTER_CRITICAL(&s_ws_lock);
    for (int i = 0; i < MAX_WS_CLIENTS; i++)
    {
        if (s_ws_fds[i] == fd)
        {
            s_ws_fds[i] = -1;
            was_present = true;
        }
    }
    remaining = ws_count_locked();
    portEXIT_CRITICAL(&s_ws_lock);

    if (was_present)
    {
        ESP_LOGI(TAG, "WebSocket client closed (fd=%d, remaining=%d)", fd, remaining);
    }
    if (was_present && remaining == 0)
    {
        if (!global_ble_is_connected)
        {
            mobile_app_command_disconnected();
        }
        if (s_fsm_state == WIFI_FSM_CLIENT_CONNECTED)
        {
            wifi_fsm_transition(WIFI_FSM_AP_READY, "All WebSocket clients disconnected");
        }
    }
}

static void ws_close_fn(httpd_handle_t hd, int sockfd)
{
    ws_remove_fd(sockfd);
    close(sockfd);
}

bool wifi_ws_has_clients(void)
{
    portENTER_CRITICAL(&s_ws_lock);
    int c = ws_count_locked();
    portEXIT_CRITICAL(&s_ws_lock);
    return c > 0;
}

void wifi_ws_notify_app(const uint8_t *data, size_t len)
{
    if (!s_httpd || !data || len == 0)
    {
        return;
    }

    int fds[MAX_WS_CLIENTS];
    int n = 0;
    portENTER_CRITICAL(&s_ws_lock);
    for (int i = 0; i < MAX_WS_CLIENTS; i++)
    {
        if (s_ws_fds[i] >= 0)
        {
            fds[n++] = s_ws_fds[i];
        }
    }
    portEXIT_CRITICAL(&s_ws_lock);

    if (n == 0)
    {
        return;
    }

    httpd_ws_frame_t ws_pkt = {
        .final = true,
        .fragmented = false,
        .type = HTTPD_WS_TYPE_BINARY,
        .payload = (uint8_t *)data,
        .len = len,
    };

    for (int i = 0; i < n; i++)
    {
        esp_err_t err = httpd_ws_send_frame_async(s_httpd, fds[i], &ws_pkt);
        if (err != ESP_OK)
        {
            ws_remove_fd(fds[i]);
        }
    }
}

static esp_err_t ws_handler(httpd_req_t *req)
{
    if (req->method == HTTP_GET)
    {
        int fd = httpd_req_to_sockfd(req);
        ws_add_fd(fd);
        ESP_LOGI(TAG, "WebSocket handshake OK (fd=%d)", fd);
        return ESP_OK;
    }

    httpd_ws_frame_t ws_pkt;
    memset(&ws_pkt, 0, sizeof(httpd_ws_frame_t));
    ws_pkt.type = HTTPD_WS_TYPE_TEXT;

    esp_err_t ret = httpd_ws_recv_frame(req, &ws_pkt, 0);
    if (ret != ESP_OK)
    {
        return ret;
    }

    if (ws_pkt.len > 0)
    {
        size_t alloc_len = ws_pkt.len + 1;
        uint8_t *buf = malloc(alloc_len);
        if (!buf)
        {
            return ESP_ERR_NO_MEM;
        }
        ws_pkt.payload = buf;
        ret = httpd_ws_recv_frame(req, &ws_pkt, ws_pkt.len);
        if (ret == ESP_OK)
        {
            buf[ws_pkt.len] = '\0';
            if (ws_pkt.type == HTTPD_WS_TYPE_TEXT || ws_pkt.type == HTTPD_WS_TYPE_BINARY)
            {
                ESP_LOGI(TAG, "WS RX (%u B): %.*s", (unsigned)ws_pkt.len, (int)ws_pkt.len, (char *)buf);
                mobile_app_command_receive(buf, ws_pkt.len);
            }
            else if (ws_pkt.type == HTTPD_WS_TYPE_CLOSE)
            {
                ws_remove_fd(httpd_req_to_sockfd(req));
            }
        }
        free(buf);
    }
    return ret;
}

static esp_err_t api_info_handler(httpd_req_t *req)
{
    int ws_clients = 0;
    portENTER_CRITICAL(&s_ws_lock);
    ws_clients = ws_count_locked();
    portEXIT_CRITICAL(&s_ws_lock);

    uart_bus_diag_t ud;
    uart_bus_get_diag(&ud);

    const char *hw_profile = (HW_CONFIG == HW_CONFIG_DIY) ? "DIY" : "PCB_V1_2";
    char json[512];
    snprintf(json, sizeof(json),
             "{\"fw_version\":\"%s\",\"hw_profile\":\"%s\",\"ssid\":\"%s\","
             "\"ip\":\"192.168.4.1\",\"ws_clients\":%d,\"ble_connected\":%s,"
             "\"spiffs_mounted\":%s,\"fsm_state\":\"%s\","
             "\"uart\":{\"state\":\"%s\",\"last_cmd\":\"%s\",\"valid\":%lu,"
             "\"malformed\":%lu,\"error\":%d,\"baud\":%d,\"tx\":%d,\"rx\":%d}}",
             FW_VERSION,
             hw_profile,
             WIFI_AP_SSID,
             ws_clients,
             global_ble_is_connected ? "true" : "false",
             s_spiffs_mounted ? "true" : "false",
             fsm_state_name(s_fsm_state),
             uart_bus_state_name(ud.state),
             ud.last_cmd,
             (unsigned long)ud.valid_packets,
             (unsigned long)ud.malformed_packets,
             (int)ud.last_error,
             ud.baud_rate,
             ud.tx_pin,
             ud.rx_pin);

    httpd_resp_set_type(req, "application/json");
    httpd_resp_set_hdr(req, "Cache-Control", "no-store");
    httpd_resp_set_hdr(req, "Connection", "close");
    return httpd_resp_sendstr(req, json);
}

static const char OTA_HTML[] =
    "<!DOCTYPE html><html lang='it'><head><meta charset='utf-8'>"
    "<meta name='viewport' content='width=device-width,initial-scale=1'>"
    "<title>DobsonPilot OTA Update</title>"
    "<style>"
    "body{margin:0;padding:24px;background:#060b16;color:#f1f5f9;font-family:-apple-system,sans-serif;}"
    ".card{max-width:440px;margin:20px auto;padding:22px;background:#0f172a;border:1px solid #334155;border-radius:16px;}"
    "h1{font-size:1.25rem;margin:0 0 8px;color:#fbbf24;}"
    "p{color:#94a3b8;font-size:.9rem;line-height:1.45;}"
    "input[type=file]{width:100%;margin:14px 0;padding:10px;background:#1e293b;color:#f1f5f9;border-radius:10px;border:1px solid #475569;box-sizing:border-box;font-size:16px;}"
    "button{width:100%;padding:14px;border:0;border-radius:12px;background:#f59e0b;color:#060b16;font-weight:700;font-size:1rem;cursor:pointer;}"
    "button:disabled{opacity:.5;cursor:not-allowed;}"
    ".bar{height:10px;background:#1e293b;border-radius:999px;overflow:hidden;margin:14px 0;display:none;}"
    ".fill{height:100%;width:0;background:#22c55e;transition:width .15s;}"
    ".msg{margin-top:12px;padding:10px;border-radius:10px;font-size:.88rem;display:none;}"
    ".err{background:rgba(239,68,68,.15);border:1px solid #ef4444;color:#fca5a5;}"
    ".ok{background:rgba(34,197,94,.15);border:1px solid #22c55e;color:#86efac;}"
    "a{color:#93c5fd;display:inline-block;margin-top:14px;font-size:.9rem;}"
    "</style></head><body><div class='card'>"
    "<h1>Aggiornamento Firmware OTA</h1>"
    "<p>Versione corrente: <strong>FW v" FW_VERSION "</strong><br>"
    "Seleziona il file <code>firmware.bin</code> compilato per ESP32-S3.</p>"
    "<input id='file' type='file' accept='.bin'>"
    "<button id='btn'>Avvia Aggiornamento OTA</button>"
    "<div class='bar' id='bar'><div class='fill' id='fill'></div></div>"
    "<div class='msg' id='msg'></div>"
    "<a href='/'>&larr; Torna a DobsonPilot</a>"
    "</div><script>"
    "const f=document.getElementById('file'),b=document.getElementById('btn'),"
    "bar=document.getElementById('bar'),fill=document.getElementById('fill'),msg=document.getElementById('msg');"
    "function show(t,ok){msg.textContent=t;msg.className='msg '+(ok?'ok':'err');msg.style.display='block';}"
    "b.onclick=()=>{if(!f.files[0]){show('Seleziona prima un file .bin',false);return;}"
    "b.disabled=true;b.textContent='Caricamento in corso...';bar.style.display='block';msg.style.display='none';"
    "const x=new XMLHttpRequest();x.open('POST','/api/ota');"
    "x.upload.onprogress=e=>{if(e.lengthComputable)fill.style.width=Math.round(e.loaded/e.total*100)+'%';};"
    "x.onload=()=>{if(x.status===200){fill.style.width='100%';show('OTA completato! Riavvio in corso...',true);}"
    "else{b.disabled=false;b.textContent='Avvia Aggiornamento OTA';show('Errore HTTP '+x.status+': '+x.responseText,false);}};"
    "x.onerror=()=>{b.disabled=false;b.textContent='Avvia Aggiornamento OTA';show('Errore di rete o timeout durante OTA',false);};"
    "x.send(f.files[0]);};</script></body></html>";

static esp_err_t update_page_handler(httpd_req_t *req)
{
    httpd_resp_set_type(req, "text/html");
    httpd_resp_set_hdr(req, "Cache-Control", "no-store");
    return httpd_resp_sendstr(req, OTA_HTML);
}

static void disable_motors_for_ota(void)
{
    telescope_request_goto_stop();
    gpio_set_level(ENABLE_PIN_1, 1);
    gpio_set_level(ENABLE_PIN_2, 1);
#ifdef ENABLE_PIN_3
    gpio_set_level(ENABLE_PIN_3, 1);
#endif
}

static void ota_restart_task(void *arg)
{
    vTaskDelay(pdMS_TO_TICKS(600));
    esp_restart();
}

static esp_err_t api_ota_handler(httpd_req_t *req)
{
    if (req->content_len <= 0)
    {
        httpd_resp_send_err(req, HTTPD_400_BAD_REQUEST, "Empty firmware payload");
        return ESP_FAIL;
    }

    const esp_partition_t *update_part = esp_ota_get_next_update_partition(NULL);
    if (!update_part)
    {
        wifi_fsm_transition(WIFI_FSM_ERROR, "No OTA partition found");
        httpd_resp_send_err(req, HTTPD_500_INTERNAL_SERVER_ERROR, "No OTA partition available");
        return ESP_FAIL;
    }

    wifi_fsm_transition(WIFI_FSM_OTA_IN_PROGRESS, "Starting OTA update");
    disable_motors_for_ota();

    esp_ota_handle_t ota_handle = 0;
    esp_err_t err = esp_ota_begin(update_part, OTA_WITH_SEQUENTIAL_WRITES, &ota_handle);
    if (err != ESP_OK)
    {
        wifi_fsm_transition(WIFI_FSM_ERROR, esp_err_to_name(err));
        httpd_resp_send_err(req, HTTPD_500_INTERNAL_SERVER_ERROR, esp_err_to_name(err));
        return ESP_FAIL;
    }

    char *buf = malloc(OTA_BUF_SIZE);
    if (!buf)
    {
        esp_ota_abort(ota_handle);
        wifi_fsm_transition(WIFI_FSM_ERROR, "OTA OOM");
        httpd_resp_send_err(req, HTTPD_500_INTERNAL_SERVER_ERROR, "Out of memory");
        return ESP_FAIL;
    }

    int remaining = req->content_len;
    while (remaining > 0)
    {
        int to_read = (remaining > OTA_BUF_SIZE) ? OTA_BUF_SIZE : remaining;
        int received = httpd_req_recv(req, buf, to_read);
        if (received <= 0)
        {
            if (received == HTTPD_SOCK_ERR_TIMEOUT)
            {
                continue;
            }
            free(buf);
            esp_ota_abort(ota_handle);
            wifi_fsm_transition(WIFI_FSM_ERROR, "OTA receive failed");
            httpd_resp_send_err(req, HTTPD_500_INTERNAL_SERVER_ERROR, "Receive error");
            return ESP_FAIL;
        }

        err = esp_ota_write(ota_handle, buf, received);
        if (err != ESP_OK)
        {
            free(buf);
            esp_ota_abort(ota_handle);
            wifi_fsm_transition(WIFI_FSM_ERROR, esp_err_to_name(err));
            httpd_resp_send_err(req, HTTPD_500_INTERNAL_SERVER_ERROR, esp_err_to_name(err));
            return ESP_FAIL;
        }
        remaining -= received;
    }
    free(buf);

    err = esp_ota_end(ota_handle);
    if (err != ESP_OK)
    {
        wifi_fsm_transition(WIFI_FSM_ERROR, esp_err_to_name(err));
        httpd_resp_send_err(req, HTTPD_400_BAD_REQUEST, esp_err_to_name(err));
        return ESP_FAIL;
    }

    err = esp_ota_set_boot_partition(update_part);
    if (err != ESP_OK)
    {
        wifi_fsm_transition(WIFI_FSM_ERROR, esp_err_to_name(err));
        httpd_resp_send_err(req, HTTPD_500_INTERNAL_SERVER_ERROR, esp_err_to_name(err));
        return ESP_FAIL;
    }

    httpd_resp_set_type(req, "application/json");
    httpd_resp_sendstr(req, "{\"status\":\"ok\",\"rebooting\":true}");
    xTaskCreate(ota_restart_task, "ota_restart", 2048, NULL, 5, NULL);
    return ESP_OK;
}

static const char *get_mime_type(const char *path)
{
    if (strstr(path, ".html")) return "text/html; charset=utf-8";
    if (strstr(path, ".css"))  return "text/css; charset=utf-8";
    if (strstr(path, ".json")) return "application/json; charset=utf-8";
    if (strstr(path, ".js"))   return "application/javascript; charset=utf-8";
    if (strstr(path, ".svg"))  return "image/svg+xml";
    if (strstr(path, ".png"))  return "image/png";
    if (strstr(path, ".webmanifest")) return "application/manifest+json";
    return "application/octet-stream";
}

static esp_err_t static_file_handler(httpd_req_t *req)
{
    if (!s_spiffs_mounted)
    {
        httpd_resp_send_err(req, HTTPD_404_NOT_FOUND, "SPIFFS not mounted");
        return ESP_FAIL;
    }

    char clean_uri[128];
    strncpy(clean_uri, req->uri, sizeof(clean_uri) - 1);
    clean_uri[sizeof(clean_uri) - 1] = '\0';

    char *q = strchr(clean_uri, '?');
    if (q) *q = '\0';

    if (strcmp(clean_uri, "/") == 0)
    {
        strcpy(clean_uri, "/index.html");
    }

    char filepath[160];
    struct stat st;
    bool is_gzip = false;

    snprintf(filepath, sizeof(filepath), "/spiffs%s.gz", clean_uri);
    if (stat(filepath, &st) == 0)
    {
        is_gzip = true;
    }
    else
    {
        snprintf(filepath, sizeof(filepath), "/spiffs%s", clean_uri);
        if (stat(filepath, &st) != 0)
        {
            bool found_mapped = false;
            FILE *mf = fopen("/spiffs/d/map.txt", "r");
            if (mf)
            {
                char line[192];
                while (fgets(line, sizeof(line), mf))
                {
                    char *tab = strchr(line, '\t');
                    if (!tab) continue;
                    *tab = '\0';
                    char *target = tab + 1;
                    size_t tlen = strlen(target);
                    while (tlen > 0 && (target[tlen - 1] == '\n' || target[tlen - 1] == '\r'))
                    {
                        target[--tlen] = '\0';
                    }
                    if (strcmp(line, clean_uri) == 0)
                    {
                        snprintf(filepath, sizeof(filepath), "/spiffs%s", target);
                        is_gzip = (tlen > 3 && strcmp(target + tlen - 3, ".gz") == 0);
                        found_mapped = (stat(filepath, &st) == 0);
                        break;
                    }
                }
                fclose(mf);
            }
            if (!found_mapped)
            {
                ESP_LOGW(TAG, "HTTP 404: %s", clean_uri);
                httpd_resp_send_err(req, HTTPD_404_NOT_FOUND, "File not found");
                return ESP_FAIL;
            }
        }
    }

    FILE *f = fopen(filepath, "rb");
    if (!f)
    {
        ESP_LOGE(TAG, "HTTP 500 cannot open: %s", filepath);
        httpd_resp_send_err(req, HTTPD_500_INTERNAL_SERVER_ERROR, "Cannot open file");
        return ESP_FAIL;
    }

    httpd_resp_set_type(req, get_mime_type(clean_uri));
    if (is_gzip)
    {
        httpd_resp_set_hdr(req, "Content-Encoding", "gzip");
    }
    httpd_resp_set_hdr(req, "Cache-Control", "no-cache");
    httpd_resp_set_hdr(req, "Access-Control-Allow-Origin", "*");
    httpd_resp_set_hdr(req, "Connection", "close");

    char *chunk = malloc(4096);
    if (!chunk)
    {
        fclose(f);
        httpd_resp_send_err(req, HTTPD_500_INTERNAL_SERVER_ERROR, "OOM");
        return ESP_FAIL;
    }
    size_t read_bytes;
    while ((read_bytes = fread(chunk, 1, 4096, f)) > 0)
    {
        if (httpd_resp_send_chunk(req, chunk, read_bytes) != ESP_OK)
        {
            ESP_LOGW(TAG, "HTTP send interrupted: %s", clean_uri);
            free(chunk);
            fclose(f);
            httpd_resp_sendstr_chunk(req, NULL);
            return ESP_FAIL;
        }
    }
    free(chunk);
    fclose(f);
    return httpd_resp_send_chunk(req, NULL, 0);
}

static void wifi_event_handler(void *arg, esp_event_base_t event_base, int32_t event_id, void *event_data)
{
    if (event_id == WIFI_EVENT_AP_STACONNECTED)
    {
        wifi_event_ap_staconnected_t *event = (wifi_event_ap_staconnected_t *)event_data;
        ESP_LOGI(TAG, "WiFi client joined (MAC " MACSTR ", AID=%d)", MAC2STR(event->mac), event->aid);
    }
    else if (event_id == WIFI_EVENT_AP_STADISCONNECTED)
    {
        wifi_event_ap_stadisconnected_t *event = (wifi_event_ap_stadisconnected_t *)event_data;
        ESP_LOGI(TAG, "WiFi client left (MAC " MACSTR ", AID=%d)", MAC2STR(event->mac), event->aid);
    }
}

static esp_err_t mount_spiffs(void)
{
    esp_vfs_spiffs_conf_t conf = {
        .base_path = "/spiffs",
        .partition_label = "spiffs",
        .max_files = 8,
        .format_if_mount_failed = false,
    };

    esp_err_t ret = esp_vfs_spiffs_register(&conf);
    if (ret != ESP_OK)
    {
        ESP_LOGW(TAG, "SPIFFS mount failed (%s); /ws and /update remain active", esp_err_to_name(ret));
        s_spiffs_mounted = false;
        return ret;
    }

    s_spiffs_mounted = true;
    size_t total = 0, used = 0;
    if (esp_spiffs_info("spiffs", &total, &used) == ESP_OK)
    {
        ESP_LOGI(TAG, "SPIFFS mounted: %u / %u bytes used", (unsigned)used, (unsigned)total);
    }
    return ESP_OK;
}

static esp_err_t start_http_server(void)
{
    httpd_config_t config = HTTPD_DEFAULT_CONFIG();
    config.stack_size = 8192;
    config.max_open_sockets = 7;
    config.uri_match_fn = httpd_uri_match_wildcard;
    config.max_uri_handlers = 8;
    config.close_fn = ws_close_fn;
    config.lru_purge_enable = false;

    esp_err_t ret = httpd_start(&s_httpd, &config);
    if (ret != ESP_OK)
    {
        ESP_LOGE(TAG, "HTTP server start failed: %s", esp_err_to_name(ret));
        return ret;
    }

    static const httpd_uri_t ws_uri = {
        .uri = "/ws",
        .method = HTTP_GET,
        .handler = ws_handler,
        .user_ctx = NULL,
        .is_websocket = true,
    };
    static const httpd_uri_t info_uri = {
        .uri = "/api/info",
        .method = HTTP_GET,
        .handler = api_info_handler,
    };
    static const httpd_uri_t update_uri = {
        .uri = "/update",
        .method = HTTP_GET,
        .handler = update_page_handler,
    };
    static const httpd_uri_t ota_uri = {
        .uri = "/api/ota",
        .method = HTTP_POST,
        .handler = api_ota_handler,
    };
    static const httpd_uri_t static_uri = {
        .uri = "/*",
        .method = HTTP_GET,
        .handler = static_file_handler,
    };

    httpd_register_uri_handler(s_httpd, &ws_uri);
    httpd_register_uri_handler(s_httpd, &info_uri);
    httpd_register_uri_handler(s_httpd, &update_uri);
    httpd_register_uri_handler(s_httpd, &ota_uri);
    httpd_register_uri_handler(s_httpd, &static_uri);

    ESP_LOGI(TAG, "HTTP/WS/OTA server listening on http://192.168.4.1");
    return ESP_OK;
}

esp_err_t wifi_server_init(void)
{
    ESP_LOGI(TAG, "DobsonPilot Firmware v%s (%s) [%s]",
             FW_VERSION,
             (HW_CONFIG == HW_CONFIG_DIY) ? "DIY" : "PCB_V1_2",
             FW_VERSION_SIGNATURE);

    wifi_fsm_transition(WIFI_FSM_AP_STARTING, "Initializing WiFi SoftAP");

    mount_spiffs();

    ESP_ERROR_CHECK(esp_netif_init());
    esp_err_t ev_ret = esp_event_loop_create_default();
    if (ev_ret != ESP_OK && ev_ret != ESP_ERR_INVALID_STATE)
    {
        wifi_fsm_transition(WIFI_FSM_ERROR, esp_err_to_name(ev_ret));
        return ev_ret;
    }

    esp_netif_t *ap_netif = esp_netif_create_default_wifi_ap();
    if (!ap_netif)
    {
        wifi_fsm_transition(WIFI_FSM_ERROR, "esp_netif_create_default_wifi_ap failed");
        return ESP_FAIL;
    }

    /* Configure 192.168.4.1 with 0.0.0.0 gateway so iOS keeps 4G/5G cellular active */
    esp_netif_ip_info_t ip_info = {0};
    IP4_ADDR(&ip_info.ip, 192, 168, 4, 1);
    IP4_ADDR(&ip_info.gw, 0, 0, 0, 0);
    IP4_ADDR(&ip_info.netmask, 255, 255, 255, 0);
    esp_netif_dhcps_stop(ap_netif);
    esp_netif_set_ip_info(ap_netif, &ip_info);
    esp_netif_dhcps_start(ap_netif);

    wifi_init_config_t cfg = WIFI_INIT_CONFIG_DEFAULT();
    esp_err_t ret = esp_wifi_init(&cfg);
    if (ret != ESP_OK)
    {
        wifi_fsm_transition(WIFI_FSM_ERROR, esp_err_to_name(ret));
        return ret;
    }

    ESP_ERROR_CHECK(esp_event_handler_instance_register(WIFI_EVENT, ESP_EVENT_ANY_ID, &wifi_event_handler, NULL, NULL));

    wifi_config_t wifi_config = {
        .ap = {
            .ssid = WIFI_AP_SSID,
            .ssid_len = strlen(WIFI_AP_SSID),
            .channel = WIFI_AP_CHANNEL,
            .password = WIFI_AP_PASS,
            .max_connection = WIFI_AP_MAX_CONN,
            .authmode = WIFI_AUTH_WPA2_PSK,
        },
    };
    if (strlen(WIFI_AP_PASS) == 0)
    {
        wifi_config.ap.authmode = WIFI_AUTH_OPEN;
    }

    ESP_ERROR_CHECK(esp_wifi_set_mode(WIFI_MODE_AP));
    ESP_ERROR_CHECK(esp_wifi_set_config(WIFI_IF_AP, &wifi_config));
    ESP_ERROR_CHECK(esp_wifi_start());

    ret = start_http_server();
    if (ret != ESP_OK)
    {
        wifi_fsm_transition(WIFI_FSM_ERROR, esp_err_to_name(ret));
        return ret;
    }

    wifi_fsm_transition(WIFI_FSM_AP_READY, "SoftAP & HTTP/WS server ready");
    return ESP_OK;
}
