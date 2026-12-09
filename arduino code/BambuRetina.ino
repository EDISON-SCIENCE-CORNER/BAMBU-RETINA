/*
  Bambu Retina — animated status display for Bambu Lab printers
  Board : Waveshare ESP32-S3-Touch-AMOLED-1.43 (466x466 CO5300 AMOLED, FT3168 touch)

  Libraries (Library Manager):
    - GFX Library for Arduino  (moononournation)
    - PubSubClient             (Nick O'Leary)
    - ArduinoJson              (Benoit Blanchon)  v7.x

  SETUP WEB APP (no need to edit config.h any more):
    - First boot, or Wi-Fi not reachable for 30 s: the display opens its own hotspot
      "BambuRetina-XXXX". Join it with your phone -> the setup page opens (or go to 192.168.4.1).
    - Any time later: open http://bamburetina.local (or the IP shown) from your home Wi-Fi,
      or HOLD the screen for 3 seconds to start the hotspot again.
    - Page: Wi-Fi, printer IP / serial / access code, time zone, brightness,
      face style + colour, live printer status,
      EMOJIS (built-in animated faces) and STICKERS (Telegram .tgs, converted on
      your phone and stored on the display) - shown only when you press Play.
  Board settings: Partition "16M Flash (3MB APP/9.9MB FATFS)" (stickers are stored
  in the FATFS area), PSRAM "OPI PSRAM".
    config.h values are only used as the first defaults.

  Board settings: ESP32S3 Dev Module, USB CDC On Boot: Enabled,
                  Flash 16MB, PSRAM: OPI PSRAM, any 16MB partition scheme.

  Talks to the printer's local MQTT broker (port 8883, user "bblp",
  password = access code) — no cloud needed. Edit config.h first.

  Screens:
    no Wi-Fi / no printer -> spinner
    IDLE      -> animated eyes + clock (dims after a while)
    FILAMENT  -> spool animation (honeycomb flange) winding / unwinding in the
                 filament's real colour (AMS / external spool colour from the printer)
    PREPARE   -> eyes + heating temps
    STAGES    -> homing, bed leveling, heating, nozzle cleaning, filament load/unload,
                 calibrations ... each with its own colour + label (with its own animation)
    RUNNING   -> carousel with a progress ring on every page:
                 blinking eyes (5 s) -> liquid globe % (6 s) -> big TIME LEFT (+ETA) -> big LAYER
                 -> big NOZZLE temp -> big BED temp (4 s each), then repeat.
                 Tap = next page (stays 20 s, then auto again)
    PAUSE     -> yellow ring
    FINISH    -> happy eyes, full green ring
    FAILED    -> X eyes, red ring
*/

#include <Arduino_GFX_Library.h>
#include <Wire.h>
#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <PubSubClient.h>
#include <ArduinoJson.h>
#include <time.h>
#include <Preferences.h>
#include <WebServer.h>
#include <DNSServer.h>
#include <ESPmDNS.h>
#include <FFat.h>
#include "config.h"
#include "webpage.h"
#include "lottie_js.h"

// ---------- Pins ----------
#define LCD_CS    9
#define LCD_SCLK  10
#define LCD_D0    11
#define LCD_D1    12
#define LCD_D2    13
#define LCD_D3    14
#define LCD_RST   21
#define LCD_EN    42
#define TP_SDA    47
#define TP_SCL    48
#define LCD_W 466
#define LCD_H 466
#define CX (LCD_W / 2)
#define CY (LCD_H / 2)
#define TOUCH_ADDR 0x38

// ---------- Colours (RGB565) ----------
#define C_BLACK  0x0000
#define C_WHITE  0xFFFF
#define C_GREY   0x4208
#define C_LGREY  0x9CD3
#define C_CYAN   0x07FF
#define C_GREEN  0x07E0
#define C_YELLOW 0xFFE0
#define C_ORANGE 0xFD20
#define C_RED    0xF800
#define C_BLUE   0x3B9F

// ---------- Display (full-frame canvas in PSRAM = no flicker) ----------
Arduino_DataBus *bus = new Arduino_ESP32QSPI(LCD_CS, LCD_SCLK, LCD_D0, LCD_D1, LCD_D2, LCD_D3);
Arduino_CO5300 *panel = new Arduino_CO5300(bus, LCD_RST, 0, LCD_W, LCD_H,
                                           COL_OFFSET, ROW_OFFSET, COL_OFFSET, ROW_OFFSET);
Arduino_Canvas *gfx = new Arduino_Canvas(LCD_W, LCD_H, panel);

// ---------- MQTT ----------
WiFiClientSecure net;
PubSubClient mqtt(net);
String topicReport, topicRequest;
JsonDocument filter;

// ---------- Printer state ----------
struct PrinterState {
  String gcodeState = "";
  int percent = 0;
  int remainMin = 0;
  int layer = 0, totalLayer = 0;
  float nozzle = 0, nozzleT = 0, bed = 0, bedT = 0;
  String file = "";
  int printError = 0;
  int stage = -1;               // stg_cur: what the printer is doing right now
  bool valid = false;
} ps;

enum Mode { M_WIFI, M_MQTT, M_IDLE, M_PREPARE, M_STAGE, M_PRINTING, M_PAUSED, M_FINISHED, M_FAILED, M_SETUP, M_PREVIEW, M_SHOW };
enum Expr { E_NORMAL, E_HAPPY, E_DEAD, E_SLEEPY };   // eye expressions (must be above all functions)
struct StageInfo { int id; const char *label; uint16_t col; Expr ex; uint8_t info; };  // info: 0 none,1 nozzle,2 bed,3 both
Mode mode = M_WIFI;
// Printing carousel: eyes -> progress -> time left -> layer -> nozzle -> bed -> (repeat)
enum Page { P_EYES, P_PERCENT, P_TIME, P_LAYER, P_NOZZLE, P_BED, P_COUNT };
const uint16_t PAGE_MS[P_COUNT] = {5000, 6000, 4000, 4000, 4000, 4000};   // eyes, liquid %, time, layer, nozzle, bed
int page = P_EYES;
uint32_t pageSince = 0;
uint32_t holdUntil = 0;         // after a tap, stay on the chosen page for 20 s
uint32_t idleSince = 0;
uint8_t curBright = 0;

// ---------- Settings (saved in flash, edited from the web page) ----------
enum FaceStyle { F_CLASSIC, F_ROUND, F_ROBOT, F_CAT, F_CYCLOPS, F_PIXEL, F_COUNT };
const char *FACE_NAMES[F_COUNT] = {"Classic", "Round", "Robot", "Cat", "Cyclops", "Pixel"};
struct Settings {
  String ssid, pass, ip, serial, code;
  long tz = TZ_OFFSET_SEC;
  int face = F_CLASSIC;
  bool faceAuto = true;           // true = eye colour follows printer status
  String faceHex = "#00FFFF";     // custom eye colour
  int bright = BRIGHT_ACTIVE;
} cfg;
Preferences prefs;

// ---------- Setup hotspot + web server ----------
WebServer server(80);
DNSServer dns;
bool apOn = false, apForced = false;
String apName;
uint32_t wifiLostSince = 0;
uint32_t restartAt = 0;
int previewFace = -1;           // face being previewed from the web page
uint32_t previewUntil = 0;
uint32_t lookSaveAt = 0;        // face / colour / brightness: saved to flash shortly after the last change

// ---------- Emoji / sticker show (only when started from the app) ----------
enum EmojiId { EM_SMILE, EM_LAUGH, EM_WINK, EM_LOVE, EM_SURPRISED, EM_SAD, EM_CRY, EM_ANGRY, EM_SLEEPY, EM_DIZZY, EM_COOL, EM_COUNT };
const char *EMOJI_NAMES[EM_COUNT] = {"Smile", "Laugh", "Wink", "Love", "Surprised", "Sad", "Cry", "Angry", "Sleepy", "Dizzy", "Cool"};
bool fsOk = false;
bool showOn = false;
int showEmoji = -1;             // >=0: built-in emoji, -1: sticker
String showName;
uint32_t showUntil = 0;         // 0 = until stopped
uint32_t showStart = 0;
// sticker player (file format "RBN1": palette + delta-RLE frames, made by the app)
uint8_t *stFile = nullptr; size_t stSize = 0;
uint8_t *stIdx = nullptr;  size_t stIdxCap = 0;
uint16_t stW = 0, stH = 0, stN = 0, stMs = 50;
const uint16_t *stPal = nullptr; const uint32_t *stOfs = nullptr; const uint8_t *stData = nullptr;
int stFrame = -1; uint32_t stNext = 0;
File upFile;
int lastMqttRc = 0;
SemaphoreHandle_t psLock;
volatile bool mqttUp = false;   // set by the MQTT task, read by display / web       // printer state is written by the MQTT task, read by the display/web


// ---------- Filament colour (from AMS / external spool) ----------
uint16_t trayCol[16];
bool trayKnown[16] = {false};
int trayNow = 255;
uint16_t extCol = 0; bool extKnown = false;
uint8_t *spoolMask = nullptr;   // pre-computed honeycomb flange

// =====================================================================
//                              MQTT
// =====================================================================
void onMqtt(char *topic, byte *payload, unsigned int len) {
  JsonDocument doc;
  DeserializationError err = deserializeJson(doc, payload, len, DeserializationOption::Filter(filter));
  if (err) { Serial.printf("JSON error: %s (len %u)\n", err.c_str(), len); return; }
  JsonObject p = doc["print"];
  if (p.isNull()) return;
  xSemaphoreTake(psLock, portMAX_DELAY);

  // P1/A1 send only changed fields, so update only what is present
  if (!p["gcode_state"].isNull())           ps.gcodeState = p["gcode_state"].as<String>();
  if (!p["mc_percent"].isNull())            ps.percent    = p["mc_percent"].as<int>();
  if (!p["mc_remaining_time"].isNull())     ps.remainMin  = p["mc_remaining_time"].as<int>();
  if (!p["layer_num"].isNull())             ps.layer      = p["layer_num"].as<int>();
  if (!p["total_layer_num"].isNull())       ps.totalLayer = p["total_layer_num"].as<int>();
  if (!p["nozzle_temper"].isNull())         ps.nozzle     = p["nozzle_temper"].as<float>();
  if (!p["nozzle_target_temper"].isNull())  ps.nozzleT    = p["nozzle_target_temper"].as<float>();
  if (!p["bed_temper"].isNull())            ps.bed        = p["bed_temper"].as<float>();
  if (!p["bed_target_temper"].isNull())     ps.bedT       = p["bed_target_temper"].as<float>();
  if (!p["subtask_name"].isNull())          ps.file       = p["subtask_name"].as<String>();
  if (!p["print_error"].isNull())           ps.printError = p["print_error"].as<int>();
  if (!p["stg_cur"].isNull())               ps.stage      = p["stg_cur"].as<int>();

  // filament colours: external spool + AMS trays
  if (!p["vt_tray"]["tray_color"].isNull()) {
    int c = parseTrayColour(p["vt_tray"]["tray_color"].as<String>());
    if (c >= 0) { extCol = c; extKnown = true; }
  }
  JsonObject ams = p["ams"];
  if (!ams.isNull()) {
    if (!ams["tray_now"].isNull()) trayNow = ams["tray_now"].as<String>().toInt();
    for (JsonObject a : ams["ams"].as<JsonArray>()) {
      int aid = a["id"].as<String>().toInt();
      for (JsonObject t : a["tray"].as<JsonArray>()) {
        if (t["tray_color"].isNull()) continue;
        int idx = aid * 4 + t["id"].as<String>().toInt();
        int c = parseTrayColour(t["tray_color"].as<String>());
        if (idx >= 0 && idx < 16 && c >= 0) { trayCol[idx] = c; trayKnown[idx] = true; }
      }
    }
  }
  ps.valid = true;
  xSemaphoreGive(psLock);
}

