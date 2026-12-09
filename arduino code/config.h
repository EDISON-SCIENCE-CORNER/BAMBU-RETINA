#pragma once
// ======== EDIT THESE ========

// Your Wi-Fi (2.4 GHz)
#define WIFI_SSID      "edison science corner"
#define WIFI_PASS      "eeeeeeee"

// Bambu printer (same network)
//  IP          : printer screen -> Settings -> Network / WLAN
//  Access code : printer screen -> Settings -> Network / WLAN -> Access Code (8 chars)
//  Serial      : printer screen -> Settings -> Device / About  (or Bambu Studio -> Device)
#define PRINTER_IP          "10.34.150.238"
#define PRINTER_SERIAL      "888888888888888"
#define PRINTER_ACCESS_CODE "6603f6f2"

// Clock on idle screen: offset from UTC in seconds (India = 19800)
#define TZ_OFFSET_SEC  19800

// Display offset — keep whatever worked in your AMOLED test sketch (6 or 0)
#define COL_OFFSET 6
#define ROW_OFFSET 0

// Brightness
#define BRIGHT_ACTIVE 255
#define BRIGHT_IDLE   40          // dims after IDLE_DIM_MIN of idle (protects AMOLED)
#define IDLE_DIM_MIN  10
