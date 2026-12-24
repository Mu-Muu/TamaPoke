// La red de mentira: la wifi de casa, los servidores de internet, el servidor del movil, Stack-chan, NTP y ESP-NOW.
// Lo que hay al otro lado lo pone la prueba (gRed) y lo atiende net.cpp
#pragma once
#include <functional>
#include <map>
#include <memory>
#include <vector>
#include "Arduino.h"
#include "nvs.h"

struct Respuesta { int code = -1; std::string body; bool cortada = false; };  // cortada: se cierra antes de llegar entera
struct Red {
  std::vector<std::pair<String, int>> cerca;  // las que se ven y su señal
  std::map<String, String> claves;            // las que dejan entrar
  bool internet = true;
  std::function<Respuesta(const std::string &metodo, const std::string &url, const std::string &body)> servidor;
  std::vector<std::string> pedidas;  // "GET https://..."
  std::vector<std::string> aStack;   // lo que se le manda a Stack-chan
};
extern Red gRed;
// una peticion al servidor que tenga puesto la placa ahora (el del movil o el portal). code 0: no hay
Respuesta redPide(const std::string &metodo, const std::string &ruta, std::map<std::string, std::string> args = {});
void redStack(const std::string &texto);  // Stack-chan manda esto por su WebSocket
bool redStackUp();

// ---- FreeRTOS: la tarea de red corre por turnos con el bucle (board.cpp) ----
enum { pdTRUE = 1, pdFALSE = 0, pdPASS = 1 };
#define pdMS_TO_TICKS(ms) (ms)
typedef void *TaskHandle_t;
typedef struct MockQueue *QueueHandle_t;
typedef int portMUX_TYPE;
#define portMUX_INITIALIZER_UNLOCKED 0
#define portENTER_CRITICAL(m) (void)(m)
#define portEXIT_CRITICAL(m) (void)(m)
int xTaskCreatePinnedToCore(void (*f)(void *), const char *, uint32_t, void *arg, int, TaskHandle_t *out, int);
inline void vTaskDelay(uint32_t ms) { delay(ms); }
QueueHandle_t xQueueCreate(int n, size_t size);
int xQueueSend(QueueHandle_t q, const void *v, uint32_t ms);
int xQueueReceive(QueueHandle_t q, void *v, uint32_t ms);
void xQueueOverwrite(QueueHandle_t q, const void *v);
void xQueueReset(QueueHandle_t q);
void vQueueDelete(QueueHandle_t q);

// ---- wifi ----
enum { WIFI_OFF, WIFI_STA, WIFI_AP };
enum { WL_IDLE = 0, WL_CONNECTED = 3, WL_DISCONNECTED = 6 };
struct IPAddress { String toString() const { return "192.168.4.1"; } };
struct MockWiFi {
  int modo = WIFI_OFF;
  bool dentro = false;
  uint32_t entraEn = 0;
  bool entra = false;
  int status();
  int getMode() { return modo; }
  void mode(int m) { modo = m; if (m == WIFI_OFF) dentro = entra = false; }
  void begin(const char *ssid, const char *pass);
  bool disconnect(bool off = false, bool = false) { dentro = entra = false; if (off) modo = WIFI_OFF; return true; }
  int16_t scanNetworks() { delay(2500); return (int16_t)gRed.cerca.size(); }
  String SSID(int i) { return gRed.cerca[i].first; }
  int RSSI(int i) { return gRed.cerca[i].second; }
  void scanDelete() {}
  void setSleep(bool) {}
  void persistent(bool) {}
  bool softAP(const char *) { return true; }
  void softAPdisconnect(bool) {}
  IPAddress softAPIP() { return {}; }
  IPAddress localIP() { return {}; }
  void macAddress(uint8_t *m);
};
extern MockWiFi WiFi;

struct WiFiClient {
  std::string in;
  size_t pos = 0;
  int available() { return (int)std::min(in.size() - pos, (size_t)1436); }  // a trozos, como un paquete
  bool connected() { return false; }
  int read(uint8_t *d, int n) { n = std::min(n, available()); memcpy(d, in.data() + pos, n); pos += n; return n; }
  size_t readBytes(char *d, size_t n) { return read((uint8_t *)d, (int)n); }
};
struct WiFiClientSecure : WiFiClient { void setInsecure() {} };
struct HTTPClient {
  std::string url;
  Respuesta r;
  WiFiClient cuerpo;
  void setTimeout(int) {}
  void setUserAgent(const char *) {}
  void useHTTP10(bool) {}
  bool begin(WiFiClient &, const String &u) { url = u; return true; }
  void addHeader(const char *, const char *) {}
  int manda(const char *metodo, const std::string &body);
  int POST(const String &b) { return manda("POST", b); }
  int GET() { return manda("GET", ""); }
  int sendRequest(const char *metodo, uint8_t *d, size_t n) { return manda(metodo, std::string((const char *)d, d ? n : 0)); }
  int getSize() { return (int)r.body.size(); }
  WiFiClient *getStreamPtr() { return cuerpo.in.empty() ? nullptr : &cuerpo; }
  void end() {}
};