// Printer connection runs in its own task, so a slow / failing connection
// never freezes the screen animation or the web app.
void mqttTask(void *) {
  for (;;) {
    if (WiFi.status() == WL_CONNECTED && cfg.ip.length() && cfg.code.length() && cfg.serial.length()) {
      if (!mqtt.connected()) mqttConnect();
      mqtt.loop();
      mqttUp = mqtt.connected();
    } else mqttUp = false;
    vTaskDelay(pdMS_TO_TICKS(10));
  }
}

void setupFilter() {
  JsonObject p = filter["print"].to<JsonObject>();
  const char *keys[] = {"gcode_state", "mc_percent", "mc_remaining_time", "layer_num",
                        "total_layer_num", "nozzle_temper", "nozzle_target_temper",
                        "bed_temper", "bed_target_temper", "subtask_name", "print_error", "stg_cur"};
  for (auto k : keys) p[k] = true;
  p["vt_tray"]["tray_color"] = true;
  p["ams"]["tray_now"] = true;
  p["ams"]["ams"][0]["id"] = true;
  p["ams"]["ams"][0]["tray"][0]["id"] = true;
  p["ams"]["ams"][0]["tray"][0]["tray_color"] = true;
}

// "FF6A13FF" (RRGGBBAA) -> RGB565, or -1 if empty / invalid
int parseTrayColour(const String &h) {
  if (h.length() < 6) return -1;
  uint32_t v = strtoul(h.substring(0, 6).c_str(), nullptr, 16);
  uint8_t r = v >> 16, g = (v >> 8) & 0xFF, b = v & 0xFF;
  if (r + g + b < 90) { r = 70; g = 70; b = 75; }      // black filament: show dark grey
  return ((r & 0xF8) << 8) | ((g & 0xFC) << 3) | (b >> 3);
}

uint16_t filamentColour() {
  if (trayNow >= 0 && trayNow < 16 && trayKnown[trayNow]) return trayCol[trayNow];
  if (extKnown) return extCol;
  return 0xFB42;                                         // Bambu-ish orange
}

void mqttConnect() {
  static uint32_t lastTry = 0;
  if (lastTry && millis() - lastTry < 5000) return;
  lastTry = millis();
  String cid = "esc-retina-" + String((uint32_t)ESP.getEfuseMac(), HEX);
  Serial.println("MQTT connecting...");
  if (mqtt.connect(cid.c_str(), "bblp", cfg.code.c_str())) {
    lastMqttRc = 0;
    Serial.println("MQTT connected");
    mqtt.subscribe(topicReport.c_str());
    mqtt.publish(topicRequest.c_str(), "{\"pushing\":{\"sequence_id\":\"0\",\"command\":\"pushall\"}}");
  } else {
    lastMqttRc = mqtt.state();
    Serial.printf("MQTT failed, rc=%d  (5 = wrong access code / not authorised)\n", lastMqttRc);
  }
}

// =====================================================================
//                              Touch
// =====================================================================
bool readTouch(int16_t &x, int16_t &y) {
  Wire.beginTransmission(TOUCH_ADDR);
  Wire.write(0x02);
  if (Wire.endTransmission(false) != 0) return false;
  if (Wire.requestFrom(TOUCH_ADDR, 5) != 5) return false;
  uint8_t n = Wire.read() & 0x0F;
  uint8_t xh = Wire.read(), xl = Wire.read(), yh = Wire.read(), yl = Wire.read();
  if (n == 0 || n > 2) return false;
  x = ((xh & 0x0F) << 8) | xl;
  y = ((yh & 0x0F) << 8) | yl;
  return true;
}

// =====================================================================
//                           Drawing helpers
// =====================================================================
void centerText(const String &s, int y, uint8_t size, uint16_t col) {
  gfx->setTextSize(size);
  gfx->setTextColor(col);
  int16_t x1, y1; uint16_t w, h;
  gfx->getTextBounds(s.c_str(), 0, 0, &x1, &y1, &w, &h);
  gfx->setCursor(CX - w / 2, y);
  gfx->print(s);
}

// Progress ring around the edge; p = 0..100
void drawRing(float p, uint16_t col) {
  const int r1 = 228, r2 = 210;
  gfx->fillArc(CX, CY, r1, r2, 0, 359.9, C_GREY);
  if (p <= 0) return;
  if (p >= 100) { gfx->fillArc(CX, CY, r1, r2, 0, 359.9, col); return; }
  gfx->fillArc(CX, CY, r1, r2, 270, 270 + 3.6 * p, col);
}

// 7-segment style big digits (rounded, looks clean on AMOLED)
const uint8_t SEG[10] = {0x3F, 0x06, 0x5B, 0x4F, 0x66, 0x6D, 0x7D, 0x07, 0x7F, 0x6F};
void drawDigit(int x, int y, int w, int h, int t, int d, uint16_t col) {
  uint8_t s = SEG[d];
  int hh = h / 2, r = t / 2;
  if (s & 0x01) gfx->fillRoundRect(x + r, y, w - t, t, r, col);                 // a
  if (s & 0x02) gfx->fillRoundRect(x + w - t, y + r, t, hh - r + r, r, col);     // b
  if (s & 0x04) gfx->fillRoundRect(x + w - t, y + hh - r, t, hh, r, col);        // c
  if (s & 0x08) gfx->fillRoundRect(x + r, y + h - t, w - t, t, r, col);          // d
  if (s & 0x10) gfx->fillRoundRect(x, y + hh - r, t, hh, r, col);                // e
  if (s & 0x20) gfx->fillRoundRect(x, y + r, t, hh, r, col);                     // f
  if (s & 0x40) gfx->fillRoundRect(x + r, y + hh - r, w - t, t, r, col);         // g
}

void drawBigPercent(int value, int y, uint16_t col) {
  String s = String(constrain(value, 0, 100));
  const int w = 62, h = 112, t = 14, gap = 16, pctW = 40;
  int total = s.length() * w + (s.length() - 1) * gap + 10 + pctW;
  int x = CX - total / 2;
  for (unsigned i = 0; i < s.length(); i++) {
    drawDigit(x, y, w, h, t, s[i] - '0', col);
    x += w + gap;
  }
  gfx->setTextSize(5);
  gfx->setTextColor(col);
  gfx->setCursor(x - gap + 10, y + h - 40);
  gfx->print("%");
}

// ---------- Big "segment" text: digits : / % ° - (sized to fill the round screen) ----------
float bigCharW(char c, float h) {
  switch (c) {
    case ':': return h * 0.16f;
    case '/': return h * 0.36f;
    case '%': return h * 0.62f;
    case '*': return h * 0.30f;   // '*' = degree sign
    case '-': return h * 0.40f;
    case ' ': return h * 0.20f;
    default:  return h * 0.56f;   // digits
  }
}

void drawBigStrAt(const String &s, int cx, int cy, int maxW, int maxH, uint16_t col);
void drawBigStr(const String &s, int cy, int maxW, int maxH, uint16_t col) {
  drawBigStrAt(s, CX, cy, maxW, maxH, col);
}

void drawBigStrAt(const String &s, int cx, int cy, int maxW, int maxH, uint16_t col) {
  float h = maxH;
  float gap = h * 0.10f, total = 0;
  for (unsigned i = 0; i < s.length(); i++) total += bigCharW(s[i], h) + (i ? gap : 0);
  if (total > maxW) { float k = maxW / total; h *= k; gap *= k; total = maxW; }
  int t = max(6, (int)(h * 0.14f));
  int y = cy - (int)h / 2;
  float x = cx - total / 2;
  for (unsigned i = 0; i < s.length(); i++) {
    char c = s[i];
    int w = (int)bigCharW(c, h);
    int xi = (int)x;
    if (c >= '0' && c <= '9') {
      drawDigit(xi, y, w, (int)h, t, c - '0', col);
    } else if (c == ':') {
      int r = max(3, (int)(t * 0.6f));
      gfx->fillCircle(xi + w / 2, y + (int)(h * 0.30f), r, col);
      gfx->fillCircle(xi + w / 2, y + (int)(h * 0.72f), r, col);
    } else if (c == '/') {
      for (int k = -t / 2; k <= t / 2; k++) gfx->drawLine(xi + w + k, y, xi + k, y + (int)h, col);
    } else if (c == '%') {
      int r = (int)(h * 0.15f);
      gfx->fillCircle(xi + r, y + r, r, col);            gfx->fillCircle(xi + r, y + r, max(1, r - t * 2 / 3), C_BLACK);
      gfx->fillCircle(xi + w - r, y + (int)h - r, r, col); gfx->fillCircle(xi + w - r, y + (int)h - r, max(1, r - t * 2 / 3), C_BLACK);
      for (int k = -t / 3; k <= t / 3; k++) gfx->drawLine(xi + w + k, y, xi + k, y + (int)h, col);
    } else if (c == '*') {
      int r = w / 2;
      gfx->fillCircle(xi + r, y + r, r, col);
      gfx->fillCircle(xi + r, y + r, max(1, r - t * 2 / 3), C_BLACK);
    } else if (c == '-') {
      gfx->fillRoundRect(xi, y + (int)h / 2 - t / 2, w, t, t / 2, col);
    }
    x += w + gap;
  }
}

