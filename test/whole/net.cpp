#include "board.h"
#include "framework.h"

int64_t boardWall();
void diarioEscribe(uint8_t que, const std::string &s);
bool diarioLee(int de, uint32_t &p, uint8_t &que, std::string &s, uint32_t &t);
enum : uint8_t { D_RADIO = 1, D_POST };

Red gRed;
MockWiFi WiFi;
int64_t gUtcCero = 0;
#define UTC_MENOS_PARED (5 * 3600)  // las pruebas son en hora de Nueva York, en invierno (config.h)
static int64_t utc() { return boardWall() + UTC_MENOS_PARED; }

// ---------- wifi ----------
int MockWiFi::status() {
  if (entra && (int32_t)(millis() - entraEn) >= 0) dentro = true, entra = false;
  return dentro ? WL_CONNECTED : WL_DISCONNECTED;
}
void MockWiFi::begin(const char *ssid, const char *pass) {
  dentro = false;
  entra = gRed.claves.count(ssid) && gRed.claves[ssid] == pass;
  entraEn = millis() + 1200;
}
void MockWiFi::macAddress(uint8_t *m) { esp_read_mac(m, 0); }

// ---------- internet ----------
// el buzon (ntfy.sh): lo que se manda va al diario, y cada placa se hace su copia con los dos
struct Carta { uint32_t t; std::string tema, texto; };
static std::vector<Carta> buzon;
static uint32_t leido[2];
static std::vector<std::pair<uint32_t, std::string>> aire;  // lo que ha llegado por la radio (cuando, paquete)
void redReparteDiario() {
  uint8_t que;
  std::string s;
  uint32_t t;
  for (int de = 0; de < 2; de++)
    while (diarioLee(de, leido[de], que, s, t)) {
      if (que == D_POST) {
        const size_t n = s.find('\n');
        buzon.push_back({ (uint32_t)(utc() - (millis() - t) / 1000), s.substr(0, n), s.substr(n + 1) });
      } else if (de) aire.push_back({ t, s });
    }
}
static Respuesta correo(const std::string &metodo, const std::string &url, const std::string &body) {
  const std::string r = url.substr(strlen("https://ntfy.sh/"));
  if (metodo == "POST") {
    diarioEscribe(D_POST, r + "\n" + body);
    return { 200, "{}" };
  }
  const std::string tema = r.substr(0, r.find('/'));
  const size_t s = r.find("since=");
  const uint32_t desde = s == std::string::npos ? 0 : (uint32_t)atoll(r.c_str() + s + 6);  // "all": 0
  Respuesta out{ 200, "" };
  int n = 0;
  for (const Carta &c : buzon)
    if (c.tema == tema && c.t >= desde)
      out.body += "{\"id\":\"m" + std::to_string(n++) + "\",\"time\":" + std::to_string(c.t) + ",\"event\":\"message\",\"topic\":\"" + tema +
                  "\",\"message\":\"" + c.texto + "\"}\n";
  return out;
}
static Respuesta servidor(const std::string &metodo, const std::string &url, const std::string &body) {
  if (url.rfind("https://ntfy.sh/", 0) == 0) return correo(metodo, url, body);
  if (url.find("api.open-meteo.com") != std::string::npos)
    return { 200, "{\"utc_offset_seconds\":-18000,\"current\":{\"weather_code\":0,\"temperature_2m\":3.4},\"daily\":{\"sunrise\":[\"2026-12-20T07:16\"],"
                  "\"sunset\":[\"2026-12-20T16:31\"]}}" };
  return { 404, "" };
}
int HTTPClient::manda(const char *metodo, const std::string &body) {
  delay(300);
  gRed.pedidas.push_back(std::string(metodo) + " " + url);
  if (WiFi.status() != WL_CONNECTED || !gRed.internet) { delay(4000); return -1; }
  r = Respuesta();
  if (gRed.servidor) r = gRed.servidor(metodo, url, body);
  if (r.code == -1) r = servidor(metodo, url, body);
  cuerpo.in = r.cortada ? r.body.substr(0, r.body.size() / 2) : r.body;
  return r.code;
}

// ---------- NTP ----------
static sntp_sync_time_cb_t avisaHora = nullptr;
static bool sntpOn = false;
static uint32_t horaEn = 0;
void sntp_set_time_sync_notification_cb(sntp_sync_time_cb_t f) { avisaHora = f; }
bool esp_sntp_enabled() { return sntpOn; }
void esp_sntp_init() { sntpOn = true; horaEn = millis() + 200; }
void esp_sntp_restart() { horaEn = millis() + 200; }
void configTzTime(const char *, const char *, const char *) { esp_sntp_init(); }