// ---- los servidores de la placa ----
enum { HTTP_ANY, HTTP_GET, HTTP_POST };
struct WebServer {
  std::map<std::string, std::function<void()>> rutas;
  std::function<void()> otra;
  bool abierto = false;
  std::string ruta;
  std::map<std::string, std::string> args;
  Respuesta r;
  explicit WebServer(int) {}
  ~WebServer() { stop(); }
  void on(const char *p, int, std::function<void()> f) { rutas[p] = f; }
  void onNotFound(std::function<void()> f) { otra = f; }
  void begin();
  void stop();
  void handleClient();
  bool hasArg(const char *k) { return args.count(k); }
  String arg(const char *k) { return args.count(k) ? String(args[k]) : String(); }
  String uri() { return ruta; }
  void sendHeader(const char *, const char *) {}
  void send(int code, const char *, const String &b) { r.code = code; r.body = b; }
};
struct DNSServer { bool start(int, const char *, IPAddress) { return true; } void stop() {} void processNextRequest() {} };
struct MockMDNS { bool begin(const char *) { return true; } void addService(const char *, const char *, int) {} void end() {} };
static MockMDNS MDNS;

enum WStype_t { WStype_DISCONNECTED, WStype_CONNECTED, WStype_TEXT };
struct WebSocketsClient {
  std::function<void(WStype_t, uint8_t *, size_t)> f;
  bool arriba = false;
  WebSocketsClient();
  ~WebSocketsClient();
  void beginSSL(const char *, int, const char *, const char *, const char *) {}
  void begin(const char *, int, const char *, const char *) {}
  void onEvent(std::function<void(WStype_t, uint8_t *, size_t)> e) { f = e; }
  void setReconnectInterval(int) {}
  void enableHeartbeat(int, int, int) {}
  void loop();
  void sendTXT(const String &s) { gRed.aStack.push_back(s); }
  void disconnect();
};

// ---- NTP ----
#include <sys/time.h>
typedef void (*sntp_sync_time_cb_t)(struct timeval *tv);
enum { ESP_SNTP_OPMODE_POLL };
void sntp_set_time_sync_notification_cb(sntp_sync_time_cb_t f);
bool esp_sntp_enabled();
inline void esp_sntp_setoperatingmode(int) {}
inline void esp_sntp_setservername(int, const char *) {}
void esp_sntp_init();
void esp_sntp_restart();
void configTzTime(const char *, const char *, const char *);

// ---- ESP-NOW: el aire es de las dos placas (board.cpp) ----
enum { WIFI_IF_STA, WIFI_SECOND_CHAN_NONE = 0, ESP_MAC_WIFI_STA = 0 };
struct wifi_pkt_rx_ctrl_t { int rssi; };
struct esp_now_recv_info_t { uint8_t *src_addr; wifi_pkt_rx_ctrl_t *rx_ctrl; };
struct esp_now_peer_info_t { uint8_t peer_addr[6], lmk[16], channel; int ifidx; bool encrypt; };
typedef void (*esp_now_recv_cb_t)(const esp_now_recv_info_t *, const uint8_t *, int);
esp_err_t esp_now_init();
esp_err_t esp_now_deinit();
inline esp_err_t esp_now_set_pmk(const uint8_t *) { return ESP_OK; }
esp_err_t esp_now_register_recv_cb(esp_now_recv_cb_t f);
inline esp_err_t esp_now_unregister_recv_cb() { return esp_now_register_recv_cb(nullptr); }
bool esp_now_is_peer_exist(const uint8_t *mac);
esp_err_t esp_now_add_peer(const esp_now_peer_info_t *p);
inline esp_err_t esp_now_mod_peer(const esp_now_peer_info_t *p) { return esp_now_add_peer(p); }
esp_err_t esp_now_del_peer(const uint8_t *mac);
esp_err_t esp_now_send(const uint8_t *mac, const uint8_t *d, size_t n);
inline esp_err_t esp_wifi_set_channel(int, int) { return ESP_OK; }
esp_err_t esp_read_mac(uint8_t *m, int);
inline int mbedtls_platform_set_calloc_free(void *(*)(size_t, size_t), void (*)(void *)) { return 0; }