String fmtTime(int mins) {
  if (mins <= 0) return "--";
  int h = mins / 60, m = mins % 60;
  if (h > 0) return String(h) + "h " + String(m) + "m";
  return String(m) + "m";
}

String fmtTemp(float t, float target) {
  String s = String((int)round(t));
  if (target > 0) s += "/" + String((int)round(target));
  return s + "C";
}

// ---------- Animated eyes ----------
struct { float lx = 0, ly = 0, tx = 0, ty = 0; uint32_t nextLook = 0, nextBlink = 2000, blinkAt = 0; } eye;

uint16_t hexTo565(const String &h) {
  uint32_t v = strtoul(h.c_str() + (h.startsWith("#") ? 1 : 0), nullptr, 16);
  return (((v >> 16) & 0xF8) << 8) | (((v >> 8) & 0xFC) << 3) | ((v & 0xFF) >> 3);
}

// Eyelids: black bars that close a fully drawn eye from top and bottom
void eyelids(int cx, int cy, int w, int h, float open) {
  int keep = (int)(h * open / 2);
  gfx->fillRect(cx - w / 2 - 4, cy - h / 2 - 6, w + 8, h / 2 - keep + 6, C_BLACK);
  gfx->fillRect(cx - w / 2 - 4, cy + keep, w + 8, h / 2 - keep + 6, C_BLACK);
}


void drawEyes(int cy, uint16_t col, Expr ex) {
  uint32_t now = millis();
  if (now > eye.nextLook) {
    eye.tx = random(-12, 13); eye.ty = random(-8, 9);      // small wander, stays centred
    eye.nextLook = now + random(1200, 4000);
  }
  eye.lx += (eye.tx - eye.lx) * 0.18f;
  eye.ly += (eye.ty - eye.ly) * 0.18f;
  if (now > eye.nextBlink) { eye.blinkAt = now; eye.nextBlink = now + random(2500, 6000); }

  float open = 1.0f;
  uint32_t bt = now - eye.blinkAt;
  if (bt < 220) open = fabsf((float)bt - 110.0f) / 110.0f;
  if (ex == E_SLEEPY) open = 0.22f;
  if (open < 0.08f) open = 0.08f;

  int style = (previewFace >= 0) ? previewFace : cfg.face;
  if (ex != E_DEAD && !cfg.faceAuto) col = hexTo565(cfg.faceHex);   // user's own eye colour
  int lx = (int)eye.lx, ly = (int)eye.ly;

  // happy / dead look the same in every style
  if (ex == E_HAPPY || ex == E_DEAD) {
    for (int side = -1; side <= 1; side += 2) {
      int ex0 = CX + side * 74 + lx, ey0 = cy + ly;
      if (ex == E_HAPPY) gfx->fillArc(ex0, ey0 + 25, 52, 34, 200, 340, col);
      else for (int k = -7; k <= 7; k++) {
        gfx->drawLine(ex0 - 36 + k, ey0 - 36, ex0 + 36 + k, ey0 + 36, col);
        gfx->drawLine(ex0 + 36 + k, ey0 - 36, ex0 - 36 + k, ey0 + 36, col);
      }
    }
    return;
  }

  switch (style) {
    default:
    case F_CLASSIC: {
      const int ew = 84, eh = 124, gap = 64;
      int h = max(8, (int)(eh * open)), r = min(26, h / 2);
      for (int side = -1; side <= 1; side += 2)
        gfx->fillRoundRect(CX + side * (gap / 2 + ew / 2) + lx - ew / 2, cy + ly - h / 2, ew, h, r, col);
      break;
    }
    case F_ROUND: {                       // big round kawaii eyes with sparkles
      for (int side = -1; side <= 1; side += 2) {
        int ex0 = CX + side * 82 + lx, ey0 = cy + ly;
        gfx->fillCircle(ex0, ey0, 60, col);
        gfx->fillCircle(ex0 - 20 + lx / 2, ey0 - 22, 16, C_WHITE);
        gfx->fillCircle(ex0 + 18 + lx / 2, ey0 + 18, 7, C_WHITE);
        eyelids(ex0, ey0, 124, 124, open);
      }
      break;
    }
    case F_ROBOT: {                       // visor with two LED squares + scan lines
      gfx->drawRoundRect(CX - 170, cy - 70, 340, 140, 40, C_GREY);
      gfx->drawRoundRect(CX - 168, cy - 68, 336, 136, 38, C_GREY);
      int h = max(6, (int)(80 * open));
      for (int side = -1; side <= 1; side += 2)
        gfx->fillRoundRect(CX + side * 75 + lx * 2 - 40, cy + ly - h / 2, 80, h, 10, col);
      for (int y = cy - 62; y < cy + 62; y += 6) gfx->drawFastHLine(CX - 160, y, 320, C_BLACK);
      int scan = cy - 60 + (int)((now / 12) % 120);
      gfx->drawFastHLine(CX - 160, scan, 320, C_WHITE);
      break;
    }
    case F_CAT: {                         // almond eyes, vertical slit pupils
      for (int side = -1; side <= 1; side += 2) {
        int ex0 = CX + side * 85, ey0 = cy;
        gfx->fillEllipse(ex0, ey0, 66, 46, col);
        gfx->fillEllipse(ex0 + lx * 2, ey0 + ly, 9, 38, C_BLACK);
        gfx->fillCircle(ex0 + lx * 2 - 18, ey0 - 16, 7, C_WHITE);
        eyelids(ex0, ey0, 136, 96, open);
      }
      break;
    }
    case F_CYCLOPS: {                     // one big eye, iris follows the look
      gfx->fillCircle(CX, cy, 120, col);
      gfx->fillCircle(CX + lx * 4, cy + ly * 4, 58, C_BLACK);
      gfx->fillCircle(CX + lx * 4, cy + ly * 4, 40, rgb(30, 30, 40));
      gfx->fillCircle(CX + lx * 4 - 20, cy + ly * 4 - 22, 13, C_WHITE);
      eyelids(CX, cy, 244, 244, open);
      break;
    }
    case F_PIXEL: {                       // 8-bit block eyes
      const int B = 18;                   // block size
      const char *shape[6] = {".####.", "######", "######", "######", "######", ".####."};
      int rows = max(1, (int)(6 * open + 0.5f));
      int r0 = (6 - rows) / 2;
      int px = constrain(lx / 4 + 2, 1, 3), py = constrain(ly / 4 + 2, 1, 3);
      for (int side = -1; side <= 1; side += 2) {
        int ox = CX + side * 80 - 3 * B, oy = cy - 3 * B;
        for (int r = r0; r < r0 + rows; r++)
          for (int c = 0; c < 6; c++) {
            if (shape[r][c] != '#') continue;
            bool pupil = (rows > 2) && (c == px || c == px + 1) && (r == py || r == py + 1);
            gfx->fillRect(ox + c * B + 1, oy + r * B + 1, B - 2, B - 2, pupil ? C_BLACK : col);
          }
      }
      break;
    }
  }
}

// =====================================================================
//          Filament load / unload: spool behind a honeycomb flange
// =====================================================================
#define SP_RF 160          // flange radius
#define SP_RH 44           // hub radius
#define SP_BOX (2 * (SP_RF + 10))
#define SP_CY (CY - 28)

// 0 = hole (shows filament / background), 1 = flange plastic, 2 = outside, 3 = hub hole
void buildSpoolMask() {
  spoolMask = (uint8_t *)ps_malloc(SP_BOX * SP_BOX);
  if (!spoolMask) return;
  const float h = 17.0f;                     // hex circumradius
  const float s3 = 1.7320508f;
  for (int y = 0; y < SP_BOX; y++) for (int x = 0; x < SP_BOX; x++) {
    float dx = x - SP_BOX / 2 + 0.5f, dy = y - SP_BOX / 2 + 0.5f;
    float r = sqrtf(dx * dx + dy * dy);
    uint8_t v;
    if (r > SP_RF + 8) v = 2;
    else if (r > SP_RF - 7) v = 1;                       // outer rim
    else if (r < SP_RH) v = 3;                           // hub hole
    else if (r < SP_RH + 9) v = 1;                       // hub rim
    else {
      // pointy-top hex lattice: find nearest cell centre (axial rounding)
      float q = (s3 / 3 * dx - dy / 3) / h, rr = (2.0f / 3 * dy) / h;
      float cxq = q, czq = rr, cyq = -q - rr;
      float rx = roundf(cxq), ry = roundf(cyq), rz = roundf(czq);
      float ddx = fabsf(rx - cxq), ddy = fabsf(ry - cyq), ddz = fabsf(rz - czq);
      if (ddx > ddy && ddx > ddz) rx = -ry - rz; else if (ddy > ddz) ry = -rx - rz; else rz = -rx - ry;
      float hx = h * s3 * (rx + rz / 2), hy = h * 1.5f * rz;
      float lx = fabsf(dx - hx), ly = fabsf(dy - hy);
      float hole = h - 3.2f;                             // web thickness between holes
      bool inHex = lx <= s3 / 2 * hole && ly <= hole - lx / s3;
      v = inHex ? 0 : 1;
    }
    spoolMask[y * SP_BOX + x] = v;
  }
}

