// Shim de la radio para probar link.cpp: todo va bien y nunca se oye a nadie.
#pragma once
#include "WiFi.h"
#include "nvs.h"
enum { WIFI_OFF, WIFI_STA };
enum { WIFI_IF_STA, WIFI_SECOND_CHAN_NONE = 0, ESP_MAC_WIFI_STA = 0 };
struct wifi_pkt_rx_ctrl_t { int rssi; };
struct esp_now_recv_info_t { uint8_t *src_addr; wifi_pkt_rx_ctrl_t *rx_ctrl; };
struct esp_now_peer_info_t { uint8_t peer_addr[6], lmk[16], channel; int ifidx; bool encrypt; };
typedef void (*esp_now_recv_cb_t)(const esp_now_recv_info_t *, const uint8_t *, int);
inline esp_err_t esp_now_init() { return ESP_OK; }
inline esp_err_t esp_now_deinit() { return ESP_OK; }
inline esp_err_t esp_now_set_pmk(const uint8_t *) { return ESP_OK; }
inline esp_err_t esp_now_register_recv_cb(esp_now_recv_cb_t) { return ESP_OK; }
inline esp_err_t esp_now_unregister_recv_cb() { return ESP_OK; }
inline bool esp_now_is_peer_exist(const uint8_t *) { return true; }
inline esp_err_t esp_now_add_peer(const esp_now_peer_info_t *) { return ESP_OK; }
inline esp_err_t esp_now_mod_peer(const esp_now_peer_info_t *) { return ESP_OK; }
inline esp_err_t esp_now_del_peer(const uint8_t *) { return ESP_OK; }
inline esp_err_t esp_now_send(const uint8_t *, const uint8_t *, size_t) { return ESP_OK; }
inline esp_err_t esp_wifi_set_channel(int, int) { return ESP_OK; }
inline esp_err_t esp_read_mac(uint8_t *m, int) { memset(m, 2, 6); return ESP_OK; }
// la cola de lo que llega: siempre vacia
typedef void *QueueHandle_t;
enum { pdTRUE = 1 };
inline QueueHandle_t xQueueCreate(int, size_t) { static char q; return &q; }
inline int xQueueSend(QueueHandle_t, const void *, int) { return pdTRUE; }
inline int xQueueReceive(QueueHandle_t, void *, int) { return 0; }
inline void vQueueDelete(QueueHandle_t) {}