// ---------- servidores de la placa ----------
static std::vector<WebServer *> abiertos;
struct Peticion { std::string ruta; std::map<std::string, std::string> args; bool hecha = false; Respuesta r; };
static Peticion *espera = nullptr;
void WebServer::begin() { abierto = true; abiertos.push_back(this); }
void WebServer::stop() {
  abierto = false;
  abiertos.erase(std::remove(abiertos.begin(), abiertos.end(), this), abiertos.end());
}
void WebServer::handleClient() {
  if (!espera || espera->hecha) return;
  ruta = espera->ruta, args = espera->args, r = Respuesta();
  if (rutas.count(ruta)) rutas[ruta]();
  else if (otra) otra();
  espera->r = r;
  espera->hecha = true;
}
Respuesta redPide(const std::string &, const std::string &ruta, std::map<std::string, std::string> args) {
  Peticion p;
  p.ruta = ruta, p.args = args;
  p.r.code = 0;
  if (abiertos.empty()) return p.r;
  espera = &p;
  pasaHasta(5000, [&] { return p.hecha; });
  espera = nullptr;
  return p.r;
}

// ---------- Stack-chan ----------
static std::vector<WebSocketsClient *> stacks;
static std::vector<std::string> paraLaPlaca;
WebSocketsClient::WebSocketsClient() { stacks.push_back(this); }
WebSocketsClient::~WebSocketsClient() { stacks.erase(std::remove(stacks.begin(), stacks.end(), this), stacks.end()); }
void WebSocketsClient::loop() {
  if (!arriba) {
    arriba = true;
    if (f) f(WStype_CONNECTED, nullptr, 0);
    return;
  }
  if (paraLaPlaca.empty()) return;
  std::string s = paraLaPlaca[0];
  paraLaPlaca.erase(paraLaPlaca.begin());
  if (f) f(WStype_TEXT, (uint8_t *)&s[0], s.size());
}
void WebSocketsClient::disconnect() { if (arriba && f) f(WStype_DISCONNECTED, nullptr, 0); arriba = false; }
void redStack(const std::string &t) { paraLaPlaca.push_back(t); }
bool redStackUp() { return !stacks.empty() && stacks[0]->arriba; }

// ---------- ESP-NOW ----------
// un paquete: quien (6), para quien (6), clave (16, ceros: sin cifrar) y los datos
static esp_now_recv_cb_t recibe = nullptr;
static bool radio = false;
static std::map<std::string, std::string> pares;  // su MAC -> la clave
static int pierde = 0;
static uint32_t dado = 7;
void perdidas(int p) { pierde = p; }
esp_err_t esp_now_init() { radio = true; aire.clear(); return ESP_OK; }
esp_err_t esp_now_deinit() { radio = false; pares.clear(); return ESP_OK; }
esp_err_t esp_now_register_recv_cb(esp_now_recv_cb_t f) { recibe = f; return ESP_OK; }
static std::string mac(const uint8_t *m) { return std::string((const char *)m, 6); }
bool esp_now_is_peer_exist(const uint8_t *m) { return pares.count(mac(m)); }
esp_err_t esp_now_add_peer(const esp_now_peer_info_t *p) {
  pares[mac(p->peer_addr)] = p->encrypt ? std::string((const char *)p->lmk, 16) : std::string(16, 0);
  return ESP_OK;
}
esp_err_t esp_now_del_peer(const uint8_t *m) { pares.erase(mac(m)); return ESP_OK; }
esp_err_t esp_now_send(const uint8_t *m, const uint8_t *d, size_t n) {
  if (!radio || n > 250 || !pares.count(mac(m))) return ESP_FAIL;
  uint8_t yo[6];
  esp_read_mac(yo, 0);
  dado = dado * 1103515245u + 12345u;
  if ((int)(dado >> 16) % 100 < pierde) return ESP_OK;
  diarioEscribe(D_RADIO, mac(yo) + mac(m) + pares[mac(m)] + std::string((const char *)d, n));
  return ESP_OK;
}
void radioReparte() {
  if (horaEn && (int32_t)(millis() - horaEn) >= 0) {
    horaEn = 0;
    if (gRed.internet && WiFi.status() == WL_CONNECTED) {
      gUtcCero = utc() - millis() / 1000;
      struct timeval tv = { (time_t)utc(), 0 };
      if (avisaHora) avisaHora(&tv);
    }
  }
  redReparteDiario();
  uint8_t yo[6];
  esp_read_mac(yo, 0);
  std::vector<std::pair<uint32_t, std::string>> llega;
  llega.swap(aire);
  for (auto &p : llega) {
    const std::string de = p.second.substr(0, 6), a = p.second.substr(6, 6), clave = p.second.substr(12, 16);
    if (!radio || !recibe || (a != mac(yo) && a != std::string(6, (char)0xFF))) continue;
    if (clave != std::string(16, 0) && (!pares.count(de) || pares[de] != clave)) continue;  // cifrado con otra clave: la radio lo tira
    wifi_pkt_rx_ctrl_t rx = { -45 };
    esp_now_recv_info_t info = { (uint8_t *)de.data(), &rx };
    recibe(&info, (const uint8_t *)p.second.data() + 28, (int)p.second.size() - 28);
  }
}