// fill 0..1 : how much filament is on the spool
void drawSpool(float fill, uint16_t fcol, bool windOn) {
  uint16_t *fb = gfx->getFramebuffer();
  if (!fb || !spoolMask) return;
  uint8_t r = (fcol >> 8) & 0xF8, g = (fcol >> 3) & 0xFC, b = (fcol << 3) & 0xF8;
  uint16_t fdark = rgb(r * 0.62f, g * 0.62f, b * 0.62f);   // strand dashes
  uint16_t fring = rgb(r * 0.82f, g * 0.82f, b * 0.82f);   // soft winding lines
  uint16_t flange = rgb(62, 66, 72), hub = rgb(16, 46, 52);
  float rf = SP_RH + 6 + fill * (SP_RF - 12 - SP_RH - 6);
  float phase = (millis() % 3000) / 3000.0f * 6.0f * (windOn ? -1 : 1);   // slow drift of the winding lines
  int x0 = CX - SP_BOX / 2, y0 = SP_CY - SP_BOX / 2;
  for (int y = 0; y < SP_BOX; y++) {
    int py = y0 + y; if (py < 0 || py >= LCD_H) continue;
    uint16_t *row = fb + py * LCD_W;
    const uint8_t *m = spoolMask + y * SP_BOX;
    float dy = y - SP_BOX / 2 + 0.5f;
    for (int x = 0; x < SP_BOX; x++) {
      uint8_t v = m[x];
      if (v == 2) continue;
      int px = x0 + x;
      if (v == 1) { row[px] = flange; continue; }
      if (v == 3) { row[px] = hub; continue; }
      float dx = x - SP_BOX / 2 + 0.5f;
      float rr = sqrtf(dx * dx + dy * dy);
      if (rr <= rf) {
        // wound filament: thin darker rings that drift as it winds / unwinds
        float k = fmodf(rr + phase + 60.0f, 6.0f);
        row[px] = (k < 1.0f) ? fring : fcol;
      } else row[px] = C_BLACK;
    }
  }
  // the strand leaving the spool on the right, going down; dashes show direction
  if (fill > 0.02f) {
    int sx = CX + (int)rf - 3;
    const int yEnd = 372;                              // stop above the text
    gfx->fillRect(sx - 4, SP_CY, 9, yEnd - SP_CY, fcol);
    gfx->fillCircle(sx, yEnd, 4, fcol);
    int off = (millis() / 70) % 24;                   // slow strand movement
    if (windOn) off = 23 - off;               // strand moves up onto the spool
    for (int y = SP_CY + off; y < yEnd - 6; y += 24) gfx->fillRect(sx - 4, y, 9, 6, fdark);
    gfx->fillCircle(sx, SP_CY, 5, fcol);
  }
}

void screenFilament(int stage) {
  // loading = filament unwinds OFF the spool into the printer (spool empties)
  // unloading = filament winds back ONTO the spool (spool fills)
  bool windOn;
  float fill;
  float t = (millis() % 7000) / 7000.0f;            // slow 7 s cycle
  if (stage == 24) { windOn = false; fill = 1.0f - t; }
  else if (stage == 22) { windOn = true; fill = t; }
  else {                                             // changing: unload (wind on), then load (wind off)
    float u = (millis() % 14000) / 14000.0f;
    windOn = u < 0.5f;
    fill = windOn ? u * 2 : 1.0f - (u - 0.5f) * 2;
  }
  drawSpool(fill, filamentColour(), windOn);
  const char *label = (stage == 24) ? "Loading filament" : (stage == 22) ? "Unloading filament" : "Changing filament";
  centerText(label, 392, 2, C_WHITE);
  centerText("Nozzle " + fmtTemp(ps.nozzle, ps.nozzleT), 420, 2, C_ORANGE);
}

void drawSpinner(uint16_t col) {
  float a = (millis() % 1200) * 360.0f / 1200.0f;
  gfx->fillArc(CX, CY, 228, 210, 0, 359.9, C_GREY);
  gfx->fillArc(CX, CY, 228, 210, a, a + 70, col);
}

// =====================================================================
//                               Screens
// =====================================================================
void screenConnecting(const char *l1, const char *l2) {
  drawSpinner(C_CYAN);
  drawEyes(190, C_LGREY, E_SLEEPY);
  centerText(l1, 300, 3, C_WHITE);
  centerText(l2, 345, 2, C_LGREY);
}

void screenIdle() {
  drawEyes(CY - 15, C_CYAN, E_NORMAL);
  centerText("Nozzle " + fmtTemp(ps.nozzle, 0) + "  Bed " + fmtTemp(ps.bed, 0), 370, 2, C_LGREY);
}

void screenPrepare() {
  drawSpinner(C_ORANGE);
  drawEyes(180, C_ORANGE, E_NORMAL);
  centerText("Preparing", 285, 3, C_ORANGE);
  centerText("Nozzle " + fmtTemp(ps.nozzle, ps.nozzleT), 330, 2, C_WHITE);
  centerText("Bed " + fmtTemp(ps.bed, ps.bedT), 360, 2, C_WHITE);
}

void screenPrintStats(uint16_t ringCol, const char *label) {
  drawRing(ps.percent, ringCol);
  String f = ps.file;
  if (f.length() > 18) f = f.substring(0, 17) + "~";
  centerText(f, 88, 2, C_LGREY);
  if (label) centerText(label, 118, 2, ringCol);
  drawBigPercent(ps.percent, 140, C_WHITE);
  centerText(fmtTime(ps.remainMin) + " left", 272, 3, ringCol);
  if (ps.totalLayer > 0)
    centerText("Layer " + String(ps.layer) + "/" + String(ps.totalLayer), 312, 2, C_WHITE);
  centerText("N " + fmtTemp(ps.nozzle, ps.nozzleT), 345, 2, C_ORANGE);
  centerText("B " + fmtTemp(ps.bed, ps.bedT), 372, 2, C_BLUE);
}

void screenPrintFace(uint16_t ringCol) {
  drawRing(ps.percent, ringCol);
  drawEyes(180, ringCol, E_NORMAL);
  centerText(String(ps.percent) + "%", 285, 5, C_WHITE);
  centerText(fmtTime(ps.remainMin) + " left", 345, 2, C_LGREY);
}

// ---------- Liquid globe: fills to the print %, wavy surface + rising bubbles ----------
uint16_t rgb(uint8_t r, uint8_t g, uint8_t b) { return ((r & 0xF8) << 8) | ((g & 0xFC) << 3) | (b >> 3); }

void liquidColour(int p, uint8_t &r, uint8_t &g, uint8_t &b) {
  // red (0%) -> orange (33%) -> green (66%) -> sky blue (100%)
  const uint8_t K[4][3] = {{235, 30, 40}, {250, 150, 50}, {120, 210, 40}, {40, 190, 250}};
  float f = constrain(p, 0, 100) / 33.34f;
  int i = min(2, (int)f); float u = f - i;
  r = K[i][0] + (K[i+1][0] - K[i][0]) * u;
  g = K[i][1] + (K[i+1][1] - K[i][1]) * u;
  b = K[i][2] + (K[i+1][2] - K[i][2]) * u;
}

struct Bubble { float x, y, r, spd, ph; };
Bubble bubbles[10];
bool bubblesInit = false;

void drawLiquidGlobe(int p, bool paused) {
  const int R = 205, cy = CY;
  float t = millis() / 1000.0f;
  uint8_t r, g, b; liquidColour(p, r, g, b);
  uint16_t cMain = rgb(r, g, b);
  uint16_t cBack = rgb(r * 0.55f, g * 0.55f, b * 0.55f);
  uint16_t cLite = rgb(min(255, r + 110), min(255, g + 110), min(255, b + 110));
  float level = cy + R - 2.0f * R * constrain(p, 0, 100) / 100.0f;
  float amp = (p <= 0 || p >= 100) ? 0 : 13;

  // glass body + rim
  gfx->fillCircle(CX, cy, R, rgb(18, 18, 22));
  for (int x = -R; x <= R; x++) {
    float half = sqrtf((float)R * R - (float)x * x);
    int top = cy - (int)half, bot = cy + (int)half;
    float sb = level + amp * sinf(x * 0.020f - t * 2.1f + 1.7f) - 4;     // back wave
    float sf = level + amp * sinf(x * 0.028f + t * 2.6f)                  // front wave
                     + amp * 0.4f * sinf(x * 0.061f - t * 1.3f);
    int y0 = max(top, (int)sb); if (y0 < bot) gfx->drawFastVLine(CX + x, y0, bot - y0, cBack);
    int y1 = max(top, (int)sf); if (y1 < bot) gfx->drawFastVLine(CX + x, y1, bot - y1, cMain);
    if (y1 > top && y1 < bot) gfx->drawFastVLine(CX + x, y1, 4, cLite);  // bright wave crest
  }

  // bubbles floating up inside the liquid
  if (!bubblesInit) {
    for (auto &q : bubbles) { q.x = random(-150, 150); q.y = cy + random(0, R); q.r = random(3, 9); q.spd = random(6, 16) / 10.0f; q.ph = random(0, 628) / 100.0f; }
    bubblesInit = true;
  }
  if (p > 3) for (auto &q : bubbles) {
    q.y -= q.spd;
    float bx = q.x + 6 * sinf(t * 2 + q.ph);
    if (q.y < level + 6 || bx * bx + (q.y - cy) * (q.y - cy) > (R - 12) * (R - 12)) {
      q.x = random(-150, 150); q.y = cy + R - 15; q.r = random(3, 9); q.spd = random(6, 16) / 10.0f;
      continue;
    }
    gfx->drawCircle(CX + (int)bx, (int)q.y, (int)q.r, cLite);
    gfx->fillCircle(CX + (int)bx - (int)q.r / 3, (int)q.y - (int)q.r / 3, max(1, (int)q.r / 3), C_WHITE);
  }

  // rim
  gfx->drawCircle(CX, cy, R, cMain);
  gfx->drawCircle(CX, cy, R + 1, cBack);

  // percentage with shadow, then status line
  String v = String(constrain(p, 0, 100)) + "%";
  uint16_t faded = rgb(150, 150, 160);                  // soft, see-through look
  drawBigStrAt(v, CX, cy, 240, 90, faded);
  if (paused) centerText("PAUSED", cy + 75, 2, C_YELLOW);
  else        centerText(fmtTime(ps.remainMin) + " left", cy + 75, 2, rgb(110, 110, 120));
}

// One big-number page: small label on top, giant value, small detail line below
void bigPage(const char *label, const String &value, const String &detail, uint16_t col, uint16_t ringCol, bool paused) {
  drawRing(ps.percent, ringCol);
  centerText(paused ? "PAUSED" : label, 92, 3, paused ? C_YELLOW : C_LGREY);
  drawBigStr(value, 238, 340, 170, col);
  if (detail.length()) centerText(detail, 345, 3, C_LGREY);
}

void screenPrinting(bool paused) {
  uint16_t ring = paused ? C_YELLOW : C_CYAN;
  switch (page) {
    case P_EYES:
      drawRing(ps.percent, ring);
      drawEyes(CY, ring, paused ? E_SLEEPY : E_NORMAL);   // exact screen centre
      if (paused) centerText("PAUSED", 350, 3, C_YELLOW);
      break;
    case P_PERCENT:
      drawLiquidGlobe(ps.percent, paused);     // animated liquid fill with %
      break;
    case P_TIME: {
      int m = max(0, ps.remainMin);
      String v, d;
      if (m >= 60) {
        v = String(m / 60) + ":";
        if (m % 60 < 10) v += "0";
        v += String(m % 60);
        d = "hours : min";
      } else {
        v = String(m);
        d = "minutes";
      }
      struct tm t;
      if (getLocalTime(&t, 0) && m > 0) {
        time_t eta = mktime(&t) + m * 60; struct tm e; localtime_r(&eta, &e);
        char b[16]; strftime(b, sizeof(b), "ETA %H:%M", &e); d = b;
      }
      bigPage("TIME LEFT", v, d, C_CYAN, ring, paused);
      break;
    }
    case P_LAYER:
      bigPage("LAYER", String(ps.layer), ps.totalLayer > 0 ? String(String("of ") + String(ps.totalLayer)) : String(""), C_WHITE, ring, paused);
      break;
    case P_NOZZLE:
      bigPage("NOZZLE", String((int)round(ps.nozzle)) + "*",
              ps.nozzleT > 0 ? String(String("target ") + String((int)round(ps.nozzleT)) + " C") : String(""), C_ORANGE, ring, paused);
      break;
    case P_BED:
      bigPage("BED", String((int)round(ps.bed)) + "*",
              ps.bedT > 0 ? String(String("target ") + String((int)round(ps.bedT)) + " C") : String(""), C_BLUE, ring, paused);
      break;
  }
}

void screenFinished() {
  drawRing(100, C_GREEN);
  drawEyes(185, C_GREEN, E_HAPPY);
  centerText("Done!", 285, 4, C_GREEN);
  String f = ps.file;
  if (f.length() > 18) f = f.substring(0, 17) + "~";
  centerText(f, 340, 2, C_LGREY);
}

void screenFailed() {
  drawRing(ps.percent, C_RED);
  drawEyes(180, C_RED, E_DEAD);
  centerText("Print failed", 285, 3, C_RED);
  if (ps.printError) {
    char buf[20]; snprintf(buf, sizeof(buf), "Err %08X", ps.printError);
    centerText(buf, 330, 2, C_LGREY);
  }
}

// ---------- Printer stages (stg_cur) -> status screens ----------
const StageInfo STAGES[] = {
  {1,  "Bed leveling",       C_CYAN,   E_NORMAL, 0},
  {2,  "Heating bed",        C_ORANGE, E_NORMAL, 2},
  {3,  "Vibration calib.",   C_CYAN,   E_NORMAL, 0},
  {4,  "Changing filament",  0xA81F,   E_NORMAL, 1},
  {5,  "Paused",             C_YELLOW, E_SLEEPY, 0},
  {6,  "Filament runout",    C_RED,    E_DEAD,   0},
  {7,  "Heating nozzle",     C_ORANGE, E_NORMAL, 1},
  {8,  "Flow calibration",   C_CYAN,   E_NORMAL, 1},
  {9,  "Scanning bed",       C_CYAN,   E_NORMAL, 0},
  {10, "Checking 1st layer", C_CYAN,   E_NORMAL, 0},
  {11, "Checking plate",     C_CYAN,   E_NORMAL, 0},
  {12, "Lidar calibration",  C_CYAN,   E_NORMAL, 0},
  {13, "Homing",             C_GREEN,  E_NORMAL, 0},
  {14, "Cleaning nozzle",    C_BLUE,   E_NORMAL, 1},
  {15, "Checking temp",      C_ORANGE, E_NORMAL, 1},
  {16, "Paused",             C_YELLOW, E_SLEEPY, 0},
  {17, "Cover fell off",     C_RED,    E_DEAD,   0},
  {19, "Flow calibration",   C_CYAN,   E_NORMAL, 1},
  {22, "Unloading filament", 0xA81F,   E_NORMAL, 1},
  {24, "Loading filament",   0xA81F,   E_NORMAL, 1},
  {25, "Motor calibration",  C_CYAN,   E_NORMAL, 0},
  {29, "Cooling chamber",    C_BLUE,   E_NORMAL, 0},
};

const StageInfo *findStage(int id) {
  for (auto &s : STAGES) if (s.id == id) return &s;
  return nullptr;
}

void screenStage(const StageInfo *st) {
  if (st->id == 4 || st->id == 22 || st->id == 24) { screenFilament(st->id); return; }
  drawSpinner(st->col);
  drawEyes(180, st->col, st->ex);
  centerText(st->label, 285, 3, st->col);
  if (st->info & 1) centerText("Nozzle " + fmtTemp(ps.nozzle, ps.nozzleT), 330, 2, C_WHITE);
  if (st->info & 2) centerText("Bed " + fmtTemp(ps.bed, ps.bedT), (st->info & 1) ? 360 : 330, 2, C_WHITE);
}

// =====================================================================
Mode computeMode() {
  if (showOn) return M_SHOW;
  if (previewFace >= 0) return M_PREVIEW;
  bool sta = WiFi.status() == WL_CONNECTED;
  if (apOn && (apForced || !sta)) return M_SETUP;
  if (!sta) return M_WIFI;
  if (!mqttUp || !ps.valid) return M_MQTT;
  const String &g = ps.gcodeState;
  if (ps.stage == 4 || ps.stage == 22 || ps.stage == 24) return M_STAGE;   // filament, even when idle
  if ((g == "RUNNING" || g == "PREPARE") && findStage(ps.stage)) return M_STAGE;
  if (g == "RUNNING") return M_PRINTING;
  if (g == "PREPARE" || g == "SLICING") return M_PREPARE;
  if (g == "PAUSE") return M_PAUSED;
  if (g == "FINISH") return M_FINISHED;
  if (g == "FAILED") return M_FAILED;
  return M_IDLE;
}

void setBright(uint8_t b) {
  if (b != curBright) { panel->setBrightness(b); curBright = b; }
}

// =====================================================================
//                   Settings (flash) + hotspot + web app
// =====================================================================
String placeholderFree(const char *v, const char *placeholder) {
  return (strcmp(v, placeholder) == 0) ? String("") : String(v);
}

void loadSettings() {
  prefs.begin("retina", true);
  cfg.ssid     = prefs.getString("ssid",   placeholderFree(WIFI_SSID, "YourWiFi"));
  cfg.pass     = prefs.getString("pass",   placeholderFree(WIFI_PASS, "YourPassword"));
  cfg.ip       = prefs.getString("ip",     placeholderFree(PRINTER_IP, "192.168.1.50"));
  cfg.serial   = prefs.getString("serial", placeholderFree(PRINTER_SERIAL, "01P00A000000000"));
  cfg.code     = prefs.getString("code",   placeholderFree(PRINTER_ACCESS_CODE, "12345678"));
  cfg.tz       = prefs.getLong("tz", TZ_OFFSET_SEC);
  cfg.face     = prefs.getInt("face", F_CLASSIC);
  cfg.faceAuto = prefs.getBool("faceAuto", true);
  cfg.faceHex  = prefs.getString("faceHex", "#00FFFF");
  cfg.bright   = prefs.getInt("bright", BRIGHT_ACTIVE);
  uint32_t oldSig = prefs.getUInt("cfgsig", 0);
  prefs.end();
  if (cfg.face < 0 || cfg.face >= F_COUNT) cfg.face = F_CLASSIC;

  // If config.h was edited since the last upload, its Wi-Fi / printer values win.
  String sigSrc = String(WIFI_SSID) + "|" + WIFI_PASS + "|" + PRINTER_IP + "|" + PRINTER_SERIAL + "|" +
                  PRINTER_ACCESS_CODE + "|" + String((long)TZ_OFFSET_SEC);
  uint32_t sig = 5381;
  for (unsigned i = 0; i < sigSrc.length(); i++) sig = sig * 33 + (uint8_t)sigSrc[i];
  if (sig == 0) sig = 1;
  if (sig != oldSig) {
    String v;
    if ((v = placeholderFree(WIFI_SSID, "YourWiFi")).length())                 cfg.ssid = v;
    if ((v = placeholderFree(WIFI_PASS, "YourPassword")).length())             cfg.pass = v;
    if ((v = placeholderFree(PRINTER_IP, "192.168.1.50")).length())            cfg.ip = v;
    if ((v = placeholderFree(PRINTER_SERIAL, "01P00A000000000")).length())     cfg.serial = v;
    if ((v = placeholderFree(PRINTER_ACCESS_CODE, "12345678")).length())       cfg.code = v;
    cfg.tz = TZ_OFFSET_SEC;
    saveSettings();
    prefs.begin("retina", false); prefs.putUInt("cfgsig", sig); prefs.end();
    Serial.println("config.h changed -> using its Wi-Fi / printer settings");
  }
  Serial.printf("Printer: %s  serial %s\n", cfg.ip.c_str(), cfg.serial.c_str());
}

void saveSettings() {
  prefs.begin("retina", false);
  prefs.putString("ssid", cfg.ssid);     prefs.putString("pass", cfg.pass);
  prefs.putString("ip", cfg.ip);         prefs.putString("serial", cfg.serial);
  prefs.putString("code", cfg.code);     prefs.putLong("tz", cfg.tz);
  prefs.putInt("face", cfg.face);        prefs.putBool("faceAuto", cfg.faceAuto);
  prefs.putString("faceHex", cfg.faceHex); prefs.putInt("bright", cfg.bright);
  prefs.end();
}

// save only the look settings (no restart needed)
void saveLook() {
  prefs.begin("retina", false);
  prefs.putInt("face", cfg.face);
  prefs.putBool("faceAuto", cfg.faceAuto);
  prefs.putString("faceHex", cfg.faceHex);
  prefs.putInt("bright", cfg.bright);
  prefs.end();
}

void startHotspot(bool forced) {
  if (apOn) { apForced = apForced || forced; return; }
  WiFi.mode(WIFI_AP_STA);
  WiFi.softAP(apName.c_str());                       // open network, setup only
  dns.start(53, "*", WiFi.softAPIP());               // captive portal: any address -> us
  apOn = true; apForced = forced;
  Serial.printf("Setup hotspot '%s' on %s\n", apName.c_str(), WiFi.softAPIP().toString().c_str());
}

void stopHotspot() {
  if (!apOn) return;
  dns.stop();
  WiFi.softAPdisconnect(true);
  WiFi.mode(WIFI_STA);
  apOn = apForced = false;
}

void screenSetup() {
  float a = (millis() % 2400) * 360.0f / 2400.0f;
  gfx->fillArc(CX, CY, 228, 214, 0, 359.9, C_GREY);
  gfx->fillArc(CX, CY, 228, 214, a, a + 50, C_CYAN);
  centerText("SETUP", 95, 4, C_CYAN);
  centerText("1. Join Wi-Fi", 160, 2, C_LGREY);
  centerText(apName, 188, 3, C_WHITE);
  centerText("2. Open in browser", 245, 2, C_LGREY);
  centerText("192.168.4.1", 273, 3, C_WHITE);
  if (WiFi.status() == WL_CONNECTED) {
    centerText("or on home Wi-Fi:", 330, 2, C_LGREY);
    centerText(WiFi.localIP().toString(), 355, 2, C_GREEN);
  } else if (cfg.ssid.length()) {
    centerText("Can't reach " + cfg.ssid, 340, 2, C_ORANGE);
  }
}


// ---------- web handlers ----------
String jsonEsc(const String &v) { String o = v; o.replace("\\", "\\\\"); o.replace("\"", "\\\""); return o; }

void handleRoot() { server.send_P(200, "text/html", INDEX_HTML); }

void handleConfig() {
  String j = "{";
  j += "\"ssid\":\"" + jsonEsc(cfg.ssid) + "\",";
  j += "\"hasPass\":" + String(cfg.pass.length() ? "true" : "false") + ",";
  j += "\"ip\":\"" + jsonEsc(cfg.ip) + "\",";
  j += "\"serial\":\"" + jsonEsc(cfg.serial) + "\",";
  j += "\"hasCode\":" + String(cfg.code.length() ? "true" : "false") + ",";
  j += "\"tz\":" + String(cfg.tz) + ",";
  j += "\"face\":" + String(cfg.face) + ",";
  j += "\"faceAuto\":" + String(cfg.faceAuto ? "true" : "false") + ",";
  j += "\"faceHex\":\"" + cfg.faceHex + "\",";
  j += "\"bright\":" + String(cfg.bright) + ",";
  j += "\"faces\":[";
  for (int i = 0; i < F_COUNT; i++) { if (i) j += ","; j += "\"" + String(FACE_NAMES[i]) + "\""; }
  j += "]}";
  server.send(200, "application/json", j);
}

void handleStatus() {
  xSemaphoreTake(psLock, portMAX_DELAY);
  bool sta = WiFi.status() == WL_CONNECTED;
  String j = "{";
  j += "\"wifi\":" + String(sta ? "true" : "false") + ",";
  j += "\"ip\":\"" + (sta ? WiFi.localIP().toString() : String("")) + "\",";
  j += "\"rssi\":" + String(sta ? WiFi.RSSI() : 0) + ",";
  j += "\"mqtt\":" + String(mqttUp ? "true" : "false") + ",";
  j += "\"mqttRc\":" + String(lastMqttRc) + ",";
  j += "\"state\":\"" + jsonEsc(ps.gcodeState) + "\",";
  j += "\"percent\":" + String(ps.percent) + ",";
  j += "\"stage\":" + String(ps.stage) + ",";
  j += "\"nozzle\":" + String(ps.nozzle, 0) + ",";
  j += "\"bed\":" + String(ps.bed, 0) + ",";
  j += "\"nozzleT\":" + String(ps.nozzleT, 0) + ",";
  j += "\"bedT\":" + String(ps.bedT, 0) + ",";
  j += "\"remain\":" + String(ps.remainMin) + ",";
  j += "\"layer\":" + String(ps.layer) + ",";
  j += "\"total\":" + String(ps.totalLayer) + ",";
  j += "\"file\":\"" + jsonEsc(ps.file) + "\"}";
  xSemaphoreGive(psLock);
  server.send(200, "application/json", j);
}

void handleScan() {
  int n = WiFi.scanNetworks();
  String j = "[";
  for (int i = 0; i < n; i++) {
    if (i) j += ",";
    j += "{\"ssid\":\"" + jsonEsc(WiFi.SSID(i)) + "\",\"rssi\":" + String(WiFi.RSSI(i)) + "}";
  }
  j += "]";
  WiFi.scanDelete();
  server.send(200, "application/json", j);
}

void handleSave() {
  if (server.hasArg("ssid"))   cfg.ssid = server.arg("ssid");
  if (server.hasArg("pass") && server.arg("pass").length()) cfg.pass = server.arg("pass");
  if (server.hasArg("ip"))     cfg.ip = server.arg("ip");
  if (server.hasArg("serial")) cfg.serial = server.arg("serial");
  if (server.hasArg("code") && server.arg("code").length()) cfg.code = server.arg("code");
  if (server.hasArg("tz"))     cfg.tz = server.arg("tz").toInt();
  if (server.hasArg("face"))   cfg.face = constrain(server.arg("face").toInt(), 0, F_COUNT - 1);
  if (server.hasArg("faceAuto")) cfg.faceAuto = server.arg("faceAuto") == "1";
  if (server.hasArg("faceHex")) cfg.faceHex = server.arg("faceHex");
  if (server.hasArg("bright")) cfg.bright = constrain(server.arg("bright").toInt(), 20, 255);
  saveSettings();
  server.send(200, "text/plain", "Saved. Restarting...");
  restartAt = millis() + 1500;
}

// look-only changes (face / colour / brightness) apply instantly without restart
void handleLive() {
  if (server.hasArg("face"))     cfg.face = constrain(server.arg("face").toInt(), 0, F_COUNT - 1);
  if (server.hasArg("faceAuto")) cfg.faceAuto = server.arg("faceAuto") == "1";
  if (server.hasArg("faceHex"))  cfg.faceHex = server.arg("faceHex");
  if (server.hasArg("bright"))   { cfg.bright = constrain(server.arg("bright").toInt(), 20, 255); curBright = 0; }
  previewFace = cfg.face; previewUntil = millis() + 6000;     // show it on the display for 6 s
  lookSaveAt = millis() + 1500;                               // keep it: save after changes settle
  server.send(200, "text/plain", "ok");
}



void handleNotFound() {
  String u = server.uri();
  if (fsOk && u.startsWith("/st/") && FFat.exists(u)) {           // sticker files for the app preview
    File f = FFat.open(u, "r");
    server.sendHeader("Cache-Control", "max-age=3600");
    server.streamFile(f, u.endsWith(".tgs") ? "application/octet-stream" : "application/octet-stream");
    f.close();
    return;
  }
  if (apOn) {                     // captive portal: send every unknown page to setup
    server.sendHeader("Location", "http://192.168.4.1/", true);
    server.send(302, "text/plain", "");
  } else server.send(404, "text/plain", "not found");
}

// =====================================================================
//                Stickers (stored files) + built-in emojis
// =====================================================================
String cleanName(const String &in) {
  String o;
  for (char c : in) if (isalnum((unsigned char)c) || c == '-' || c == '_') o += (char)tolower(c);
  if (o.length() > 24) o = o.substring(0, 24);
  return o;
}

void handleStickerList() {
  String j = "{\"ok\":" + String(fsOk ? "true" : "false");
  if (fsOk) {
    j += ",\"used\":" + String((uint32_t)FFat.usedBytes()) + ",\"total\":" + String((uint32_t)FFat.totalBytes());
    j += ",\"items\":[";
    File dir = FFat.open("/st");
    bool first = true;
    if (dir) for (File f = dir.openNextFile(); f; f = dir.openNextFile()) {
      String n = f.name();
      int sl = n.lastIndexOf('/'); if (sl >= 0) n = n.substring(sl + 1);
      if (n.endsWith(".rbn")) {
        if (!first) j += ",";
        first = false;
        j += "{\"name\":\"" + n.substring(0, n.length() - 4) + "\",\"size\":" + String((uint32_t)f.size()) + "}";
      }
      f.close();
    }
    j += "]";
  }
  j += ",\"emojis\":[";
  for (int i = 0; i < EM_COUNT; i++) { if (i) j += ","; j += "\"" + String(EMOJI_NAMES[i]) + "\""; }
  j += "],\"showing\":\"" + String(showOn ? (showEmoji >= 0 ? EMOJI_NAMES[showEmoji] : showName.c_str()) : "") + "\"}";
  server.send(200, "application/json", j);
}

// multipart upload: files named <name>.tgs (original, for app preview) and <name>.rbn (display frames)
void handleStickerUpload() {
  HTTPUpload &up = server.upload();
  if (!fsOk) return;
  if (up.status == UPLOAD_FILE_START) {
    String fn = up.filename;
    int dot = fn.lastIndexOf('.');
    String ext = dot > 0 ? fn.substring(dot) : "";
    String nm = cleanName(server.hasArg("name") ? server.arg("name") : fn.substring(0, dot));
    if (nm.length() == 0 || (ext != ".tgs" && ext != ".rbn")) return;
    if (showOn && showEmoji < 0 && showName == nm) stopShow();
    upFile = FFat.open("/st/" + nm + ext, "w");
  } else if (up.status == UPLOAD_FILE_WRITE) {
    if (upFile) upFile.write(up.buf, up.currentSize);
  } else if (up.status == UPLOAD_FILE_END || up.status == UPLOAD_FILE_ABORTED) {
    if (upFile) upFile.close();
  }
}

void handleStickerDelete() {
  String nm = cleanName(server.arg("name"));
  if (showOn && showEmoji < 0 && showName == nm) stopShow();
  if (fsOk && nm.length()) { FFat.remove("/st/" + nm + ".rbn"); FFat.remove("/st/" + nm + ".tgs"); }
  server.send(200, "text/plain", "deleted");
}

void freeSticker() {
  if (stFile) { free(stFile); stFile = nullptr; }
  stPal = nullptr; stOfs = nullptr; stData = nullptr; stN = 0;
}

void stopShow() {
  showOn = false;
  showEmoji = -1;
  freeSticker();
  idleSince = millis();
}

bool loadSticker(const String &nm) {
  freeSticker();
  if (!fsOk) return false;
  File f = FFat.open("/st/" + nm + ".rbn", "r");
  if (!f) return false;
  stSize = f.size();
  stFile = (uint8_t *)ps_malloc(stSize);
  if (!stFile) { f.close(); return false; }
  f.read(stFile, stSize);
  f.close();
  // header: "RBN1" w h n ms | 64 x u16 palette | (n+1) x u32 offsets | data
  if (stSize < 12 || memcmp(stFile, "RBN1", 4) != 0) { freeSticker(); return false; }
  memcpy(&stW, stFile + 4, 2); memcpy(&stH, stFile + 6, 2); memcpy(&stN, stFile + 8, 2); memcpy(&stMs, stFile + 10, 2);
  size_t hdr = 12 + 64 * 2 + (size_t)(stN + 1) * 4;
  if (!stW || !stH || stW > LCD_W || stH > LCD_H || !stN || hdr > stSize) { freeSticker(); return false; }
  stPal = (const uint16_t *)(stFile + 12);
  stOfs = (const uint32_t *)(stFile + 12 + 128);
  stData = stFile + hdr;
  if (stOfs[stN] > stSize - hdr) { freeSticker(); return false; }
  size_t need = (size_t)stW * stH;
  if (stIdxCap < need) { if (stIdx) free(stIdx); stIdx = (uint8_t *)ps_malloc(need); stIdxCap = stIdx ? need : 0; }
  if (!stIdx) { freeSticker(); return false; }
  if (stMs < 15) stMs = 15;
  stFrame = -1;
  return true;
}

void stDecode(int f) {
  const uint8_t *d = stData + stOfs[f], *end = stData + stOfs[f + 1];
  uint32_t p = 0;
  const uint32_t n = (uint32_t)stW * stH;
  while (d < end && p < n) {
    uint8_t c = *d++;
    if (c < 0x40)      p += c + 1;
    else if (c < 0x80) { uint32_t L = c - 0x3F; memset(stIdx + p, *d++, min(L, n - p)); p += L; }
    else if (c < 0xC0) { uint32_t L = c - 0x7F; memcpy(stIdx + p, d, min(L, n - p)); d += L; p += L; }
    else               p += (uint32_t)(c - 0xBF) * 64;
  }
}

void drawSticker() {
  if (!stFile || !stIdx) { centerText("Sticker not found", 220, 2, C_LGREY); return; }
  if (stFrame < 0 || millis() >= stNext) {
    stFrame = (stFrame + 1) % stN;
    if (stFrame == 0) memset(stIdx, 0, (size_t)stW * stH);       // frame 0 is stored vs black
    stDecode(stFrame);
    stNext = millis() + stMs;
  }
  uint16_t *fb = gfx->getFramebuffer();
  if (!fb) return;
  int x0 = CX - stW / 2, y0 = CY - stH / 2;
  for (int y = 0; y < stH; y++) {
    int py = y0 + y; if (py < 0 || py >= LCD_H) continue;
    const uint8_t *src = stIdx + (size_t)y * stW;
    uint16_t *dst = fb + py * LCD_W + x0;
    for (int x = 0; x < stW; x++) if (src[x]) dst[x] = stPal[src[x]];
  }
}

// ---------- built-in animated emojis ----------
void thickLine(int x0, int y0, int x1, int y1, int w, uint16_t c) {
  float dx = x1 - x0, dy = y1 - y0, L = sqrtf(dx * dx + dy * dy); if (L < 1) L = 1;
  float nx = -dy / L * w / 2, ny = dx / L * w / 2;
  gfx->fillTriangle(x0 + nx, y0 + ny, x1 + nx, y1 + ny, x1 - nx, y1 - ny, c);
  gfx->fillTriangle(x0 + nx, y0 + ny, x1 - nx, y1 - ny, x0 - nx, y0 - ny, c);
  gfx->fillCircle(x0, y0, w / 2, c); gfx->fillCircle(x1, y1, w / 2, c);
}

void heart(int x, int y, int s, uint16_t c) {
  gfx->fillCircle(x - s / 2, y - s / 4, s / 2 + 1, c);
  gfx->fillCircle(x + s / 2, y - s / 4, s / 2 + 1, c);
  gfx->fillTriangle(x - s, y - s / 8, x + s, y - s / 8, x, y + s, c);
}

void drawEmoji(int id) {
  float t = (millis() - showStart) / 1000.0f;
  const uint16_t YEL = rgb(255, 204, 40), RIM = rgb(232, 150, 20), INK = rgb(70, 40, 20);
  const uint16_t MOUTH = rgb(150, 30, 40), TONGUE = rgb(255, 110, 130), TEAR = rgb(90, 180, 255), WHITE = C_WHITE;
  int bob = (int)(sinf(t * 3.0f) * 6);
  int cx = CX, cy = CY + bob;
  uint16_t face = YEL, rim = RIM;
  if (id == EM_ANGRY) {                                   // red face that pulses
    float k = 0.55f + 0.45f * (0.5f + 0.5f * sinf(t * 6));
    face = rgb(255, (uint8_t)(204 - 150 * k), (uint8_t)(40 - 30 * k)); rim = rgb(200, 40, 20);
    cx += (int)(sinf(t * 40) * 3);                        // shake
  }
  if (id == EM_DIZZY) cx += (int)(sinf(t * 2.5f) * 14);
  gfx->fillCircle(cx, cy, 196, rim);
  gfx->fillCircle(cx, cy, 186, face);
  gfx->fillEllipse(cx - 70, cy - 120, 52, 22, rgb(255, 232, 140));     // soft shine

  // blink for open-eyed emojis
  float bl = fmodf(t, 3.2f); float open = (bl > 3.0f) ? fabsf(bl - 3.1f) / 0.1f : 1.0f;
  const int ex = 68, ey = cy - 42;
  auto ovalEyes = [&](int rx, int ry) {
    int h = max(3, (int)(ry * open));
    gfx->fillEllipse(cx - ex, ey, rx, h, INK); gfx->fillEllipse(cx + ex, ey, rx, h, INK);
    if (open > 0.6f) { gfx->fillCircle(cx - ex - rx / 3, ey - ry / 3, rx / 3, WHITE); gfx->fillCircle(cx + ex - rx / 3, ey - ry / 3, rx / 3, WHITE); }
  };
  auto smile = [&](int y, int r, int w) { gfx->fillArc(cx, y, r, r - w, 25, 155, INK); };

  switch (id) {
    case EM_SMILE:
      ovalEyes(18, 30); smile(cy + 10, 112, 14);
      gfx->fillEllipse(cx - 120, cy + 40, 26, 14, rgb(255, 150, 120)); gfx->fillEllipse(cx + 120, cy + 40, 26, 14, rgb(255, 150, 120));
      break;
    case EM_LAUGH: {
      cy += (int)(fabsf(sinf(t * 9)) * -8);
      gfx->fillArc(cx - ex, ey + 12, 32, 20, 200, 340, INK); gfx->fillArc(cx + ex, ey + 12, 32, 20, 200, 340, INK);
      gfx->fillArc(cx, cy + 20, 110, 0, 0, 180, MOUTH);
      gfx->fillRect(cx - 110, cy + 16, 220, 14, WHITE);
      gfx->fillEllipse(cx, cy + 105, 48, 22, TONGUE);
      int ty = cy - 30 + (int)(fmodf(t * 60, 120));                  // happy tears
      gfx->fillCircle(cx - 150, ty, 10, TEAR); gfx->fillCircle(cx + 150, ty, 10, TEAR);
      break;
    }
    case EM_WINK:
      gfx->fillEllipse(cx - ex, ey, 18, max(3, (int)(30 * open)), INK);
      gfx->fillArc(cx + ex, ey + 12, 32, 20, 200, 340, INK);
      smile(cy + 10, 112, 14);
      gfx->fillEllipse(cx + 40, cy + 112, 26, 20 + (int)(4 * sinf(t * 5)), TONGUE);
      break;
    case EM_LOVE: {
      int s = 34 + (int)(6 * sinf(t * 7));
      heart(cx - ex, ey, s, rgb(240, 40, 70)); heart(cx + ex, ey, s, rgb(240, 40, 70));
      smile(cy + 10, 112, 14);
      for (int k = 0; k < 3; k++) {                                   // floating hearts
        float u = fmodf(t * 0.6f + k / 3.0f, 1.0f);
        heart(cx + 150 - k * 140, cy + 140 - (int)(u * 330), 12 + k * 3, rgb(255, 90, 120));
      }
      break;
    }
    case EM_SURPRISED: {
      float p = 1.0f + 0.06f * sinf(t * 8);
      gfx->fillCircle(cx - ex, ey, (int)(40 * p), WHITE); gfx->fillCircle(cx + ex, ey, (int)(40 * p), WHITE);
      gfx->fillCircle(cx - ex, ey, 18, INK); gfx->fillCircle(cx + ex, ey, 18, INK);
      gfx->fillArc(cx - ex, ey - 30, 62, 50, 220, 320, INK); gfx->fillArc(cx + ex, ey - 30, 62, 50, 220, 320, INK);
      gfx->fillEllipse(cx, cy + 90, 34, (int)(44 * p), MOUTH);
      break;
    }
    case EM_SAD: {
      ovalEyes(16, 26);
      thickLine(cx - ex - 34, ey - 38, cx - ex + 22, ey - 56, 10, INK);
      thickLine(cx + ex + 34, ey - 38, cx + ex - 22, ey - 56, 10, INK);
      gfx->fillArc(cx, cy + 150, 80, 66, 215, 325, INK);
      int ty = ey + 30 + (int)(fmodf(t * 70, 150));
      gfx->fillCircle(cx + ex + 6, ty, 12, TEAR); gfx->fillTriangle(cx + ex - 5, ty - 4, cx + ex + 17, ty - 4, cx + ex + 6, ty - 24, TEAR);
      break;
    }
    case EM_CRY: {
      gfx->fillArc(cx - ex, ey - 6, 30, 19, 20, 160, INK); gfx->fillArc(cx + ex, ey - 6, 30, 19, 20, 160, INK);
      for (int sd = -1; sd <= 1; sd += 2) {                             // two rivers of tears
        gfx->fillRoundRect(cx + sd * ex - 12, ey + 18, 24, 150, 12, TEAR);
        int dy = (int)(fmodf(t * 120, 140));
        gfx->fillCircle(cx + sd * ex, ey + 30 + dy, 8, rgb(200, 235, 255));
      }
      int w = (int)(6 * sinf(t * 10));
      gfx->fillEllipse(cx, cy + 110, 70 + w, 34 - w / 2, MOUTH);
      break;
    }
    case EM_ANGRY:
      gfx->fillEllipse(cx - ex, ey + 10, 16, 22, INK); gfx->fillEllipse(cx + ex, ey + 10, 16, 22, INK);
      thickLine(cx - ex - 40, ey - 40, cx - ex + 30, ey - 12, 16, INK);
      thickLine(cx + ex + 40, ey - 40, cx + ex - 30, ey - 12, 16, INK);
      gfx->fillArc(cx, cy + 150, 76, 60, 220, 320, INK);
      break;
    case EM_SLEEPY: {
      thickLine(cx - ex - 30, ey + 6, cx - ex + 30, ey + 6, 10, INK);
      thickLine(cx + ex - 30, ey + 6, cx + ex + 30, ey + 6, 10, INK);
      int mo = 14 + (int)(6 * sinf(t * 2));
      gfx->fillEllipse(cx, cy + 90, mo, mo + 4, MOUTH);
      for (int k = 0; k < 3; k++) {                                   // floating Z z z
        float u = fmodf(t * 0.45f + k / 3.0f, 1.0f);
        gfx->setTextColor(rgb(120 + (int)(135 * (1 - u)), 120 + (int)(135 * (1 - u)), 255));
        gfx->setTextSize(3 + (int)(u * 4));
        gfx->setCursor(cx + 90 + (int)(u * 70), cy - 60 - (int)(u * 150));
        gfx->print("Z");
      }
      break;
    }
    case EM_DIZZY:
      for (int sd = -1; sd <= 1; sd += 2) {
        for (float a = 0; a < 4 * PI; a += 0.12f) {
          float r = a * 3.4f, ang = a + t * 6 * sd;
          gfx->fillCircle(cx + sd * ex + (int)(cosf(ang) * r), ey + (int)(sinf(ang) * r), 4, INK);
        }
      }
      for (int x = -70; x < 70; x += 4) gfx->fillCircle(cx + x, cy + 100 + (int)(sinf(x * 0.09f + t * 6) * 10), 6, INK);
      break;
    case EM_COOL:
      gfx->fillRoundRect(cx - ex - 52, ey - 32, 104, 70, 24, rgb(20, 20, 25));
      gfx->fillRoundRect(cx + ex - 52, ey - 32, 104, 70, 24, rgb(20, 20, 25));
      thickLine(cx - 20, ey - 10, cx + 20, ey - 10, 10, rgb(20, 20, 25));
      thickLine(cx - ex - 140, ey - 20, cx - ex - 52, ey - 14, 8, rgb(20, 20, 25));
      thickLine(cx + ex + 140, ey - 20, cx + ex + 52, ey - 14, 8, rgb(20, 20, 25));
      {
        int gx = (int)(fmodf(t * 80, 200)) - 50;                       // glint sweeping across the lenses
        if (gx > -40 && gx < 40) { thickLine(cx - ex + gx - 10, ey + 20, cx - ex + gx + 10, ey - 20, 6, WHITE); thickLine(cx + ex + gx - 10, ey + 20, cx + ex + gx + 10, ey - 20, 6, WHITE); }
      }
      gfx->fillArc(cx + 20, cy + 20, 90, 76, 30, 120, INK);            // smirk
      break;
  }
}

void handlePlay() {
  int dur = server.hasArg("dur") ? server.arg("dur").toInt() : 30;
  if (server.arg("type") == "emoji") {
    int id = server.arg("id").toInt();
    if (id < 0 || id >= EM_COUNT) { server.send(400, "text/plain", "bad emoji"); return; }
    freeSticker();
    showEmoji = id;
  } else {
    String nm = cleanName(server.arg("name"));
    if (!loadSticker(nm)) { server.send(404, "text/plain", "sticker not found"); return; }
    showEmoji = -1; showName = nm;
  }
  showOn = true; showStart = millis(); previewFace = -1;
  showUntil = dur > 0 ? millis() + (uint32_t)dur * 1000UL : 0;
  curBright = 0;                                   // wake the screen
  server.send(200, "text/plain", "playing");
}

void startWeb() {
  server.on("/", handleRoot);
  server.on("/config", handleConfig);
  server.on("/status", handleStatus);
  server.on("/scan", handleScan);
  server.on("/save", HTTP_POST, handleSave);
  server.on("/live", HTTP_POST, handleLive);
  server.on("/lottie.js", []() { server.sendHeader("Cache-Control", "max-age=86400"); server.send_P(200, "application/javascript", LOTTIE_JS); });
  server.on("/stickers", handleStickerList);
  server.on("/stupload", HTTP_POST, []() { server.send(200, "text/plain", "ok"); }, handleStickerUpload);
  server.on("/stdel", HTTP_POST, handleStickerDelete);
  server.on("/play", HTTP_POST, handlePlay);
  server.on("/stop", HTTP_POST, []() { stopShow(); server.send(200, "text/plain", "stopped"); });
  server.onNotFound(handleNotFound);
  server.begin();
}

void setup() {
  Serial.begin(115200);
  delay(300);
  Serial.println("\nBambu Retina starting");
  psLock = xSemaphoreCreateMutex();

  pinMode(LCD_EN, OUTPUT);
  digitalWrite(LCD_EN, HIGH);
  delay(50);
  Wire.begin(TP_SDA, TP_SCL, 400000);

  if (!gfx->begin()) {
    Serial.println("Display init failed (not enough PSRAM? enable OPI PSRAM)");
    while (1) delay(1000);
  }
  loadSettings();
  setBright(cfg.bright);
  gfx->fillScreen(C_BLACK);
  gfx->flush();

  randomSeed(esp_random());
  fsOk = FFat.begin(true);                           // sticker storage (FATFS partition)
  if (fsOk && !FFat.exists("/st")) FFat.mkdir("/st");
  Serial.printf("Sticker storage: %s\n", fsOk ? "FFat OK" : "not available (check partition scheme)");
  setupFilter();
  buildSpoolMask();

  char nm[24]; snprintf(nm, sizeof(nm), "BambuRetina-%04X", (uint16_t)(ESP.getEfuseMac() >> 32));
  apName = nm;
  WiFi.setHostname("bamburetina");
  WiFi.mode(WIFI_STA);
  WiFi.setSleep(false);
  if (cfg.ssid.length()) WiFi.begin(cfg.ssid.c_str(), cfg.pass.c_str());
  else startHotspot(false);                          // nothing saved yet -> setup hotspot
  wifiLostSince = millis();
  configTime(cfg.tz, 0, "pool.ntp.org", "time.google.com");
  startWeb();

  topicReport  = String("device/") + cfg.serial + "/report";
  topicRequest = String("device/") + cfg.serial + "/request";
  net.setInsecure();                 // printer uses a self-signed cert
  net.setHandshakeTimeout(8);        // give up on an unreachable printer after ~8 s
  mqtt.setSocketTimeout(8);
  mqtt.setServer(cfg.ip.c_str(), 8883);
  mqtt.setCallback(onMqtt);
  mqtt.setKeepAlive(30);
  if (!mqtt.setBufferSize(32768)) Serial.println("MQTT buffer alloc failed");
  xTaskCreatePinnedToCore(mqttTask, "mqtt", 16384, nullptr, 1, nullptr, 0);   // core 0, display stays on core 1
}

void loop() {
  // --- web app + captive portal ---
  server.handleClient();
  if (apOn) dns.processNextRequest();
  if (restartAt && millis() > restartAt) ESP.restart();
  if (previewFace >= 0 && millis() > previewUntil) previewFace = -1;
  if (lookSaveAt && millis() > lookSaveAt) { saveLook(); lookSaveAt = 0; }
  if (showOn && showUntil && millis() > showUntil) stopShow();

  // --- network ---
  static bool mdnsOn = false;
  if (WiFi.status() == WL_CONNECTED) {
    wifiLostSince = millis();
    if (!mdnsOn) { mdnsOn = MDNS.begin("bamburetina"); if (mdnsOn) MDNS.addService("http", "tcp", 80); }
    if (apOn && !apForced) stopHotspot();             // home Wi-Fi works again -> close hotspot
    // printer connection is handled by mqttTask (background)
  } else if (!apOn && millis() - wifiLostSince > 30000) {
    startHotspot(false);                              // can't reach Wi-Fi for 30 s -> setup hotspot
  }

  // --- touch: tap toggles face/stats while printing, and wakes screen ---
  static bool touching = false;
  static uint32_t touchStart = 0;
  int16_t tx, ty;
  bool t = readTouch(tx, ty);
  static bool longFired = false;
  if (t && !touching) { touching = true; touchStart = millis(); longFired = false; }
  if (t && touching && !longFired && millis() - touchStart > 3000) {
    longFired = true;                                 // hold 3 s -> open setup hotspot
    if (apOn && apForced) stopHotspot(); else startHotspot(true);
  }
  if (!t && touching) {
    touching = false;
    if (!longFired && millis() - touchStart < 600 && showOn) {
      stopShow();                         // tap ends an emoji / sticker
    } else if (!longFired && millis() - touchStart < 600) {
      page = (page + 1) % P_COUNT;        // tap = next page
      pageSince = millis();
      holdUntil = millis() + 20000;       // stay there for 20 s, then auto again
      idleSince = millis();
    }
  }

  // --- mode / brightness ---
  xSemaphoreTake(psLock, portMAX_DELAY);
  Mode m = computeMode();
  xSemaphoreGive(psLock);
  if (m != mode) {
    if (m == M_PRINTING && mode != M_PAUSED) { page = P_EYES; pageSince = millis(); }  // start with the eyes
    mode = m; idleSince = millis();
  }
  bool longIdle = (mode == M_IDLE || mode == M_FINISHED) &&
                  millis() - idleSince > (uint32_t)IDLE_DIM_MIN * 60000UL;
  setBright(longIdle ? min(BRIGHT_IDLE, cfg.bright) : cfg.bright);

  // --- printing carousel: eyes -> % -> time -> layer -> nozzle -> bed ---
  if ((int32_t)(millis() - holdUntil) > 0 && millis() - pageSince > PAGE_MS[page]) {
    page = (page + 1) % P_COUNT;
    pageSince = millis();
  }

  // --- render ~25 fps ---
  static uint32_t lastFrame = 0;
  if (millis() - lastFrame < 40) return;
  lastFrame = millis();

  xSemaphoreTake(psLock, portMAX_DELAY);
  gfx->fillScreen(C_BLACK);
  switch (mode) {
    case M_WIFI:     screenConnecting("Wi-Fi", cfg.ssid.c_str()); break;
    case M_MQTT:     screenConnecting("Printer", cfg.ip.c_str()); break;
    case M_SETUP:    screenSetup(); break;
    case M_PREVIEW:  drawEyes(CY, C_CYAN, E_NORMAL); break;
    case M_SHOW:     if (showEmoji >= 0) drawEmoji(showEmoji); else drawSticker(); break;
    case M_IDLE:     screenIdle(); break;
    case M_PREPARE:  screenPrepare(); break;
    case M_STAGE:    screenStage(findStage(ps.stage)); break;
    case M_PRINTING: screenPrinting(false); break;
    case M_PAUSED:   screenPrinting(true); break;
    case M_FINISHED: screenFinished(); break;
    case M_FAILED:   screenFailed(); break;
  }
  xSemaphoreGive(psLock);
  gfx->flush();
}
