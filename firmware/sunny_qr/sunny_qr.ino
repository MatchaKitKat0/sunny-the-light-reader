// ═════════════════════════════════════════════════════════════════
//  SUNNY THE LIGHT READER — full sketch, V2 HARDWARE (egg board)
//  Seeed XIAO ESP32-C3 + AS7341 + TSL2591 + VEML6075
//  + 0.49" 64x32 OLED + microSD + LiPo
// ═════════════════════════════════════════════════════════════════
//
//  ARDUINO IDE SETTINGS
//    Board:            "XIAO_ESP32C3" (or "ESP32C3 Dev Module" — this sketch
//                      uses raw GPIO numbers, so either works)
//    Partition Scheme: "Huge APP (3MB No OTA/1MB SPIFFS)"  ← REQUIRED.
//                      The sketch (~1.4 MB) doesn't fit the default 1.25 MB
//                      app partition. If your board entry has no Partition
//                      Scheme menu, pick "ESP32C3 Dev Module" instead.
//    USB CDC On Boot:  Enabled  (otherwise the Serial Monitor stays empty)
//    Libraries:        U8g2, Adafruit AS7341, Adafruit TSL2591,
//                      Adafruit VEML6075 (SD, SPI, LittleFS, DNSServer and
//                      ESPmDNS come with the core)
//    Files:            sunny_qr.ino, dashboard_html.h, pages_html.h,
//                      sunny_logo.h, qrcodegen.c, qrcodegen.h — all in the
//                      same sketch folder.
//
//  CHANGELOG — FIRMWARE 2.0: FIRST-RUN EXPERIENCE (December 2026)
//
//   A. "Sunny's WiFi" comes first. Sunny's own network (what used to be
//      called AP mode) starts about a second after power-on and is ALWAYS
//      on. Its name is the DEVICE_ID with a capital ("Sunny-2"), its
//      password is AP_PASSWORD. Boot no longer waits for any other WiFi.
//
//   B. Other WiFi (home / venue) is joined in the BACKGROUND. Networks are
//      added from the web page (Settings) and saved on the device, so no
//      reflash is needed. The WIFI_NETWORKS list in this file still works
//      as a built-in list (handy for flashing several units for a venue).
//
//   C. The first screen is a WiFi QR code: scanning it with a phone camera
//      joins Sunny's WiFi, no typing. It is the ONLY QR code (a second one
//      that opened the page was removed: two in a row was confusing). The
//      "No QR?" screen shows the network name and password as text.
//
//   D. Captive portal: when a phone joins Sunny's WiFi, a welcome page
//      pops up by itself, with a button to the dashboard.
//
//   E. Optional owner PIN. There is NO PIN by default. If the owner sets
//      one in Settings (e.g. for an exhibition), then Settings, deleting
//      recordings and UV calibration ask for it. Looking at the dashboard
//      and recording never need a PIN.
//
//   F. Screens (right button steps through them):
//        getting on:        Join QR → "join Sunny-2" (name + password)
//        what Sunny sees:   spectrum → infrared → UV
//        about this Sunny:  Status → "also on WiFi" (only if Sunny knows
//                           another network; two pages: name, then address)
//      Only ONE address is ever a screen of its own: the one on the other
//      network. Sunny's own 192.168.4.1 appears only in the "phone joined"
//      message. "joined WiFi <name>" flashes up when Sunny gets onto a
//      network.
//      "phone joined" flashes up whenever a phone joins Sunny's WiFi.
//
//   G. Sunny also answers to http://<DEVICE_ID>.local (e.g. sunny-2.local)
//      on phones and computers that support it.
//
//   L. Button bar. The bottom row of the screen now says what the two
//      buttons do, right above them: "● rec" / "■ stop" on the left,
//      "next ›" on the right. (The battery icon is gone from the screens;
//      battery is on the Status screen in numbers.) The left button asks
//      "Start recording?" and the answer is LEFT = no, RIGHT = yes (it
//      used to be "press left twice, right cancels"). Sensor screens lost
//      their chip-name title line to make room; the values are unchanged.
//
//   I. Looking for other WiFi is gentler on Sunny's own WiFi: each look is
//      ~1.5 s instead of ~4 s, the gap between looks doubles (30 s up to
//      5 min) while nothing can be joined, and Sunny doesn't look for 30 s
//      after a phone joins. Holding the right button still looks at once.
//
//   J. Welcome page works like a public-WiFi sign-in: it pops up when a
//      phone joins, and its CONNECT button is what tells an iPhone "you
//      are online". The pop-up window then shows Done, and the next
//      button opens the dashboard (in Safari, where iOS allows it).
//
//   K. Boot shows what it is doing under the title (storage / SD card /
//      sensors / web page) and prints how long each took. Serial output no
//      longer waits when USB is plugged in but nothing is reading it, and
//      the boot no longer asks the SD card how full it is (slow on big
//      cards).
//
//   H. Battery percentage reworked (see BATTERY below): readings are
//      spread out and median-filtered so WiFi bursts don't move it, the
//      number only counts DOWN while on battery, and while Sunny is on a
//      charger it says "charging" instead of a (meaningless) percentage.
//
//   M. Faint networks are left alone. A known WiFi network weaker than
//      WIFI_MIN_JOIN_RSSI (-80 dBm) is no longer tried: such a join failed
//      anyway and froze Sunny on the "I am ..." screen for ~10 s, because
//      the sensor bus stopped answering while the radio kept trying. The
//      spectrum sensor is also not read while a join is in progress.
//
//  CHANGELOG — V2 HARDWARE PORT (November 2026)
//
//   1. Pins moved to the V2 board (see V2 PIN MAP below). I2C is now
//      GPIO6/7 (was 5/6). The old V1 lines that drove GPIO7 and GPIO10
//      HIGH are GONE — on V2 those are SCL and SD MOSI.
//
//   2. Sensors, OLED and microSD sit on a switched rail (Q1, gate on D0 /
//      GPIO2, active LOW). It is switched on with the soft start from the
//      bring-up test, before anything touches the I2C bus.
//
//   3. OLED is now the 0.49" 64x32 SSD1306, driven with U8g2 (the
//      Adafruit_SSD1306 128x64 + offset code is gone). Every screen was
//      redrawn for 64x32, and a 3-bar BATTERY ICON sits in the top-right
//      corner of every screen. The REC dot moved just left of it.
//
//   4. Two buttons instead of one (left = B / GPIO9, right = A / GPIO8):
//        RIGHT short press → next screen (or cancel a confirm screen)
//        RIGHT hold 3 s    → look for a known WiFi network now
//        LEFT  short press → "press again to record / right button to
//                             cancel"; LEFT again starts recording (the
//                             REC dot blinks top right). The same two
//                             presses stop it. Cancels itself after 5 s.
//      Both read LOW when pressed. Left (B) is also the BOOT button: don't
//      hold it (or both together) while powering on.
//
//   5. Battery voltage on D1 / GPIO3 through the 100k/100k divider.
//      New "Battery" screen, battery in /light and on the dashboard.
//      Low-battery protection: at ≤3.40 V the log is closed, the sensor
//      rail is switched off and Sunny deep-sleeps, checking again every
//      5 minutes and only waking fully above 3.50 V.
//
//   6. Recording goes to the microSD card when one is mounted, and falls
//      back to internal flash (LittleFS) otherwise — same CSV format, same
//      /recording.csv download. Rotation only applies to flash.
//
//   7. AS7341 white LED is explicitly switched off.
//
//   8. Screens: see item F above for the current order. Status shows
//      battery, sensor icons (✓ "ok" / crossed-out "off"), and where
//      recordings go.
//
//   9. Recording from the dashboard: RECORD button, row-interval drop-down
//      (saved across reboots), one file per recording named by its start
//      date/time, and a file picker for download / delete.
//
//  Earlier changelogs (local time, VEML6075 rework) still apply — see the
//  comments in the relevant sections.
//
// ═════════════════════════════════════════════════════════════════

#include <Wire.h>
#include <SPI.h>
#include <FS.h>
#include <SD.h>
#include <LittleFS.h>          // fallback recording storage (internal flash)
#include <WiFi.h>
#include <esp_wifi.h>          // For low-level beacon interval control
#include <esp_sntp.h>          // NTP sync-notification callback
#include <esp_sleep.h>         // low-battery deep sleep
#include <driver/gpio.h>       // gpio_pullup_en() for the SD line test
#include <sys/time.h>          // settimeofday() for browser time sync
#include <WebServer.h>
#include <DNSServer.h>         // captive portal: the welcome page pops up by itself
#include <ESPmDNS.h>           // http://sunny-N.local
#include <WiFiUdp.h>
#include <Preferences.h>       // settings kept across reboots
#include <vector>
#include <algorithm>
#include <U8g2lib.h>
#include <Adafruit_AS7341.h>
#include <Adafruit_VEML6075.h>
#include "Adafruit_TSL2591.h"
#include "qrcodegen.h"          // Nayuki QR generator (MIT) — qrcodegen.c/.h sit in this folder

// ═════════════════════════════════════════════════════════════════
//  ⚠  PER-UNIT CONFIG — CHANGE THESE TWO LINES FOR EACH SUNNY  ⚠
// ═════════════════════════════════════════════════════════════════
//   Unit | DEVICE_ID  | AP_CHANNEL
//   -----|------------|------------
//     1  | "sunny-1"  |  1
//     2  | "sunny-2"  |  6
//     3  | "sunny-3"  | 11
//     4  | "sunny-4"  |  1
//     5  | "sunny-5"  |  6
//
// DEVICE_ID becomes the first field of every UDP packet, the CSV download
// filename, the "I am ..." boot screen, the name of Sunny's WiFi (with a
// capital: "Sunny-2") and the address http://sunny-2.local. Keep it short
// (it must fit the 64 px OLED next to the sun icon: 7 characters max), use
// only letters, digits and "-", and avoid tabs/newlines.
// sunny-4: UDP channel at 8000
const char* DEVICE_ID = "sunny-2";
const uint8_t AP_CHANNEL = 6;
// ═════════════════════════════════════════════════════════════════

// ─────────────────────────────────────────
//  V2 PIN MAP  (XIAO ESP32-C3, raw GPIO numbers)
// ─────────────────────────────────────────
const int PIN_PWR_EN   = 2;   // D0  — Q1 gate. LOW = sensor/OLED/SD rail ON. R3 pulls it HIGH (off) at boot
const int PIN_BATT     = 3;   // D1  — battery divider midpoint (VBAT / 2)
const int PIN_SD_SCK   = 4;   // D2
const int PIN_SD_MISO  = 5;   // D3
const int PIN_SDA      = 6;   // D4
const int PIN_SCL      = 7;   // D5
const int PIN_BTN_A    = 8;   // D8  — button A to GND, R7 10k pull-up (strapping pin)
const int PIN_BTN_B    = 9;   // D9  — button B to GND, internal pull-up (also BOOT)
const int PIN_SD_MOSI  = 10;  // D10
const int PIN_SD_CS    = 20;  // D7
// D6 / GPIO21 is free (boot-log TX — don't use as an input)

// ─────────────────────────────────────────
//  OLED  — 0.49" 64x32 SSD1306 on I2C 0x3C
// ─────────────────────────────────────────
// Confirmed working in the bring-up test. If the picture is ever shifted
// or garbled, swap in the commented NONAME constructor.
U8G2_SSD1306_64X32_1F_F_HW_I2C u8g2(U8G2_R0, U8X8_PIN_NONE);
// U8G2_SSD1306_64X32_NONAME_F_HW_I2C u8g2(U8G2_R0, U8X8_PIN_NONE);

#define OLED_W 64
#define OLED_H 32

// Fonts. 5x7 gives 12 characters across.
#define FONT_SMALL u8g2_font_5x7_tf
#define FONT_BIG   u8g2_font_7x14B_tf
#define FONT_TINY  u8g2_font_4x6_tf    // 16 chars across — button bar, long words

// SCREEN LAYOUT (64 x 32 pixels)
//
//   rows  0..23   content: three lines of the 5x7 font (LINE1..LINE3)
//   row   24      gap
//   rows 25..31   BUTTON BAR: what the two buttons below the screen do now
//
//        ● rec                  next ›
//        └ left button          └ right button
//
// The join-QR screen is the exception: the QR code needs the full height,
// so only "next ›" is shown there, at the bottom right.
// The battery is NOT shown on every screen (it made the bar cramped): it is
// on the Status screen, in volts and percent.
const int LINE1 = 7, LINE2 = 15, LINE3 = 23;
const int BAR_BASELINE = 31;            // tiny font: letters on rows 26..30

// Little pictures in front of the left button's word
const uint8_t BAR_NONE   = 0;
const uint8_t BAR_DOT    = 1;           // ● "rec"
const uint8_t BAR_SQUARE = 2;           // ■ "stop" (blinks: a recording is running)
const uint8_t BAR_LEFT   = 3;           // ‹ "no"

Adafruit_AS7341   as7341;
Adafruit_VEML6075 veml;
Adafruit_TSL2591  tsl = Adafruit_TSL2591(2591);

WebServer server(80);
DNSServer dnsServer;
WiFiUDP   udp;

// Types live up here, before the first function, because the Arduino IDE
// inserts auto-generated prototypes above the first function — anything
// they mention must already be declared.
struct RecFile { String name; size_t size; };   // one entry of the /files list

enum BtnEvent { BTN_NONE, BTN_SHORT, BTN_LONG };

struct Button {
  uint8_t pin;
  bool down;
  unsigned long changedAt;
  unsigned long downAt;
  bool longFired;
};

struct SavedNet { String ssid; String pass; };            // a WiFi network saved from Settings
struct ScanNet  { String ssid; int32_t rssi; bool lock; };// one network found by a scan

enum NetState  : uint8_t { NET_IDLE, NET_SCANNING, NET_CONNECTING };
enum AddResult : uint8_t { ADD_NONE, ADD_RUNNING, ADD_OK, ADD_FAILED };

// ─────────────────────────────────────────
//  RADIO POWER
// ─────────────────────────────────────────
// On V1 this was a fix for the C3-OLED board's flawed RF stage. The XIAO
// doesn't have that flaw, so this is now just a range/battery trade-off:
// lower = less current per WiFi burst. 13 dBm is known to work at the venue;
// raise to WIFI_POWER_15dBm or WIFI_POWER_19_5dBm if a unit needs more range.
const wifi_power_t TX_POWER = WIFI_POWER_13dBm;

// ─────────────────────────────────────────
//  SUNNY'S WIFI  ← Sunny's own network. Always on, starts first.
// ─────────────────────────────────────────
// The network name is the DEVICE_ID with a capital first letter
// ("sunny-2" → "Sunny-2"). People join it by scanning the QR code on the
// first screen, or by typing the password shown on the "No QR?" screen.
//
// AP_PASSWORD: 8+ characters. Keep it at 16 characters or fewer so it fits
// one line of the OLED, and so the join QR code keeps some error
// correction (name + password together should stay under ~25 characters).
const char* AP_PASSWORD    = "sunnythelight";
const uint8_t AP_MAX_CLIENTS = 8;            // phones on Sunny's WiFi at once (10 is the chip's limit;
                                             // each open dashboard asks for data 4x a second)
const uint16_t AP_BEACON_INTERVAL_MS = 100;

char ap_ssid_full[24] = "";                  // "Sunny-2"
IPAddress ap_ip;                             // 192.168.4.1
uint8_t apStations = 0;                      // phones on Sunny's WiFi right now

// ─────────────────────────────────────────
//  OWNER PIN
// ─────────────────────────────────────────
// OPTIONAL, and off by default: a new Sunny has no PIN and everything is
// open to whoever is on Sunny's WiFi. The owner can set a PIN in Settings
// (4 to 8 digits, saved on the device) — worth doing for an exhibition.
// With a PIN set, Settings, deleting recordings and UV calibration ask
// for it. Removing the PIN in Settings switches this off again.
// To reset a forgotten PIN: Tools → "Erase All Flash Before Sketch Upload:
// Enabled", upload once (this also clears saved WiFi and calibration).
String ownerPin;                             // "" = no PIN set
uint8_t pinFails = 0;                        // wrong tries in a row
bool pinLocked = false;
unsigned long pinLockedAt = 0;
const uint8_t PIN_MAX_FAILS = 5;
const unsigned long PIN_LOCK_MS = 60000;

// ─────────────────────────────────────────
//  OTHER WIFI (home / venue)  ← joined in the background
// ─────────────────────────────────────────
// Normally you add networks from the web page: Settings → "Add a WiFi
// network". They are saved on the device (up to MAX_SAVED_WIFI).
//
// The list below is BUILT IN to the firmware and is tried as well — handy
// when flashing several units for one venue. It is EMPTY in the published
// code: anyone who can read this file can read these passwords, so never
// commit a filled-in list to a public repository.
struct WiFiCred { const char* ssid; const char* pass; };
const WiFiCred WIFI_NETWORKS[] = {
  // { "name", "password" },   ← add networks here (keep them out of GitHub)
};
const int NUM_WIFI_NETWORKS = sizeof(WIFI_NETWORKS) / sizeof(WIFI_NETWORKS[0]);

const int MAX_SAVED_WIFI = 6;
std::vector<SavedNet> savedNets;             // loaded from settings storage at boot

const unsigned long WIFI_JOIN_TIMEOUT_MS      = 12000;   // per network
// While Sunny looks for other networks, or tries to join one, its radio
// leaves the channel Sunny's WiFi is on — and a phone that tries to JOIN
// Sunny's WiFi in that moment gets "Unable to join the network". So:
//  - each look is kept short (WIFI_SCAN_MS_PER_CHANNEL x 13 channels);
//  - the gap between looks starts at WIFI_RETRY_INTERVAL_MS and doubles
//    every time nothing could be joined, up to WIFI_RETRY_MAX_MS;
//  - while phones are on Sunny's WiFi the gap is at least WIFI_RETRY_BUSY_MS;
//  - no look starts within WIFI_QUIET_AFTER_PHONE_MS of a phone joining.
// Holding the right button for 3 s always looks straight away.
const unsigned long WIFI_RETRY_INTERVAL_MS    = 30000;
const unsigned long WIFI_RETRY_MAX_MS         = 300000;
const unsigned long WIFI_RETRY_BUSY_MS        = 120000;
const unsigned long WIFI_QUIET_AFTER_PHONE_MS = 30000;
const uint32_t      WIFI_SCAN_MS_PER_CHANNEL  = 110;     // the core's default is 300
// A known network weaker than this is not tried at all. A join to a very
// faint network (seen at -86 dBm) fails anyway, keeps the radio busy for the
// whole WIFI_JOIN_TIMEOUT_MS, and the sensor bus stopped answering meanwhile.
// Adding a network from Settings is always tried, whatever its strength.
const int           WIFI_MIN_JOIN_RSSI        = -80;     // dBm
unsigned long joinRetryMs = WIFI_RETRY_INTERVAL_MS;      // current gap between looks

// Background join state (see serviceNetwork())
NetState netState = NET_IDLE;
unsigned long netStateSince = 0;
bool netJoinAfterScan = false;               // the running scan is for joining, not just for the list
unsigned long nextJoinAt = 0;                // when to look for a known network next
bool staWasConnected = false;
String joinSsid, joinPass;                   // network being tried right now
std::vector<String> joinTried;               // already tried in this round
std::vector<ScanNet> scanCache;              // result of the last scan, strongest first
volatile uint8_t staLastReason = 0;          // why the last attempt dropped (WIFI_REASON_*)

// Phones (by the last number of their address on Sunny's WiFi) that have
// pressed CONNECT on the welcome page. See captiveRedirect().
volatile bool captiveReleased[256];

// "Add a WiFi network" from Settings
bool addQueued = false;                      // start it on the next loop
bool addPending = false;                     // the attempt in progress is this one → save if it works
String addSsid, addPass;
AddResult addResult = ADD_NONE;
String addMsg;

// ─────────────────────────────────────────
//  UDP TARGETS  ← EDIT THE IPS YOU WANT TO RECEIVE SENSOR DATA
// ─────────────────────────────────────────
const char* UDP_TARGETS[] = {
  "172.22.0.144",    // ← Pi #1 (animator)
  // "172.22.0.82",    // ← Pi #2 (other artwork)
  "172.22.0.104",    // ← your laptop
  "192.168.178.118",   // ← laptop at home
};
const int NUM_UDP_TARGETS = sizeof(UDP_TARGETS) / sizeof(UDP_TARGETS[0]);

const unsigned long UDP_INTERVAL_MS = 100;
const uint16_t UDP_PORT = 9000;

// ─────────────────────────────────────────
//  TIME SYNC  ← local clock for CSV timestamps
// ─────────────────────────────────────────
// NTP whenever Sunny has joined a WiFi with internet (it runs in the
// background); otherwise the dashboard pushes the browser's clock to
// /settime. See the timezone examples below.
//   Amsterdam/Berlin/Paris : "CET-1CEST,M3.5.0,M10.5.0/3"
//   London                 : "GMT0BST,M3.5.0/1,M10.5.0"
//   UTC                    : "UTC0"
const char* TZ_POSIX       = "CET-1CEST,M3.5.0,M10.5.0/3";
const char* NTP_SERVER     = "pool.ntp.org";
const char* NTP_SERVER_2   = "time.google.com";

bool time_synced = false;
volatile bool ntp_synced = false;
const char* time_source = "none";    // "none" | "browser" | "ntp"

void onNtpSync(struct timeval* tv) {
  ntp_synced  = true;
  time_synced = true;
  time_source = "ntp";
}

// ─────────────────────────────────────────
//  BATTERY  ← LiPo on the XIAO's VBAT pad, sensed on D1
// ─────────────────────────────────────────
// R1/R2 halve the battery voltage (4.2 V → 2.1 V), well inside the ADC's
// 0–2.5 V range at 11 dB attenuation.
//
// CALIBRATION: measure the battery with a multimeter, compare with the
// "Battery" screen (or batt_v on /light), and set
//      BATT_CAL = multimeter_volts / sunny_volts
// e.g. multimeter 3.95, Sunny 3.91 → BATT_CAL = 1.010.
const float BATT_DIVIDER = 2.0f;
const float BATT_CAL     = 1.000f;

// Icon thresholds (resting voltage). The 3 bars light up at:
const float BATT_3BAR_V  = 3.90f;
const float BATT_2BAR_V  = 3.75f;
const float BATT_1BAR_V  = 3.55f;
const float BATT_LOW_V   = 3.50f;   // below this the empty icon blinks

// Protection. The cell's own cut-off (2.4 V) is far too low to be useful —
// the XIAO's regulator drops out around 3.4 V — so firmware stops first.
// NOTE: on USB with NO battery fitted, the XIAO's BAT pad can read odd
// voltages. If Sunny goes to sleep while on USB only, set this to false
// until the battery is connected.
const bool  LOW_BATT_PROTECT     = true;   // set false to disable deep sleep entirely
const float BATT_SHUTDOWN_V      = 3.40f;  // go to sleep at or below this...
const uint8_t BATT_SHUTDOWN_COUNT = 10;    // ...for this many readings in a row (≈20 s)
const float BATT_WAKE_MIN_V      = 3.50f;  // only fully wake above this (hysteresis)
const float BATT_PRESENT_MIN_V   = 2.50f;  // below this: no battery / no reading — ignore
const uint64_t BATT_RECHECK_SLEEP_US = 5ULL * 60ULL * 1000000ULL;   // 5 min
const unsigned long BATT_POLL_MS = 2000;
const float BATT_EMA_ALPHA = 0.3f;

// MEASURING. Sunny can only see the battery's VOLTAGE, and guesses the
// percentage from it. Two things make the raw voltage a poor guide:
//
//  1. WiFi. Every transmit burst pulls the voltage down for a few
//     milliseconds. A reading that lands in a burst is lower than one that
//     doesn't, so the percentage used to wander up and down. Now a quick
//     reading is taken every BATT_SAMPLE_MS and the MEDIAN of the last
//     BATT_WINDOW is used — a burst only spoils a few of them.
//
//  2. The charger. On USB, the XIAO's charger chip pushes the battery pin
//     up towards 4.2 V, whatever is actually in the cell. So the voltage
//     says "full" within seconds of plugging in, and falls back to the
//     true value when unplugged. There is nothing to calculate a
//     percentage from while charging, so Sunny shows "charging" instead.
//
// The XIAO has no pin that says "USB is plugged in", so charging is
// spotted from the voltage itself:
//   - it climbs BATT_CHARGE_RISE_V above the lowest value seen on battery
//     (a battery on its own only ever goes down), or
//   - it is at or above BATT_ON_CHARGER_V (a cell under load can't be).
// and unplugging is spotted when it falls BATT_UNPLUG_DROP_V below the
// highest value seen while charging.
// Known limits: (a) switched on while already charging a low battery, it
// shows a too-high percentage at first — for ten minutes or more — until
// the voltage has climbed enough to be recognised (plugging in while Sunny
// is running is recognised within seconds); (b) when the charger has finished and
// switched itself off, it shows ~95-100 % rather than "charging".
// A spare pin wired to USB 5 V (through a divider) on a future board would
// replace all of this guessing.
const unsigned long BATT_SAMPLE_MS = 250;
const int   BATT_WINDOW        = 16;       // median over the last 16 readings (4 s)
const float BATT_CHARGE_RISE_V = 0.12f;
const float BATT_UNPLUG_DROP_V = 0.04f;
const float BATT_ON_CHARGER_V  = 4.17f;

float   batt_v = 0;            // smoothed battery voltage
bool    batt_seeded = false;
uint8_t batt_low_count = 0;

float   batt_win[BATT_WINDOW]; // recent quick readings
uint8_t batt_win_n = 0, batt_win_pos = 0;

bool    batt_charging = false; // on a charger (see above)
int     batt_pct = -1;         // the percentage shown; -1 = not known yet
float   batt_low_water  = 0;   // on battery: lowest voltage seen
float   batt_high_water = 0;   // charging: highest voltage seen

// ─────────────────────────────────────────
//  FORWARD DECLARATIONS
// ─────────────────────────────────────────
bool startRecording();
void stopRecording();
bool readVEML6075();
bool mountSD(bool thorough);
void selectStorage();
void serviceNetwork(unsigned long now);

// ─────────────────────────────────────────
//  RECORDING CONFIG  ← CSV on microSD, or internal flash as fallback
// ─────────────────────────────────────────
// At boot Sunny tries to mount the microSD card (FAT32, 32 GB or smaller).
// If that works, recordings live on the card. If there's no card they go
// to internal flash (LittleFS). Starting a recording re-tries the card, and
// so does opening the Status screen, so you can insert one after boot.
// See mountSD() for the diagnostics.
//
// EVERY RECORDING IS ITS OWN FILE, named after the moment it started:
//      /rec_2026-11-25_14-32-05.csv
// If the clock isn't set yet (no NTP, dashboard never opened) the name is
//      /rec_nosync_001.csv, _002, ...
//
// Dashboard endpoints:
//   /files                              → JSON list of recordings
//   /recording.csv?file=NAME            → download one
//   /recording.csv?file=NAME&clear=1    → delete one (not while it's recording; +pin=PIN if one is set)
//   /rec?action=start|stop|toggle       → start/stop from the web page
//   /rec_interval?ms=N                  → set the row interval (saved)

// Row interval. Allowed values, chosen from the dashboard drop-down.
// Why not faster than 200 ms: the AS7341 only delivers a new spectrum about
// every 170 ms at the current ATIME/gain, and the TSL2591 and VEML6075 update
// once a second — faster rows would just repeat the same numbers, and the
// file grows ~10 MB/hour at 50 ms.
const unsigned long REC_INTERVALS_MS[] = { 200, 500, 1000, 5000, 10000, 60000 };
const int NUM_REC_INTERVALS = sizeof(REC_INTERVALS_MS) / sizeof(REC_INTERVALS_MS[0]);
const unsigned long REC_INTERVAL_DEFAULT_MS = 1000;
unsigned long rec_interval_ms = REC_INTERVAL_DEFAULT_MS;   // loaded from flash at boot
Preferences prefs;

// Flash only (SD cards are big enough not to need this):
//  - older recordings are deleted, oldest first, once the flash is more
//    than FLASH_USED_LIMIT full;
//  - if the current recording alone grows past MAX_FILE_FRACTION of the
//    flash, its oldest 25% of rows are dropped (needs room for a temp copy).
const float   FLASH_USED_LIMIT  = 0.6f;
const float   MAX_FILE_FRACTION = 0.4f;
const float   ROTATION_KEEP_FRACTION = 0.75f; // flash only: keep newest 75% of rows
const uint32_t SD_SPI_HZ      = 4000000;      // 4 MHz: safe for jumper-free short traces

const char*   CSV_HEADER = "datetime,timestamp,F1_415nm,F2_445nm,F3_480nm,F4_515nm,F5_555nm,F6_590nm,F7_630nm,F8_680nm,Clear,NIR,TSL_Lux,TSL_IR,TSL_Full,TSL_Visible,VEML_UVA,VEML_UVB,VEML_UVI,VEML_UVA_raw,VEML_UVB_raw,VEML_comp1,VEML_comp2,elapsed_seconds";

bool sd_ok       = false;
unsigned long sdRecheckAt   = 0;             // when to look for a card again (0 = not asked)
unsigned long sdLastRecheck = 0;
const unsigned long SD_RECHECK_GAP_MS = 60000;
bool littlefs_ok = false;
fs::FS* recFS    = &LittleFS;
const char* recStorage = "none";       // "SD" | "flash" | "none"

char currentRecPath[48]  = "";          // e.g. "/rec_2026-11-25_14-32-05.csv"
bool recording_active    = false;
unsigned long lastRecord = 0;
unsigned long recordingStartMs = 0;
uint32_t recordingRowCount = 0;

// REC banner on the OLED (shown for 1.5 s after toggling)
unsigned long recBannerEnd = 0;
int recBannerState = 0;                // 0 = OFF, 1 = ON, 2 = ERROR
const unsigned long REC_BANNER_MS = 1500;

// "phone joined" banner (shown when a phone joins Sunny's WiFi; any button dismisses it)
unsigned long joinBannerEnd = 0;
const unsigned long JOIN_BANNER_MS = 6000;

// "joined WiFi" banner (shown when Sunny gets onto another network)
unsigned long wifiBannerEnd = 0;
char wifiBannerName[16] = "";
const unsigned long WIFI_BANNER_MS = 4000;
const unsigned long WIFI_PAGE_MS   = 3000;   // "also on WiFi" screen: name page / address page

// Two-press recording confirm on the device (left button)
bool recConfirmPending = false;
unsigned long recConfirmStarted = 0;
const unsigned long CONFIRM_TIMEOUT_MS = 5000;   // confirm screen cancels itself after this

// ─────────────────────────────────────────
//  SENSOR STATE FLAGS
// ─────────────────────────────────────────
bool as7341_ok  = false;
bool tsl2591_ok = false;
// veml_ok lives in the VEML6075 block below.

unsigned long lastSensorRetry = 0;
const unsigned long RETRY_INTERVAL = 10000;

// ─────────────────────────────────────────
//  GLOBAL DATA
// ─────────────────────────────────────────
uint16_t as7341_readings[10];
const char* labels[] = {"F1","F2","F3","F4","F5","F6","F7","F8","Clear","NIR"};

// Screen order (right button steps through them, then wraps to the first)
enum Screen : uint8_t {
  // — getting on —
  SCR_JOIN = 0,   // QR code that JOINS Sunny's WiFi — the first screen at boot
  SCR_NOQR,       // the same as text: "join Sunny-2", password
  // — what Sunny sees —
  SCR_AS7341,     // spectrum bars
  SCR_TSL2591,    // infrared
  SCR_VEML6075,   // UV
  // — about this Sunny —
  SCR_STATUS,     // battery, sensor icons, recording
  SCR_WIFI,       // "also on WiFi": the other network Sunny has joined, and its
                  // address. Skipped when Sunny knows no other network.
  NUM_DISPLAY_MODES
};
uint8_t displayMode = SCR_JOIN;
unsigned long lastDisplay = 0;

uint16_t tsl_ir      = 0;
uint16_t tsl_full    = 0;
uint16_t tsl_visible = 0;
float    tsl_lux     = 0;

// ═════════════════════════════════════════════════════════════════
//  VEML6075 — CONFIG, CALIBRATION AND STATE  (unchanged from V1)
// ═════════════════════════════════════════════════════════════════
//      UVA_calc = UVA_raw − a·comp1 − b·comp2
//      UVB_calc = UVB_raw − c·comp1 − d·comp2
// See the APPENDIX at the bottom of this file for the calibration procedure.
#define VEML_I2C_ADDR     0x10
#define VEML_REG_CONF     0x00
#define VEML_REG_UVA      0x07
#define VEML_REG_UVB      0x09
#define VEML_REG_UVCOMP1  0x0A
#define VEML_REG_UVCOMP2  0x0B
#define VEML_REG_ID       0x0C

float VEML_A = 2.22f;
float VEML_B = 1.33f;
float VEML_C = 2.95f;
float VEML_D = 1.74f;

const float VEML_UVA_RESP = 0.001461f;
const float VEML_UVB_RESP = 0.002591f;

// Dark baseline, in counts. Measured with the dashboard's CALIBRATE button
// (sensor covered) and SAVED in the ESP32's settings storage (NVS), so it
// survives power-off and normal firmware uploads. It is lost only if the
// whole flash is erased ("Erase All Flash Before Sketch Upload: Enabled",
// or changing the Partition Scheme) — then just calibrate again.
//
// These defaults are only used until the first calibration on this unit
// (they were measured on the V1 board, 2026-10-23).
float veml_uva_offset = -221.29f;
float veml_uvb_offset = -299.76f;
bool  veml_calibrated = false;        // true once a calibration has been saved
char  veml_cal_when[24] = "";         // "2026-11-25 14:32" or "" if clock wasn't set

const float VEML_NOISE_FLOOR = 15.0f;
const float VEML_EMA_ALPHA = 0.2f;
const unsigned long VEML_POLL_MS = 1000;

bool veml_ok = false;
float veml_uva_inst = 0;
float veml_uvb_inst = 0;
float veml_uva_signed = 0;
float veml_uvb_signed = 0;
float veml_uva = 0;
float veml_uvb = 0;
float veml_uvi = 0;
uint16_t veml_raw_uva = 0;
uint16_t veml_raw_uvb = 0;
uint16_t veml_comp1   = 0;
uint16_t veml_comp2   = 0;
unsigned long veml_lastPoll = 0;
bool veml_ema_seeded = false;

const uint8_t VEML_ZERO_SAMPLES = 8;
bool     veml_zero_requested   = false;
float    veml_prev_uva_offset  = 0;   // restored if a calibration is abandoned
float    veml_prev_uvb_offset  = 0;
uint8_t  veml_zero_samples_left = 0;
float    veml_zero_uva_accum   = 0;
float    veml_zero_uvb_accum   = 0;
// ═════════════════════════════════════════════════════════════════


// ─────────────────────────────────────────
//  BITMAP ART — 24x24 sun icon
// ─────────────────────────────────────────
// image2cpp "Horizontal", 1 bit per pixel, MSB first. U8g2's drawBitmap()
// uses the same byte order, so the array works unchanged:
//     u8g2.drawBitmap(x, y, 3 /*bytes per row*/, 24 /*rows*/, SUN_ICON_24);
const unsigned char SUN_ICON_24[] PROGMEM = {
  0x00, 0x10, 0x00, 0x00, 0x10, 0x00, 0x00, 0x10,
  0x00, 0x00, 0x10, 0x10, 0x18, 0x10, 0x30, 0x0C,
  0x00, 0x60, 0x06, 0x00, 0xC0, 0x03, 0x00, 0x80,
  0x00, 0x7E, 0x00, 0x00, 0xFF, 0x00, 0x00, 0xFF,
  0x00, 0x00, 0xFF, 0x3E, 0xF8, 0xFF, 0x3E, 0x00,
  0xFF, 0x00, 0x00, 0xFF, 0x00, 0x00, 0x7E, 0x00,
  0x01, 0x00, 0xC0, 0x03, 0x00, 0x60, 0x06, 0x08,
  0x30, 0x0C, 0x08, 0x18, 0x08, 0x08, 0x00, 0x00,
  0x08, 0x00, 0x00, 0x08, 0x00, 0x00, 0x00, 0x00,
};
#define SUN_ICON_W 24
#define SUN_ICON_H 24

// ─────────────────────────────────────────
//  POWER RAIL  (Q1 — sensors, OLED, microSD)
// ─────────────────────────────────────────
// Soft start, exactly as in the bring-up test: first let the chip's weak
// internal pull-down (~45 kΩ) fight R3 (100 kΩ) so Q1 turns on slowly and
// the module capacitors charge gently, THEN drive D0 firmly LOW.
// Switching straight to LOW caused brownout resets before C2 was fitted.
void powerRailOn() {
  pinMode(PIN_PWR_EN, INPUT_PULLDOWN);   // Q1 turns on slowly
  delay(50);                             // rail charges up
  pinMode(PIN_PWR_EN, OUTPUT);
  digitalWrite(PIN_PWR_EN, LOW);         // rail fully ON
  delay(100);                            // let the modules power up
  Serial.println("[PWR] sensor rail ON");
}

// Before switching the rail off, every pin that talks to the switched
// modules must become an input — otherwise the XIAO back-feeds power into
// them through I2C/SPI and the rail never really goes off.
void powerRailOff() {
  if (sd_ok) { SD.end(); sd_ok = false; }
  SPI.end();
  Wire.end();
  const int busPins[] = { PIN_SDA, PIN_SCL, PIN_SD_SCK, PIN_SD_MISO,
                          PIN_SD_MOSI, PIN_SD_CS };
  for (int p : busPins) pinMode(p, INPUT);
  pinMode(PIN_PWR_EN, OUTPUT);
  digitalWrite(PIN_PWR_EN, HIGH);        // Q1 off (R3 keeps it off in deep sleep)
  Serial.println("[PWR] sensor rail OFF");
}

// ─────────────────────────────────────────
//  BATTERY
// ─────────────────────────────────────────
float readBatteryVoltsNow() {
  uint32_t mv = 0;
  const int N = 16;
  for (int i = 0; i < N; i++) mv += analogReadMilliVolts(PIN_BATT);
  return ((float)mv / N) / 1000.0f * BATT_DIVIDER * BATT_CAL;
}

bool batteryPresent() { return batt_v >= BATT_PRESENT_MIN_V; }

// Rough LiPo state-of-charge from voltage. This is the raw conversion;
// what is SHOWN is batt_pct, worked out in updateBatteryState().
int batteryPercent(float v) {
  static const float V[] = { 3.40f, 3.50f, 3.60f, 3.70f, 3.80f, 3.90f, 4.00f, 4.10f, 4.20f };
  static const int   P[] = {   0,     5,    15,    32,    50,    65,    78,    90,   100  };
  if (v <= V[0]) return 0;
  if (v >= V[8]) return 100;
  for (int i = 1; i < 9; i++) {
    if (v < V[i]) {
      float t = (v - V[i-1]) / (V[i] - V[i-1]);
      return (int)(P[i-1] + t * (P[i] - P[i-1]) + 0.5f);
    }
  }
  return 100;
}

int batteryBars(float v) {
  if (v >= BATT_3BAR_V) return 3;
  if (v >= BATT_2BAR_V) return 2;
  if (v >= BATT_1BAR_V) return 1;
  return 0;
}

// Median of the recent quick readings: the middle one after sorting, so a
// few readings taken during a WiFi burst don't count.
float batteryMedian() {
  if (batt_win_n == 0) return readBatteryVoltsNow();
  float s[BATT_WINDOW];
  for (int i = 0; i < batt_win_n; i++) s[i] = batt_win[i];
  for (int i = 1; i < batt_win_n; i++) {            // insertion sort, 16 values
    float x = s[i];
    int j = i - 1;
    while (j >= 0 && s[j] > x) { s[j + 1] = s[j]; j--; }
    s[j + 1] = x;
  }
  return (batt_win_n % 2) ? s[batt_win_n / 2]
                          : (s[batt_win_n / 2 - 1] + s[batt_win_n / 2]) / 2.0f;
}

// Works out "on battery" or "charging", and the percentage to show.
// Called once per BATT_POLL_MS, after batt_v has been updated. medianNow is
// the newest median reading: when the state flips, the voltage has just
// jumped, so the smoothed value is set straight to it instead of being
// left to catch up.
void updateBatteryState(float medianNow) {
  if (!batteryPresent()) {
    batt_charging = false;
    batt_pct = -1;
    return;
  }
  int target = batteryPercent(batt_v);

  if (batt_pct < 0) {                        // first reading
    batt_low_water = batt_high_water = batt_v;
    batt_charging = (batt_v >= BATT_ON_CHARGER_V);
    batt_pct = target;
    return;
  }

  if (!batt_charging) {
    if (batt_v < batt_low_water) batt_low_water = batt_v;
    if (batt_v >= BATT_ON_CHARGER_V || batt_v - batt_low_water >= BATT_CHARGE_RISE_V) {
      batt_charging = true;                  // plugged in
      if (medianNow > batt_v) batt_v = medianNow;
      batt_high_water = batt_v;
      Serial.printf("[BATT] charging (%.2f V)\n", batt_v);
    } else if (target < batt_pct) {
      // Count down: 1 % at a time, faster only if far off (e.g. just unplugged)
      int gap = batt_pct - target;
      batt_pct -= (gap > 8) ? gap / 4 : 1;
    }
    // Rises are ignored: on battery they are the load easing off, not the
    // battery filling up. (A real fill-up is caught as "charging" above.)
  } else {
    if (batt_v > batt_high_water) batt_high_water = batt_v;
    if (batt_v < BATT_ON_CHARGER_V && batt_high_water - batt_v >= BATT_UNPLUG_DROP_V) {
      batt_charging = false;                 // unplugged (or the charger has finished)
      if (medianNow < batt_v) batt_v = medianNow;
      batt_low_water = batt_v;
      batt_pct = batteryPercent(batt_v);
      Serial.printf("[BATT] on battery (%.2f V, ~%d%%)\n", batt_v, batt_pct);
    }
  }
}

// ─────────────────────────────────────────
//  OLED HELPERS
// ─────────────────────────────────────────
void drawCentered(const char* s, int baseline) {
  int x = (OLED_W - (int)u8g2.getStrWidth(s)) / 2;
  if (x < 0) x = 0;
  u8g2.drawStr(x, baseline, s);
}

void drawAt(int x, int baseline, const char* s) {
  u8g2.drawStr(x, baseline, s);
}

// A network name cut to fit one line of the screen (12 characters):
// "Vers en Fris Atelier 2.4G" → "Vers en Fr.."
void fitName(char* out, size_t len, const String& name) {
  if (name.length() <= 12) snprintf(out, len, "%s", name.c_str());
  else                     snprintf(out, len, "%.10s..", name.c_str());
}

// A 3x5 arrow head, pointing right (›) or left (‹). (x, y) = top-left.
void drawChevron(int x, int y, bool right) {
  for (int i = 0; i < 5; i++) {
    int dx = (i < 3) ? i : 4 - i;                 // 0 1 2 1 0
    u8g2.drawPixel(right ? x + dx : x + 2 - dx, y + i);
  }
}

// BUTTON BAR — the bottom row of the screen. It names what each button does
// RIGHT NOW, directly above that button, so nobody has to remember anything:
//
//   browsing:        ● rec               next ›
//   while recording: ■ stop              next ›     (■ blinks)
//   a question:      ‹ no                 yes ›
//
// The rule behind it: the RIGHT button always goes on or agrees, the LEFT
// button is "the other thing" — the action on offer, or "no".
// Words are kept to 4 letters (tiny font, 4 px a letter). Drawn in the
// current colour, so it also works in black on the white QR screen.
void drawButtonBar(unsigned long now, const char* left, uint8_t leftIcon,
                   const char* right) {
  u8g2.setFont(FONT_TINY);
  int tx = 0;
  switch (leftIcon) {
    case BAR_DOT:
      u8g2.drawDisc(2, 28, 2);
      tx = 7;
      break;
    case BAR_SQUARE:
      if (((now / 600) % 2) == 0) u8g2.drawBox(0, 26, 5, 5);
      tx = 7;
      break;
    case BAR_LEFT:
      drawChevron(0, 26, false);
      tx = 5;
      break;
    default:
      break;
  }
  if (left[0])  u8g2.drawStr(tx, BAR_BASELINE, left);
  if (right[0]) {
    u8g2.drawStr(60 - (int)u8g2.getStrWidth(right), BAR_BASELINE, right);
    drawChevron(61, 26, true);
  }
  u8g2.setFont(FONT_SMALL);
}

// ─────────────────────────────────────────
//  BOOT SPLASH + SUN BURST ANIMATION
// ─────────────────────────────────────────
void drawBootSplash(const char* statusLine) {
  u8g2.clearBuffer();
  u8g2.setFont(FONT_SMALL);
  drawCentered("sunny the",    9);
  drawCentered("light reader", 18);
  if (statusLine[0] != '\0') drawCentered(statusLine, 29);
  u8g2.sendBuffer();
}

void drawSunFrame(int coreR, float rayInner, float rayOuter, float rot) {
  const int cx = OLED_W / 2;
  const int cy = OLED_H / 2;
  u8g2.drawDisc(cx, cy, coreR);
  const int NUM_RAYS = 8;
  for (int i = 0; i < NUM_RAYS; i++) {
    float a  = rot + i * (TWO_PI / NUM_RAYS);
    float ca = cos(a), sa = sin(a);
    u8g2.drawLine((int)(cx + ca * rayInner), (int)(cy + sa * rayInner),
                  (int)(cx + ca * rayOuter), (int)(cy + sa * rayOuter));
  }
}

// Same three phases as V1, scaled for the 64x32 screen.
void playSunBurst() {
  const int   CORE_R  = 4;
  const float RAY_GAP = 2;
  const float RAY_MAX = 9;      // 4+2+9 = 15 px radius, just inside the 32 px height

  for (int r = 1; r <= CORE_R; r++) {
    u8g2.clearBuffer();
    u8g2.drawDisc(OLED_W / 2, OLED_H / 2, r);
    u8g2.sendBuffer();
    delay(45);
  }

  const int FRAMES = 14;
  for (int f = 1; f <= FRAMES; f++) {
    float t = (float)f / FRAMES;
    float eased = 1.0f - (1.0f - t) * (1.0f - t);
    u8g2.clearBuffer();
    drawSunFrame(CORE_R, CORE_R + RAY_GAP, CORE_R + RAY_GAP + eased * RAY_MAX, 0);
    u8g2.sendBuffer();
    delay(30);
  }

  for (int p = 0; p < 2; p++) {
    for (int f = 0; f < 16; f++) {
      float wobble = sin(f * (TWO_PI / 16)) * 1.5f;
      u8g2.clearBuffer();
      drawSunFrame(CORE_R, CORE_R + RAY_GAP, CORE_R + RAY_GAP + RAY_MAX + wobble, 0);
      u8g2.sendBuffer();
      delay(35);
    }
  }
}

// ─────────────────────────────────────────
//  SENSOR INIT FUNCTIONS
// ─────────────────────────────────────────
void tryInitAS7341() {
  if (as7341_ok) return;
  if (as7341.begin(0x39, &Wire)) {
    as7341.setGain(AS7341_GAIN_16X);
    as7341.setATIME(29);
    as7341.enableLED(false);        // keep the white LED off: it would light the other wells
    as7341.enableSpectralMeasurement(true);
    as7341_ok = true;
    Serial.println("[AS7341]   OK");
  } else {
    Serial.println("[AS7341]   NOT FOUND — will retry");
  }
}

void tryInitTSL2591() {
  if (tsl2591_ok) return;
  if (tsl.begin(&Wire)) {
    tsl.setGain(TSL2591_GAIN_MED);
    tsl.setTiming(TSL2591_INTEGRATIONTIME_100MS);
    tsl2591_ok = true;
    Serial.println("[TSL2591]  OK");
  } else {
    Serial.println("[TSL2591]  NOT FOUND — will retry");
  }
}

void tryInitVEML6075() {
  if (veml_ok) return;
  if (veml.begin(VEML6075_800MS, /*highDynamic=*/false,
                                 /*forcedReads=*/false, &Wire)) {
    veml_ok = true;
    veml_ema_seeded = false;
    veml_lastPoll = millis();
    Serial.println("[VEML6075] OK — 800ms integration, continuous mode");
    Serial.printf("[VEML6075] coeffs a=%.2f b=%.2f c=%.2f d=%.2f\n",
                  VEML_A, VEML_B, VEML_C, VEML_D);
    Serial.printf("[VEML6075] dark offsets uva=%.1f uvb=%.1f\n",
                  veml_uva_offset, veml_uvb_offset);
  } else {
    Serial.println("[VEML6075] NOT FOUND — will retry");
  }
}

// ─────────────────────────────────────────
//  VEML6075 — LOW-LEVEL REGISTER READ + COMPENSATE  (unchanged from V1)
// ─────────────────────────────────────────
uint16_t vemlRead16(uint8_t reg) {
  Wire.beginTransmission(VEML_I2C_ADDR);
  Wire.write(reg);
  if (Wire.endTransmission(false) != 0) return 0xFFFF;
  if (Wire.requestFrom(VEML_I2C_ADDR, 2) != 2) return 0xFFFF;
  uint16_t lo = Wire.read();
  uint16_t hi = Wire.read();
  return (uint16_t)((hi << 8) | lo);
}

bool readVEML6075() {
  uint16_t a  = vemlRead16(VEML_REG_UVA);
  uint16_t b  = vemlRead16(VEML_REG_UVB);
  uint16_t c1 = vemlRead16(VEML_REG_UVCOMP1);
  uint16_t c2 = vemlRead16(VEML_REG_UVCOMP2);

  if (a == 0xFFFF && b == 0xFFFF && c1 == 0xFFFF && c2 == 0xFFFF) {
    return false;
  }

  veml_raw_uva = a;
  veml_raw_uvb = b;
  veml_comp1   = c1;
  veml_comp2   = c2;

  float uva_calc = (float)a - (VEML_A * (float)c1) - (VEML_B * (float)c2);
  float uvb_calc = (float)b - (VEML_C * (float)c1) - (VEML_D * (float)c2);

  uva_calc -= veml_uva_offset;
  uvb_calc -= veml_uvb_offset;

  veml_uva_inst = uva_calc;
  veml_uvb_inst = uvb_calc;

  if (!veml_ema_seeded) {
    veml_uva_signed = uva_calc;
    veml_uvb_signed = uvb_calc;
    veml_ema_seeded = true;
  } else {
    veml_uva_signed += VEML_EMA_ALPHA * (uva_calc - veml_uva_signed);
    veml_uvb_signed += VEML_EMA_ALPHA * (uvb_calc - veml_uvb_signed);
  }

  veml_uva = (veml_uva_signed < VEML_NOISE_FLOOR) ? 0.0f : veml_uva_signed;
  veml_uvb = (veml_uvb_signed < VEML_NOISE_FLOOR) ? 0.0f : veml_uvb_signed;

  veml_uvi = ((veml_uva * VEML_UVA_RESP) + (veml_uvb * VEML_UVB_RESP)) / 2.0f;
  if (veml_uvi < 0) veml_uvi = 0;

  return true;
}

// ─────────────────────────────────────────
//  I2C SCANNER
// ─────────────────────────────────────────
void scanBus() {
  Serial.println("Scanning I2C bus (GPIO6/7)...");
  int found = 0;
  for (byte addr = 1; addr < 127; addr++) {
    Wire.beginTransmission(addr);
    if (Wire.endTransmission() == 0) {
      Serial.printf("  Found: 0x%02X", addr);
      if (addr == 0x3C) Serial.print(" (OLED)");
      if (addr == 0x39) Serial.print(" (AS7341)");
      if (addr == 0x29) Serial.print(" (TSL2591)");
      if (addr == 0x10) Serial.print(" (VEML6075)");
      Serial.println();
      found++;
    }
  }
  Serial.printf("  Scan done: %d device(s). Expected 4: 0x10, 0x29, 0x39, 0x3C\n", found);
}

// ─────────────────────────────────────────
//  STORAGE — microSD first, internal flash as fallback
// ─────────────────────────────────────────
// thorough = true (the "sd" Serial command): if the card doesn't answer at
// full speed, try again slower, and explain the result.
// thorough = false (at boot, when a recording starts, or shortly after the
// Status screen opens): one try. Without a card a try takes about 1.5 s —
// that is the card library waiting for an answer — and Sunny does nothing
// else meanwhile, which is why there is only one.
//
// DIAGNOSTICS — in the Serial Monitor (115200 baud):
//   - every attempt prints a "[SD]" line: speed tried, result, time taken;
//   - type  sd  and press Enter to test the card reader again at any time
//     (e.g. after pushing a card in), without restarting Sunny;
//   - for the card library's own error messages, set Tools → Core Debug
//     Level → "Warn" and upload again. Then a failed attempt also prints
//     lines such as "f_mount failed: (13) There is no valid FAT volume"
//     (card answers but isn't FAT32) or "GO_IDLE_STATE failed" / "Select
//     Failed" (no answer at all: no card, not pushed in fully, or wiring).
const char* sdTypeName(uint8_t t) {
  switch (t) {
    case CARD_MMC:  return "MMC";
    case CARD_SD:   return "SD (2 GB or less)";
    case CARD_SDHC: return "SDHC/SDXC";
    default:        return "unknown type";
  }
}

bool mountSD(bool thorough) {
  if (sd_ok) return true;
  const uint32_t speeds[] = { SD_SPI_HZ, 1000000, 400000 };
  const int tries = thorough ? 3 : 1;

  SPI.begin(PIN_SD_SCK, PIN_SD_MISO, PIN_SD_MOSI, PIN_SD_CS);
  for (int i = 0; i < tries; i++) {
    SD.end();                                 // harmless if never mounted
    unsigned long t0 = millis();
    bool began = SD.begin(PIN_SD_CS, SPI, speeds[i]);
    uint8_t type = began ? SD.cardType() : CARD_NONE;
    bool ok = began && type != CARD_NONE;
    Serial.printf("[SD] try at %lu kHz: %s (%lu ms)\n",
                  (unsigned long)(speeds[i] / 1000),
                  ok ? "card found" : began ? "reader answered, but no card type" : "no usable card",
                  millis() - t0);
    if (ok) {
      sd_ok = true;
      // Only the card's SIZE is asked for. Asking how much is USED (with
      // SD.usedBytes()) can make the card library read the card's whole
      // allocation table to count free space — on a 32 GB card that held
      // the boot up for a long time. Nothing in Sunny needs that number.
      Serial.printf("[SD] OK — %s, %llu MB\n", sdTypeName(type),
                    SD.cardSize() / (1024ULL * 1024ULL));
      if (i > 0) {
        Serial.println("[SD] NOTE: it only worked at reduced speed. Check that the card is pushed in fully and the contacts are clean.");
      }
      return true;
    }
  }
  SD.end();
  Serial.println("[SD] no usable card — recordings go to internal flash");
  if (thorough) {
    Serial.printf("[SD] reader pins: CS=GPIO%d SCK=GPIO%d MISO=GPIO%d MOSI=GPIO%d (on the switched sensor rail)\n",
                  PIN_SD_CS, PIN_SD_SCK, PIN_SD_MISO, PIN_SD_MOSI);
    Serial.println("[SD] check: card pushed in fully? formatted FAT32 (not exFAT — cards over 32 GB usually are exFAT)?");
    Serial.println("[SD] to see WHY it failed: Tools > Core Debug Level > Warn, upload again.");
  }
  return false;
}

void selectStorage() {
  if (sd_ok)            { recFS = &SD;       recStorage = "SD"; }
  else if (littlefs_ok) { recFS = &LittleFS; recStorage = "flash"; }
  else                  { recFS = &LittleFS; recStorage = "none"; }
}

// ─────────────────────────────────────────
//  BIG IP ADDRESS  (WiFi screen)
// ─────────────────────────────────────────
// Uses the biggest font (7x14 bold). An address that fits on one line is
// drawn on one line; a longer one is split after its second dot:
//      192.168.
//       178.118
// Each half is at most 8 characters (56 px), so every IPv4 address fits.
void drawBigIp(const char* ip) {
  u8g2.setFont(FONT_BIG);
  if ((int)u8g2.getStrWidth(ip) <= OLED_W) {
    drawCentered(ip, 17);
  } else {
    char first[12] = "", second[12] = "";
    const char* dot = strchr(ip, '.');
    if (dot) dot = strchr(dot + 1, '.');
    if (dot) {
      size_t n = (size_t)(dot - ip) + 1;              // keep the dot on line 1
      if (n >= sizeof(first)) n = sizeof(first) - 1;
      memcpy(first, ip, n); first[n] = '\0';
      strncpy(second, dot + 1, sizeof(second) - 1);
    } else {
      strncpy(first, ip, sizeof(first) - 1);
    }
    drawCentered(first, 11);
    drawCentered(second, 23);
  }
  u8g2.setFont(FONT_SMALL);
}

// ─────────────────────────────────────────
//  SENSOR ICONS  (Status screen) — replace the old "A+ T+ V+"
// ─────────────────────────────────────────
// Each sensor gets a 7x7 picture plus "ok" or "off". An offline sensor's
// picture is also crossed out.
//   AS7341   — little bar chart (the colour spectrum)
//   TSL2591  — sun (brightness / lux)
//   VEML6075 — the letters "UV"
void drawIconSpectrum(int x, int y) {
  const int h[4] = { 3, 6, 4, 7 };
  for (int i = 0; i < 4; i++) u8g2.drawVLine(x + i * 2, y + 7 - h[i], h[i]);
}

void drawIconSun(int x, int y) {
  int cx = x + 3, cy = y + 3;
  u8g2.drawDisc(cx, cy, 1);
  u8g2.drawPixel(cx, y);     u8g2.drawPixel(cx, y + 6);
  u8g2.drawPixel(x, cy);     u8g2.drawPixel(x + 6, cy);
  u8g2.drawPixel(x + 1, y + 1); u8g2.drawPixel(x + 5, y + 1);
  u8g2.drawPixel(x + 1, y + 5); u8g2.drawPixel(x + 5, y + 5);
}

void drawIconUV(int x, int y) {
  u8g2.setFont(FONT_TINY);
  u8g2.drawStr(x, y + 6, "UV");
}

// One icon + state. Returns nothing; each group is 21 px wide.
void drawSensorIcon(int x, int y, uint8_t which, bool ok) {
  switch (which) {
    case 0: drawIconSpectrum(x, y); break;
    case 1: drawIconSun(x, y);      break;
    default: drawIconUV(x, y);      break;
  }
  if (!ok) {                                   // cross it out
    u8g2.drawLine(x - 1, y - 1, x + 7, y + 7);
    u8g2.drawLine(x - 1, y + 7, x + 7, y - 1);
  }
  u8g2.setFont(FONT_TINY);
  u8g2.drawStr(x + 9, y + 6, ok ? "ok" : "off");
  u8g2.setFont(FONT_SMALL);
}

// ─────────────────────────────────────────
//  QR CODE SCREENS
// ─────────────────────────────────────────
// One QR code, on the first screen:
//
//   JOIN — "WIFI:T:WPA;S:Sunny-2;P:sunnythelight;;". A phone camera reads
//   this as "join this WiFi network": one tap, nothing to type. The
//   welcome page then pops up on the phone by itself.
//
// (drawQrScreen() takes any text, so another code — e.g. a link — can be
// added as its own screen later.)
//
// The whole screen is lit (white) and the QR is drawn as dark modules, like
// a printed code; the white around it is the quiet zone.
//
// QR readers need every module the same size, so the code can't be stretched
// to exactly 32 px (21 modules → 32 px gives a mix of 1- and 2-px modules,
// which no reader decoded in testing). Instead the QR size is picked so that
// one module = one pixel fills the height:
//   QR_VERSION 3 → 29x29 px, 1 px margin   (fills the screen — default)
//   QR_VERSION 2 → 25x25 px, 3 px margin   (too small for the JOIN code)
// Version 3 holds up to 42 characters of mixed text with medium error
// correction and up to 53 with low. The JOIN text above is 38, so it gets
// medium. A longer name or password drops it to low; past 53 it won't fit
// and the screen says "QR failed" (the "No QR?" screen still works).
//
// Tips for scanning: hold the phone as close as it can still focus (macro
// mode helps), keep it steady, and turn the phone's flash/torch off.
const int QR_VERSION = 3;
uint8_t qr_code[qrcodegen_BUFFER_LEN_FOR_VERSION(QR_VERSION)];
uint8_t qr_temp[qrcodegen_BUFFER_LEN_FOR_VERSION(QR_VERSION)];
char    qr_text[64] = "";              // what the current code encodes
bool    qr_valid = false;

// Re-encode only when the text changes.
void updateQrIfNeeded(const char* text) {
  if (strcmp(text, qr_text) == 0 && qr_text[0] != '\0') return;
  strncpy(qr_text, text, sizeof(qr_text) - 1);
  qr_text[sizeof(qr_text) - 1] = '\0';
  qr_valid = qrcodegen_encodeText(qr_text, qr_temp, qr_code,
                                  qrcodegen_Ecc_LOW, QR_VERSION, QR_VERSION,
                                  qrcodegen_Mask_AUTO, /*boostEcl=*/true);
  Serial.printf("[QR] \"%s\" → %s, %d modules\n", qr_text,
                qr_valid ? "OK" : "FAILED",
                qr_valid ? qrcodegen_getSize(qr_code) : 0);
}

// The WiFi QR format gives \ ; , : " a special meaning, so they need a
// backslash in front when they appear in a name or password.
void appendWifiQrField(char* out, size_t len, const char* s) {
  size_t n = strlen(out);
  for (; *s && n + 2 < len; s++) {
    if (strchr("\\;,:\"", *s)) out[n++] = '\\';
    out[n++] = *s;
  }
  out[n] = '\0';
}

void buildJoinQrText(char* out, size_t len) {
  snprintf(out, len, "WIFI:T:WPA;S:");
  appendWifiQrField(out, len, ap_ssid_full);
  strncat(out, ";P:", len - strlen(out) - 1);
  appendWifiQrField(out, len, AP_PASSWORD);
  strncat(out, ";;", len - strlen(out) - 1);
}

// QR on the left; on the right three short lines (7 characters max) and,
// at the bottom, the right button's word.
void drawQrScreen(unsigned long now, const char* text,
                  const char* l1, const char* l2, const char* l3) {
  updateQrIfNeeded(text);

  // White screen
  u8g2.setDrawColor(1);
  u8g2.drawBox(0, 0, OLED_W, OLED_H);

  // Everything else on this screen is drawn in black
  u8g2.setDrawColor(0);

  if (!qr_valid) {
    u8g2.setFont(FONT_SMALL);
    drawCentered("QR failed", LINE3);
    u8g2.setDrawColor(1);
    return;
  }

  int size   = qrcodegen_getSize(qr_code);   // 29 for version 3
  int margin = (OLED_H - size) / 2;          // 1 px for version 3
  for (int y = 0; y < size; y++) {
    for (int x = 0; x < size; x++) {
      if (qrcodegen_getModule(qr_code, x, y)) u8g2.drawPixel(margin + x, margin + y);
    }
  }

  // Right-hand side, in black on white: what to do, and the right button.
  // (No "rec" / "stop" here, and no recording blink: the QR code takes the
  // full height. The left button still works on this screen.)
  u8g2.setFont(FONT_TINY);
  int tx = size + 2 * margin + 3;
  drawAt(tx, 6,  l1);
  drawAt(tx, 12, l2);
  drawAt(tx, 18, l3);
  drawButtonBar(now, "", BAR_NONE, "next");

  u8g2.setDrawColor(1);
}

// ═════════════════════════════════════════════════════════════════
//  NETWORK — Sunny's WiFi, saved networks, joining in the background
// ═════════════════════════════════════════════════════════════════
//
// The ESP32 has ONE radio. Sunny's WiFi and the home/venue WiFi share it,
// which has two visible effects:
//   - looking for networks (a scan) interrupts phones on Sunny's WiFi for
//     about two seconds;
//   - when Sunny joins another WiFi, Sunny's own network moves to that
//     router's channel. Phones on Sunny's WiFi follow, but may drop off
//     for a few seconds first.
// So nothing here ever blocks: scans and joins are started, and
// serviceNetwork() — called from loop() — checks on them.

// ── Saved networks (settings storage) ──
void loadSavedNets() {
  savedNets.clear();
  int n = prefs.getInt("wn", 0);
  for (int i = 0; i < n && i < MAX_SAVED_WIFI; i++) {
    char ks[8], kp[8];
    snprintf(ks, sizeof(ks), "w%ds", i);
    snprintf(kp, sizeof(kp), "w%dp", i);
    String s = prefs.getString(ks, "");
    if (s.length()) savedNets.push_back({ s, prefs.getString(kp, "") });
  }
  Serial.printf("[WiFi] %d saved network(s), %d built in\n",
                (int)savedNets.size(), NUM_WIFI_NETWORKS);
}

void storeSavedNets() {
  prefs.putInt("wn", (int)savedNets.size());
  for (size_t i = 0; i < savedNets.size(); i++) {
    char ks[8], kp[8];
    snprintf(ks, sizeof(ks), "w%ds", (int)i);
    snprintf(kp, sizeof(kp), "w%dp", (int)i);
    prefs.putString(ks, savedNets[i].ssid);
    prefs.putString(kp, savedNets[i].pass);
  }
}

int candidateCount() { return (int)savedNets.size() + NUM_WIFI_NETWORKS; }

bool isSavedNet(const String& ssid) {
  for (size_t i = 0; i < savedNets.size(); i++) if (savedNets[i].ssid == ssid) return true;
  return false;
}

bool isBuiltinNet(const String& ssid) {
  for (int i = 0; i < NUM_WIFI_NETWORKS; i++) if (ssid == WIFI_NETWORKS[i].ssid) return true;
  return false;
}

// Password for a network Sunny knows. Saved ones win over built-in ones.
bool findCred(const String& ssid, String& pass) {
  for (size_t i = 0; i < savedNets.size(); i++) {
    if (savedNets[i].ssid == ssid) { pass = savedNets[i].pass; return true; }
  }
  for (int i = 0; i < NUM_WIFI_NETWORKS; i++) {
    if (ssid == WIFI_NETWORKS[i].ssid) { pass = WIFI_NETWORKS[i].pass; return true; }
  }
  return false;
}

void saveNet(const String& ssid, const String& pass) {
  for (size_t i = 0; i < savedNets.size(); i++) {
    if (savedNets[i].ssid == ssid) { savedNets[i].pass = pass; storeSavedNets(); return; }
  }
  if ((int)savedNets.size() >= MAX_SAVED_WIFI) return;
  savedNets.push_back({ ssid, pass });
  storeSavedNets();
}

// ── Sunny's WiFi ──
void startAP() {
  // "sunny-2" → "Sunny-2"
  strncpy(ap_ssid_full, DEVICE_ID, sizeof(ap_ssid_full) - 1);
  ap_ssid_full[sizeof(ap_ssid_full) - 1] = '\0';
  ap_ssid_full[0] = (char)toupper((unsigned char)ap_ssid_full[0]);

  IPAddress local_ip(192, 168, 4, 1);
  IPAddress gateway (192, 168, 4, 1);
  IPAddress subnet  (255, 255, 255, 0);
  WiFi.softAPConfig(local_ip, gateway, subnet);
  bool ok = WiFi.softAP(ap_ssid_full, AP_PASSWORD, AP_CHANNEL,
                        /*hidden=*/0, /*max_connection=*/AP_MAX_CLIENTS);

  wifi_config_t conf;
  if (esp_wifi_get_config(WIFI_IF_AP, &conf) == ESP_OK) {
    conf.ap.beacon_interval = AP_BEACON_INTERVAL_MS;
    esp_wifi_set_config(WIFI_IF_AP, &conf);
  }

  ap_ip = WiFi.softAPIP();

  // Captive portal: answer EVERY name lookup on Sunny's WiFi with Sunny's
  // own address. The phone's "is there internet?" check then lands on
  // Sunny, which sends it to the welcome page (see captiveRedirect()).
  dnsServer.setErrorReplyCode(DNSReplyCode::NoError);
  dnsServer.start(53, "*", ap_ip);

  if (ok) {
    Serial.printf("[Sunny's WiFi] started: name=%s password=%s ip=%s\n",
                  ap_ssid_full, AP_PASSWORD, ap_ip.toString().c_str());
  } else {
    Serial.println("[Sunny's WiFi] FAILED to start");
  }
}

// ── Looking for networks ──
// forJoin = true: join the strongest known network when the scan is done.
// forJoin = false: only refresh the list for the Settings page.
bool startScan(bool forJoin) {
  if (netState == NET_CONNECTING) return false;
  if (netState == NET_SCANNING) {
    if (forJoin) netJoinAfterScan = true;
    return true;
  }
  WiFi.scanDelete();
  int r = WiFi.scanNetworks(/*async=*/true, /*show_hidden=*/false, /*passive=*/false,
                            WIFI_SCAN_MS_PER_CHANNEL);
  if (r == WIFI_SCAN_FAILED) {
    Serial.println("[WiFi] could not start a scan");
    return false;
  }
  netState = NET_SCANNING;
  netStateSince = millis();
  netJoinAfterScan = forJoin;
  return true;
}

void beginJoin(const String& ssid, const String& pass) {
  if (WiFi.status() == WL_CONNECTED) {       // leaving another network first
    WiFi.disconnect(false, false);
    delay(100);
  }
  joinSsid = ssid;
  joinPass = pass;
  staLastReason = 0;
  if (pass.length()) WiFi.begin(ssid.c_str(), pass.c_str());
  else               WiFi.begin(ssid.c_str());
  netState = NET_CONNECTING;
  netStateSince = millis();
  lastDisplay = 0;
}

// Tries the strongest network from the last scan that Sunny knows and
// hasn't tried yet in this round.
void joinNextCandidate() {
  for (size_t i = 0; i < scanCache.size(); i++) {
    const String& ssid = scanCache[i].ssid;
    bool tried = false;
    for (size_t t = 0; t < joinTried.size(); t++) if (joinTried[t] == ssid) tried = true;
    String pass;
    if (tried || !findCred(ssid, pass)) continue;
    if (scanCache[i].rssi < WIFI_MIN_JOIN_RSSI) {
      Serial.printf("[WiFi] %s is known but too weak to join (%d dBm, limit %d)\n",
                    ssid.c_str(), (int)scanCache[i].rssi, WIFI_MIN_JOIN_RSSI);
      continue;
    }
    joinTried.push_back(ssid);
    Serial.printf("[WiFi] joining %s (%d dBm)\n", ssid.c_str(), (int)scanCache[i].rssi);
    beginJoin(ssid, pass);
    return;
  }
  joinTried.clear();
  // Nothing to join this time: wait twice as long before looking again.
  joinRetryMs = min(joinRetryMs * 2, WIFI_RETRY_MAX_MS);
  nextJoinAt = millis() + max(joinRetryMs, apStations > 0 ? WIFI_RETRY_BUSY_MS : 0UL);
  Serial.printf("[WiFi] no known network in range (or none could be joined) — next look in %lu s\n",
                (nextJoinAt - millis()) / 1000);
}

void onStaConnected() {
  Serial.printf("[WiFi] joined %s — %s  (also http://%s.local)\n",
                WiFi.SSID().c_str(), WiFi.localIP().toString().c_str(), DEVICE_ID);
  joinTried.clear();
  joinRetryMs = WIFI_RETRY_INTERVAL_MS;
  staWasConnected = true;
  fitName(wifiBannerName, sizeof(wifiBannerName), WiFi.SSID());   // "joined WiFi" on the screen
  wifiBannerEnd = millis() + WIFI_BANNER_MS;
  // NTP runs in the background; onNtpSync() fires when the clock is set.
  configTzTime(TZ_POSIX, NTP_SERVER, NTP_SERVER_2);
  if (addPending) {                          // came from Settings → it works, so keep it
    addPending = false;
    saveNet(joinSsid, joinPass);
    addResult = ADD_OK;
    addMsg = "";
  }
  lastDisplay = 0;
}

// Runs in another task; only stores the reason for serviceNetwork().
void onStaDisconnected(WiFiEvent_t event, WiFiEventInfo_t info) {
  staLastReason = info.wifi_sta_disconnected.reason;
}

// A phone has just been given an address on Sunny's WiFi: it starts as
// "not yet welcomed", whoever had that address before. (Other task: only
// clears a flag.)
void onApIpAssigned(WiFiEvent_t event, WiFiEventInfo_t info) {
  captiveReleased[(uint8_t)(info.wifi_ap_staipassigned.ip.addr >> 24)] = false;
}

// Called from loop(): moves scans and joins along without ever waiting.
void serviceNetwork(unsigned long now) {
  // A network was just added in Settings: try it now.
  if (addQueued && netState != NET_SCANNING) {
    addQueued = false;
    addPending = true;
    joinRetryMs = WIFI_RETRY_INTERVAL_MS;
    Serial.printf("[WiFi] trying new network %s (from Settings)\n", addSsid.c_str());
    beginJoin(addSsid, addPass);
    return;
  }

  switch (netState) {

    case NET_SCANNING: {
      int n = WiFi.scanComplete();
      if (n == WIFI_SCAN_RUNNING) {
        if (now - netStateSince > 15000) {   // should take ~2 s
          WiFi.scanDelete();
          netState = NET_IDLE;
        }
        break;
      }
      scanCache.clear();
      for (int i = 0; i < n; i++) {
        String ssid = WiFi.SSID(i);
        if (!ssid.length()) continue;        // hidden network
        int32_t rssi = WiFi.RSSI(i);
        bool lock = (WiFi.encryptionType(i) != WIFI_AUTH_OPEN);
        bool seen = false;                   // several access points, one name: keep the strongest
        for (size_t k = 0; k < scanCache.size(); k++) {
          if (scanCache[k].ssid == ssid) {
            if (rssi > scanCache[k].rssi) scanCache[k].rssi = rssi;
            seen = true;
          }
        }
        if (!seen) scanCache.push_back({ ssid, rssi, lock });
      }
      std::sort(scanCache.begin(), scanCache.end(),
                [](const ScanNet& a, const ScanNet& b) { return a.rssi > b.rssi; });
      WiFi.scanDelete();
      Serial.printf("[WiFi] scan: %d network(s)\n", (int)scanCache.size());
      for (size_t i = 0; i < scanCache.size(); i++) {
        Serial.printf("  %-24s %4d dBm\n", scanCache[i].ssid.c_str(), (int)scanCache[i].rssi);
      }
      netState = NET_IDLE;
      lastDisplay = 0;
      if (netJoinAfterScan) {
        netJoinAfterScan = false;
        if (WiFi.status() != WL_CONNECTED) joinNextCandidate();
      }
      break;
    }

    case NET_CONNECTING: {
      unsigned long waited = now - netStateSince;
      // The 1 s wait and the name check make sure this is the NEW network,
      // not the last moments of the one Sunny just left.
      if (waited > 1000 && WiFi.status() == WL_CONNECTED && WiFi.SSID() == joinSsid) {
        netState = NET_IDLE;
        onStaConnected();
        break;
      }
      uint8_t r = staLastReason;
      bool badPass  = (r == WIFI_REASON_AUTH_FAIL || r == WIFI_REASON_4WAY_HANDSHAKE_TIMEOUT ||
                       r == WIFI_REASON_HANDSHAKE_TIMEOUT || r == WIFI_REASON_MIC_FAILURE);
      bool notFound = (r == WIFI_REASON_NO_AP_FOUND);
      if ((waited > 2500 && (badPass || notFound)) || waited > WIFI_JOIN_TIMEOUT_MS) {
        Serial.printf("[WiFi] could not join %s (reason %u)\n", joinSsid.c_str(), (unsigned)r);
        WiFi.disconnect(false, false);       // stop trying: constant retries disturb Sunny's WiFi
        netState = NET_IDLE;
        lastDisplay = 0;
        if (addPending) {
          addPending = false;
          addResult = ADD_FAILED;
          if (notFound)     addMsg = "Sunny could not find that network. Check the name, and that it is a 2.4 GHz network in range.";
          else if (badPass) addMsg = "The network refused Sunny. Check the password.";
          else              addMsg = "Could not join. Check the password, and that the network is in range.";
          joinTried.clear();
          nextJoinAt = now + 2000;           // go back to a network Sunny already knows
        } else {
          joinNextCandidate();
        }
      }
      break;
    }

    case NET_IDLE: {
      bool connected = (WiFi.status() == WL_CONNECTED);
      if (staWasConnected && !connected) {   // dropped off: look again soon
        Serial.println("[WiFi] connection lost");
        staWasConnected = false;
        joinRetryMs = WIFI_RETRY_INTERVAL_MS;
        nextJoinAt = now + 3000;
        lastDisplay = 0;
      }
      if (!connected && candidateCount() > 0 && (long)(now - nextJoinAt) >= 0) {
        // Look less often while phones are on Sunny's WiFi — every look
        // interrupts them for a moment. (If this look finds nothing to
        // join, joinNextCandidate() pushes the next one further out.)
        nextJoinAt = now + max(joinRetryMs, apStations > 0 ? WIFI_RETRY_BUSY_MS : 0UL);
        joinTried.clear();
        startScan(true);
      }
      break;
    }
  }
}

// ─────────────────────────────────────────
//  HTML
// ─────────────────────────────────────────
#include "dashboard_html.h"   // dashboard page (HTML/CSS/JS)
#include "pages_html.h"       // welcome page + settings page

// ─────────────────────────────────────────
//  HTTP HELPERS
// ─────────────────────────────────────────
// Makes a text safe to put between "quotes" in JSON (WiFi names can
// contain quotes and backslashes).
String jsonEscape(const String& s) {
  String o;
  o.reserve(s.length() + 4);
  for (size_t i = 0; i < s.length(); i++) {
    char c = s[i];
    if (c == '"' || c == '\\') { o += '\\'; o += c; }
    else if ((uint8_t)c < 0x20) o += ' ';
    else o += c;
  }
  return o;
}

// Owner-only requests. With no PIN set (the default) everything is allowed.
// With a PIN set, the request must carry "pin=..."; this sends the refusal
// itself and returns false when it is missing or wrong. Five wrong PINs in
// a row lock owner actions for a minute, so the PIN can't be guessed by
// trying them all.
bool requireOwner() {
  if (ownerPin.length() == 0) return true;   // no PIN set
  unsigned long now = millis();
  if (pinLocked && now - pinLockedAt < PIN_LOCK_MS) {
    server.send(429, "text/plain", "Too many wrong PINs. Wait a minute, then try again.");
    return false;
  }
  pinLocked = false;
  if (!server.hasArg("pin")) {
    server.send(403, "text/plain", "This needs the owner PIN.");
    return false;
  }
  if (server.arg("pin") == ownerPin) {
    pinFails = 0;
    return true;
  }
  if (++pinFails >= PIN_MAX_FAILS) {
    pinFails = 0;
    pinLocked = true;
    pinLockedAt = now;
    Serial.println("[PIN] too many wrong tries — locked for a minute");
  }
  server.send(403, "text/plain", "Wrong PIN.");
  return false;
}

bool validPin(const String& p) {
  if (p.length() < 4 || p.length() > 8) return false;
  for (size_t i = 0; i < p.length(); i++) if (p[i] < '0' || p[i] > '9') return false;
  return true;
}

// Captive portal. A phone that has just joined Sunny's WiFi asks some
// well-known internet address whether it is online. The DNS server above
// points every name at Sunny, so that question arrives here — recognisable
// because it came in over Sunny's WiFi but is addressed to some other
// host. Sending it to the welcome page is what makes the phone pop up its
// "sign in to network" window. Requests over the home/venue WiFi are
// never redirected.
//
// iPhone / iPad / Mac: after someone presses CONNECT on the welcome page
// (handleGo), Apple's question gets the answer it hopes for: "Success".
// The pop-up window then shows "Done" instead of "Cancel", the phone stays
// on Sunny's WiFi when it is closed, and links in the window can open in
// Safari. The price: the phone now believes Sunny's WiFi has internet and
// sends everything there while it is joined.
// It MUST wait for the button. The iPhone fetches the welcome page by
// itself, in the background, before it shows anything; answering "Success"
// from that moment on made it decide there was nothing to show, and the
// window never appeared.
// Android keeps getting the redirect, so its window stays open with the
// dashboard inside (Android closes the window the moment it is told
// "online", which would leave people with nothing on screen).
bool captiveRedirect() {
  if (server.client().localIP() != ap_ip) return false;      // not on Sunny's WiFi
  String host = server.hostHeader();
  int colon = host.indexOf(':');
  if (colon > 0) host = host.substring(0, colon);
  host.toLowerCase();
  String local = String(DEVICE_ID) + ".local";
  local.toLowerCase();
  if (host.length() == 0 || host == ap_ip.toString() || host == local) return false;

  if (captiveReleased[server.client().remoteIP()[3]] &&
      (server.uri() == "/hotspot-detect.html" || host.endsWith("apple.com"))) {
    server.send(200, "text/html", "<HTML><HEAD><TITLE>Success</TITLE></HEAD><BODY>Success</BODY></HTML>");
    return true;
  }

  server.sendHeader("Location", String("http://") + ap_ip.toString() + "/hello", true);
  server.sendHeader("Cache-Control", "no-store");
  server.send(302, "text/plain", "");
  return true;
}

// ─────────────────────────────────────────
//  HTTP HANDLERS
// ─────────────────────────────────────────
void handleRoot() {
  if (captiveRedirect()) return;
  server.send(200, "text/html; charset=utf-8", INDEX_HTML);
}

void handleHello() {
  server.sendHeader("Cache-Control", "no-store");
  server.send(200, "text/html; charset=utf-8", HELLO_HTML);
}

// The CONNECT button on the welcome page. From here on this phone's
// "am I online?" question is answered with yes (see captiveRedirect()).
void handleGo() {
  if (server.client().localIP() == ap_ip) {
    captiveReleased[server.client().remoteIP()[3]] = true;
  }
  server.sendHeader("Cache-Control", "no-store");
  server.send(200, "text/html; charset=utf-8", GO_HTML);
}

void handleSettings() {
  if (captiveRedirect()) return;
  server.send(200, "text/html; charset=utf-8", SETTINGS_HTML);
}

void handleNotFound() {
  if (captiveRedirect()) return;
  server.send(404, "text/plain", "Not found");
}

void handleLight() {
  char tbuf[40] = "";
  struct tm ti;
  if (time_synced && getLocalTime(&ti, 0)) {
    strftime(tbuf, sizeof(tbuf), "%Y-%m-%d %H:%M:%S %Z", &ti);
  }
  bool sta = (WiFi.status() == WL_CONNECTED);

  String json = "{";
  json += "\"as7341_ok\":"  + String(as7341_ok  ? "true" : "false") + ",";
  json += "\"tsl2591_ok\":" + String(tsl2591_ok ? "true" : "false") + ",";
  json += "\"veml_ok\":"    + String(veml_ok    ? "true" : "false") + ",";
  json += "\"recording\":"  + String(recording_active ? "true" : "false") + ",";
  json += "\"rec_rows\":"   + String(recordingRowCount) + ",";
  json += "\"storage\":\""  + String(recStorage) + "\",";
  json += "\"batt_ok\":"    + String(batteryPresent() ? "true" : "false") + ",";
  json += "\"batt_v\":"     + String(batt_v, 2) + ",";
  json += "\"batt_pct\":"   + String(batt_pct < 0 ? 0 : batt_pct) + ",";
  json += "\"batt_chg\":"   + String(batt_charging ? "true" : "false") + ",";   // on a charger: batt_pct means nothing
  json += "\"time_synced\":" + String(time_synced ? "true" : "false") + ",";
  json += "\"device_time\":\"" + String(tbuf) + "\",";
  json += "\"time_source\":\"" + String(time_source) + "\",";
  json += "\"device_id\":\"" + String(DEVICE_ID) + "\",";
  json += "\"pin_set\":" + String(ownerPin.length() ? "true" : "false") + ",";   // does the owner use a PIN?
  // Which other WiFi Sunny has joined ("" = only Sunny's WiFi)
  json += "\"net\":\""    + (sta ? jsonEscape(WiFi.SSID()) : String("")) + "\",";
  json += "\"net_ip\":\"" + (sta ? WiFi.localIP().toString() : String("")) + "\",";
  for (int i = 0; i < 10; i++) {
    json += "\"" + String(labels[i]) + "\":" + String(as7341_readings[i]) + ",";
  }
  json += "\"t_lux\":"  + String(tsl_lux, 2)              + ",";
  json += "\"t_ir\":"   + String(tsl_ir)                  + ",";
  json += "\"t_full\":" + String(tsl_full)                + ",";
  json += "\"t_vis\":"  + String(tsl_visible)             + ",";
  json += "\"v_uva\":" + String(veml_uva, 1) + ",";
  json += "\"v_uvb\":" + String(veml_uvb, 1) + ",";
  json += "\"v_uvi\":" + String(veml_uvi, 2) + ",";
  json += "\"v_uva_signed\":" + String(veml_uva_signed, 2) + ",";
  json += "\"v_uvb_signed\":" + String(veml_uvb_signed, 2) + ",";
  json += "\"v_raw_uva\":"    + String(veml_raw_uva)       + ",";
  json += "\"v_raw_uvb\":"    + String(veml_raw_uvb)       + ",";
  json += "\"v_comp1\":"      + String(veml_comp1)         + ",";
  json += "\"v_comp2\":"      + String(veml_comp2) + ",";
  // UV calibration state for the dashboard button
  json += "\"v_cal\":\"" + String(veml_zero_requested ? "running" : veml_calibrated ? "done" : "none") + "\",";
  json += "\"v_cal_left\":" + String(veml_zero_samples_left) + ",";
  json += "\"v_cal_at\":\"" + String(veml_cal_when) + "\"";
  json += "}";
  server.sendHeader("Access-Control-Allow-Origin", "*");
  server.send(200, "application/json", json);
}

void handleSetTime() {
  if (!server.hasArg("epoch")) {
    server.send(400, "text/plain", "missing epoch");
    return;
  }
  long long epoch = atoll(server.arg("epoch").c_str());
  if (epoch < 1700000000LL) {
    server.send(400, "text/plain", "implausible epoch");
    return;
  }
  bool force = server.hasArg("force") && server.arg("force") == "1";
  if (ntp_synced && !force) {
    server.send(200, "text/plain", "ignored: NTP already synced");
    return;
  }
  struct timeval tv = { (time_t)epoch, 0 };
  settimeofday(&tv, nullptr);
  time_synced = true;
  time_source = "browser";

  struct tm ti;
  char buf[40] = "";
  if (getLocalTime(&ti, 0)) strftime(buf, sizeof(buf), "%Y-%m-%d %H:%M:%S %Z", &ti);
  Serial.printf("[TIME] Set from browser: %s\n", buf);
  server.send(200, "text/plain", String("ok: ") + buf);
}

// GET /veml_zero[?pin=PIN]  (asks for the PIN only if one is set)
void handleVemlZero() {
  if (!requireOwner()) return;
  if (!veml_ok) {
    server.send(503, "text/plain", "VEML6075 offline — nothing to calibrate.");
    return;
  }
  veml_prev_uva_offset = veml_uva_offset;   // in case it gets abandoned
  veml_prev_uvb_offset = veml_uvb_offset;
  veml_uva_offset = 0;                      // clear first so we measure the true bias
  veml_uvb_offset = 0;
  veml_zero_uva_accum = 0;
  veml_zero_uvb_accum = 0;
  veml_zero_samples_left = VEML_ZERO_SAMPLES;
  veml_zero_requested = true;

  char msg[160];
  snprintf(msg, sizeof(msg),
           "Calibration started — keep the sensor covered for about %d seconds.\n"
           "The result is saved and kept after power-off.",
           (int)(VEML_ZERO_SAMPLES * VEML_POLL_MS / 1000));
  server.send(200, "text/plain", msg);
  Serial.println("[VEML6075] dark calibration requested");
}

void handleVemlDebug() {
  String json = "{";
  json += "\"ok\":"         + String(veml_ok ? "true" : "false") + ",";
  json += "\"raw_uva\":"    + String(veml_raw_uva)   + ",";
  json += "\"raw_uvb\":"    + String(veml_raw_uvb)   + ",";
  json += "\"comp1\":"      + String(veml_comp1)     + ",";
  json += "\"comp2\":"      + String(veml_comp2)     + ",";
  json += "\"uva_inst\":"   + String(veml_uva_inst,   2) + ",";
  json += "\"uvb_inst\":"   + String(veml_uvb_inst,   2) + ",";
  json += "\"uva_signed\":" + String(veml_uva_signed, 2) + ",";
  json += "\"uvb_signed\":" + String(veml_uvb_signed, 2) + ",";
  json += "\"uva_clamped\":" + String(veml_uva, 2) + ",";
  json += "\"uvb_clamped\":" + String(veml_uvb, 2) + ",";
  json += "\"uva_offset\":" + String(veml_uva_offset, 2) + ",";
  json += "\"uvb_offset\":" + String(veml_uvb_offset, 2) + ",";
  json += "\"noise_floor\":" + String(VEML_NOISE_FLOOR, 1) + ",";
  json += "\"calibrating\":" + String(veml_zero_requested ? "true" : "false") + ",";
  json += "\"calibrated\":" + String(veml_calibrated ? "true" : "false") + ",";
  json += "\"calibrated_at\":\"" + String(veml_cal_when) + "\",";
  json += "\"a\":" + String(VEML_A, 3) + ",";
  json += "\"b\":" + String(VEML_B, 3) + ",";
  json += "\"c\":" + String(VEML_C, 3) + ",";
  json += "\"d\":" + String(VEML_D, 3);
  json += "}";
  server.sendHeader("Access-Control-Allow-Origin", "*");
  server.send(200, "application/json", json);
}

// ── Recording files ──
// Only plain names of .csv files in the root folder are accepted, so a
// request can't reach anything else on the card.
bool isSafeRecName(const String& n) {
  if (n.length() < 5 || n.length() > 44) return false;
  if (!n.endsWith(".csv")) return false;
  if (n.indexOf('/') >= 0 || n.indexOf('\\') >= 0 || n.indexOf("..") >= 0) return false;
  return true;
}

// Basename of a File from either core version ("rec_x.csv", no leading /)
String fileBaseName(File& f) {
  String n = f.name();
  int slash = n.lastIndexOf('/');
  return (slash >= 0) ? n.substring(slash + 1) : n;
}

// All .csv files in the root of the active storage, newest first
// (the date-time names sort chronologically). When flash is full, the
// LAST one in this list is deleted first.
std::vector<RecFile> listRecordings() {
  std::vector<RecFile> out;
  File root = recFS->open("/");
  if (!root || !root.isDirectory()) return out;
  File f = root.openNextFile();
  while (f) {
    if (!f.isDirectory()) {
      String n = fileBaseName(f);
      if (n.endsWith(".csv")) out.push_back({ n, (size_t)f.size() });
    }
    f.close();
    f = root.openNextFile();
  }
  root.close();
  // Dated recordings first (newest at the top), then the "nosync" ones,
  // which have no real date, highest number first.
  std::sort(out.begin(), out.end(), [](const RecFile& a, const RecFile& b) {
    bool an = a.name.startsWith("rec_nosync"), bn = b.name.startsWith("rec_nosync");
    if (an != bn) return !an;
    return a.name > b.name;
  });
  return out;
}

const char* currentRecName() {
  return currentRecPath[0] ? currentRecPath + 1 : "";   // without the leading "/"
}

// Starts or stops recording from the device or the web page, and shows the
// REC ON / OFF / ERR banner on the OLED either way.
bool setRecording(bool on, const char* who) {
  recConfirmPending = false;
  bool ok = true;
  if (on && !recording_active)      ok = startRecording();
  else if (!on && recording_active) stopRecording();
  recBannerState = ok ? (recording_active ? 1 : 0) : 2;
  recBannerEnd   = millis() + REC_BANNER_MS;
  lastDisplay    = 0;
  Serial.printf("[REC] %s via %s\n", recording_active ? "ON" : "OFF", who);
  return ok;
}

String recStatusJson() {
  String json = "{\"recording\":";
  json += recording_active ? "true" : "false";
  json += ",\"rows\":" + String(recordingRowCount);
  json += ",\"storage\":\"" + String(recStorage) + "\"";
  json += ",\"interval_ms\":" + String(rec_interval_ms);
  json += ",\"file\":\"" + String(currentRecName()) + "\"";
  size_t bytes = 0;
  if (currentRecPath[0] && recFS->exists(currentRecPath)) {
    File f = recFS->open(currentRecPath, "r");
    if (f) { bytes = f.size(); f.close(); }
  }
  json += ",\"file_bytes\":" + String((unsigned long)bytes);
  json += "}";
  return json;
}

// GET /recording.csv?file=NAME                   → download that recording
// GET /recording.csv                             → download the newest one
// GET /recording.csv?file=NAME&clear=1[&pin=PIN] → delete that recording (PIN only if one is set)
void handleRecording() {
  String name = server.hasArg("file") ? server.arg("file") : "";

  if (server.hasArg("clear") && server.arg("clear") == "1") {
    if (!requireOwner()) return;
    if (!isSafeRecName(name)) { server.send(400, "text/plain", "Pick a file to delete."); return; }
    if (recording_active && name == currentRecName()) {
      server.send(409, "text/plain", "That file is still recording. Stop the recording first.");
      return;
    }
    bool ok = recFS->remove("/" + name);
    server.send(ok ? 200 : 404, "text/plain", ok ? "Deleted " + name : "Not found: " + name);
    Serial.printf("[REC] delete %s via dashboard: %s\n", name.c_str(), ok ? "ok" : "not found");
    return;
  }

  if (name.length() == 0) {                       // no file given → newest
    std::vector<RecFile> files = listRecordings();
    if (files.empty()) {
      server.send(404, "text/plain", "No recordings yet. Press RECORD on the dashboard, or the left button on Sunny and then the right one.");
      return;
    }
    name = files[0].name;
  }
  if (!isSafeRecName(name)) { server.send(400, "text/plain", "Bad file name."); return; }

  File f = recFS->open("/" + name, "r");
  if (!f) { server.send(404, "text/plain", "Not found: " + name); return; }
  // "sunny-2_rec_2026-11-25_14-32-05.csv" — unit name first, so downloads
  // from several units don't mix up.
  String disposition = "attachment; filename=\"" + String(DEVICE_ID) + "_" + name + "\"";
  server.sendHeader("Content-Disposition", disposition);
  server.sendHeader("Connection", "close");
  server.streamFile(f, "text/csv");
  f.close();
}

// GET /files → {"storage":"SD","current":"rec_...csv","files":[{"name":..,"bytes":..},...]}
void handleFiles() {
  std::vector<RecFile> files = listRecordings();
  String json = "{\"storage\":\"" + String(recStorage) + "\"";
  json += ",\"current\":\"" + String(recording_active ? currentRecName() : "") + "\"";
  json += ",\"files\":[";
  for (size_t i = 0; i < files.size(); i++) {
    if (i) json += ",";
    json += "{\"name\":\"" + files[i].name + "\",\"bytes\":" + String((unsigned long)files[i].size) + "}";
  }
  json += "]}";
  server.sendHeader("Access-Control-Allow-Origin", "*");
  server.send(200, "application/json", json);
}

// GET /rec?action=start|stop|toggle
void handleRec() {
  String a = server.hasArg("action") ? server.arg("action") : "toggle";
  bool want = (a == "start") ? true : (a == "stop") ? false : !recording_active;
  bool ok = setRecording(want, "dashboard");
  server.sendHeader("Access-Control-Allow-Origin", "*");
  server.send(ok ? 200 : 500, "application/json", recStatusJson());
}

// GET /rec_interval?ms=1000  — only the values in REC_INTERVALS_MS
void handleRecInterval() {
  if (server.hasArg("ms")) {
    unsigned long ms = strtoul(server.arg("ms").c_str(), nullptr, 10);
    bool allowed = false;
    for (int i = 0; i < NUM_REC_INTERVALS; i++) if (REC_INTERVALS_MS[i] == ms) allowed = true;
    if (!allowed) { server.send(400, "text/plain", "interval not allowed"); return; }
    rec_interval_ms = ms;
    prefs.putULong("rec_ms", ms);
    Serial.printf("[REC] interval set to %lu ms\n", ms);
  }
  server.sendHeader("Access-Control-Allow-Origin", "*");
  server.send(200, "application/json", recStatusJson());
}

void handleRecordingStatus() {
  server.sendHeader("Access-Control-Allow-Origin", "*");
  server.send(200, "application/json", recStatusJson());
}

// ── Settings page ──
// "pin=PIN" below matters only when the owner has set a PIN.

// POST /owner_check  [pin=PIN] → {"ok":true,"pin_set":true|false}
// The Settings page asks this first: it gets "ok" straight away when no
// PIN is set, and a refusal (→ PIN box) when one is set and not given.
void handleOwnerCheck() {
  if (!requireOwner()) return;
  String json = "{\"ok\":true,\"pin_set\":";
  json += ownerPin.length() ? "true" : "false";
  json += "}";
  server.send(200, "application/json", json);
}

// GET /wifi_status → where Sunny is, and how the last "add network" went.
// No PIN: it holds nothing secret, and the page needs it while joining.
void handleWifiStatus() {
  bool sta = (WiFi.status() == WL_CONNECTED);
  const char* add = (addResult == ADD_RUNNING) ? "running" :
                    (addResult == ADD_OK)      ? "ok" :
                    (addResult == ADD_FAILED)  ? "failed" : "none";
  String json = "{";
  json += "\"ap\":\""     + jsonEscape(ap_ssid_full) + "\",";
  json += "\"ap_ip\":\""  + ap_ip.toString() + "\",";
  json += "\"host\":\""   + String(DEVICE_ID) + ".local\",";
  json += "\"sta\":"      + String(sta ? "true" : "false") + ",";
  json += "\"ssid\":\""   + (sta ? jsonEscape(WiFi.SSID()) : String("")) + "\",";
  json += "\"ip\":\""     + (sta ? WiFi.localIP().toString() : String("")) + "\",";
  json += "\"phones\":"   + String(apStations) + ",";
  json += "\"add\":\""    + String(add) + "\",";
  json += "\"add_ssid\":\"" + jsonEscape(addSsid) + "\",";
  json += "\"msg\":\""    + jsonEscape(addMsg) + "\"";
  json += "}";
  server.sendHeader("Cache-Control", "no-store");
  server.send(200, "application/json", json);
}

// POST /wifi_scan  pin=PIN [start=1] → networks in range, strongest first
void handleWifiScan() {
  if (!requireOwner()) return;
  if (server.arg("start") == "1") startScan(false);
  String json = "{\"scanning\":";
  json += (netState == NET_SCANNING) ? "true" : "false";
  json += ",\"nets\":[";
  for (size_t i = 0; i < scanCache.size(); i++) {
    if (i) json += ",";
    json += "{\"ssid\":\"" + jsonEscape(scanCache[i].ssid) + "\"";
    json += ",\"rssi\":" + String((int)scanCache[i].rssi);
    json += ",\"lock\":" + String(scanCache[i].lock ? "true" : "false");
    json += "}";
  }
  json += "]}";
  server.send(200, "application/json", json);
}

// POST /wifi_saved  pin=PIN → the networks Sunny knows (never the passwords)
void handleWifiSaved() {
  if (!requireOwner()) return;
  String json = "{\"max\":" + String(MAX_SAVED_WIFI) + ",\"nets\":[";
  bool first = true;
  for (size_t i = 0; i < savedNets.size(); i++) {
    if (!first) json += ",";
    first = false;
    json += "{\"ssid\":\"" + jsonEscape(savedNets[i].ssid) + "\",\"builtin\":false}";
  }
  for (int i = 0; i < NUM_WIFI_NETWORKS; i++) {
    if (isSavedNet(WIFI_NETWORKS[i].ssid)) continue;      // a saved one replaces it
    if (!first) json += ",";
    first = false;
    json += "{\"ssid\":\"" + jsonEscape(WIFI_NETWORKS[i].ssid) + "\",\"builtin\":true}";
  }
  json += "]}";
  server.send(200, "application/json", json);
}

// POST /wifi_add  pin=PIN ssid=NAME pass=PASSWORD
// Answers at once; Sunny then tries the network (serviceNetwork()) and the
// page follows along on /wifi_status. The network is saved only if Sunny
// actually gets on it, so a typo in the password never gets stored.
void handleWifiAdd() {
  if (!requireOwner()) return;
  String ssid = server.arg("ssid");
  String pass = server.arg("pass");
  if (ssid.length() < 1 || ssid.length() > 32) {
    server.send(400, "text/plain", "Type the network name (up to 32 characters).");
    return;
  }
  if (pass.length() != 0 && (pass.length() < 8 || pass.length() > 64)) {
    server.send(400, "text/plain", "WiFi passwords are 8 to 63 characters. Leave it empty for an open network.");
    return;
  }
  if (!isSavedNet(ssid) && (int)savedNets.size() >= MAX_SAVED_WIFI) {
    server.send(400, "text/plain", "Sunny's list is full. Forget a network first.");
    return;
  }
  addSsid = ssid;
  addPass = pass;
  addMsg = "";
  addResult = ADD_RUNNING;
  addPending = false;
  netJoinAfterScan = false;
  addQueued = true;                          // starts on the next loop, after this answer is sent
  server.send(200, "text/plain", "Trying " + ssid);
}

// POST /wifi_forget  pin=PIN ssid=NAME
void handleWifiForget() {
  if (!requireOwner()) return;
  String ssid = server.arg("ssid");
  bool removed = false;
  for (size_t i = 0; i < savedNets.size(); i++) {
    if (savedNets[i].ssid == ssid) {
      savedNets.erase(savedNets.begin() + i);
      removed = true;
      break;
    }
  }
  if (!removed) {
    if (isBuiltinNet(ssid)) server.send(400, "text/plain", "That network is built into the firmware (WIFI_NETWORKS in the sketch).");
    else                    server.send(404, "text/plain", "Sunny doesn't know that network.");
    return;
  }
  storeSavedNets();
  Serial.printf("[WiFi] forgot %s\n", ssid.c_str());
  String pass;
  bool stillKnown = findCred(ssid, pass);    // also built in
  if (!stillKnown && WiFi.status() == WL_CONNECTED && WiFi.SSID() == ssid) {
    WiFi.disconnect(false, false);           // leave it right away
  }
  server.send(200, "text/plain", "Forgot " + ssid);
}

// POST /pin_set  [pin=OLD] newpin=NEW   — set or change the PIN
// POST /pin_set  [pin=OLD] newpin=      — remove it (back to no PIN)
void handlePinSet() {
  if (!requireOwner()) return;
  String np = server.arg("newpin");
  if (np.length() && !validPin(np)) {
    server.send(400, "text/plain", "A PIN is 4 to 8 digits.");
    return;
  }
  ownerPin = np;
  pinFails = 0;
  if (np.length()) {
    prefs.putString("pin", ownerPin);
    Serial.println("[PIN] owner PIN set");
    server.send(200, "text/plain", "PIN set.");
  } else {
    prefs.remove("pin");
    Serial.println("[PIN] owner PIN removed");
    server.send(200, "text/plain", "PIN removed.");
  }
}

// ─────────────────────────────────────────
//  RECORDING
// ─────────────────────────────────────────
void formatTimestamp(char* buf, size_t buflen, unsigned long elapsedSec) {
  unsigned long h = elapsedSec / 3600;
  unsigned long m = (elapsedSec % 3600) / 60;
  unsigned long s = elapsedSec % 60;
  snprintf(buf, buflen, "%02lu:%02lu:%02lu", h, m, s);
}

// Flash only: drop the oldest ~25% of rows of the CURRENT file.
void rotateRecording(const char* path) {
  File src = LittleFS.open(path, "r");
  if (!src) return;
  size_t totalSize = src.size();
  size_t skipBytes = (size_t)(totalSize * (1.0f - ROTATION_KEEP_FRACTION));

  src.seek(skipBytes);
  while (src.available() && src.read() != '\n') { /* discard partial row */ }

  File dst = LittleFS.open("/rec.tmp", "w");
  if (!dst) { src.close(); return; }

  dst.print(CSV_HEADER);
  dst.print('\n');

  uint8_t buf[512];
  while (src.available()) {
    size_t n = src.read(buf, sizeof(buf));
    dst.write(buf, n);
  }
  dst.close();
  src.close();

  LittleFS.remove(path);
  LittleFS.rename("/rec.tmp", path);
  Serial.printf("[REC] Rotated %s: kept newest ~%.0f%% of rows\n",
                path, ROTATION_KEEP_FRACTION * 100);
}

// Flash only: keep room free by deleting the oldest OTHER recordings, then
// rotate the current one if it alone is too big.
void flashHousekeeping(size_t currentSize) {
  size_t total = LittleFS.totalBytes();
  while (LittleFS.usedBytes() > (size_t)(total * FLASH_USED_LIMIT)) {
    std::vector<RecFile> files = listRecordings();      // newest first
    String victim = "";
    for (int i = (int)files.size() - 1; i >= 0; i--) {   // oldest first
      if (files[i].name != currentRecName()) { victim = files[i].name; break; }
    }
    if (victim.length() == 0) break;                     // only the current file left
    LittleFS.remove("/" + victim);
    Serial.printf("[REC] flash full — deleted oldest recording %s\n", victim.c_str());
  }
  if (currentSize > (size_t)(total * MAX_FILE_FRACTION)) rotateRecording(currentRecPath);
}

// Builds a new file name from the clock, e.g. /rec_2026-11-25_14-32-05.csv
// (no colons — FAT doesn't allow them). Never reuses an existing name.
void makeRecordingPath(char* out, size_t len) {
  struct tm ti;
  if (time_synced && getLocalTime(&ti, 10)) {
    char stamp[24];
    strftime(stamp, sizeof(stamp), "%Y-%m-%d_%H-%M-%S", &ti);
    snprintf(out, len, "/rec_%s.csv", stamp);
    for (int i = 2; recFS->exists(out) && i < 100; i++)
      snprintf(out, len, "/rec_%s_%d.csv", stamp, i);
  } else {
    for (int i = 1; i < 1000; i++) {
      snprintf(out, len, "/rec_nosync_%03d.csv", i);
      if (!recFS->exists(out)) break;
    }
  }
}

bool startRecording() {
  if (recording_active) return true;

  // Re-try the card each time, so one inserted after boot gets used.
  if (!sd_ok) mountSD(false);
  selectStorage();
  if (strcmp(recStorage, "none") == 0) {
    Serial.println("[REC] ERROR: no SD card and internal flash not mounted");
    return false;
  }

  char path[sizeof(currentRecPath)];
  makeRecordingPath(path, sizeof(path));
  File f = recFS->open(path, "w");
  if (!f) {
    Serial.printf("[REC] ERROR: could not create %s on %s\n", path, recStorage);
    return false;
  }
  f.print(CSV_HEADER);
  f.print('\n');
  f.close();

  strncpy(currentRecPath, path, sizeof(currentRecPath) - 1);
  currentRecPath[sizeof(currentRecPath) - 1] = '\0';
  recording_active = true;
  recordingStartMs = millis();
  recordingRowCount = 0;
  lastRecord = 0;
  Serial.printf("[REC] Recording STARTED: %s on %s, every %lu ms\n",
                currentRecPath, recStorage, rec_interval_ms);
  return true;
}

void stopRecording() {
  if (!recording_active) return;
  recording_active = false;
  Serial.printf("[REC] Recording STOPPED: %s (%lu rows)\n",
                currentRecPath, (unsigned long)recordingRowCount);
}

// One row per call. The file is opened and closed every row so a pulled
// card or a flat battery loses at most one row.
void writeRecordingRow() {
  File f = recFS->open(currentRecPath, "a");
  if (!f) {
    Serial.printf("[REC] ERROR: could not append on %s — stopping\n", recStorage);
    stopRecording();
    if (sd_ok) { SD.end(); sd_ok = false; }   // card probably pulled
    selectStorage();
    recBannerState = 2;                        // show "REC ERR"
    recBannerEnd   = millis() + REC_BANNER_MS;
    lastDisplay    = 0;
    return;
  }

  unsigned long elapsedSec = (millis() - recordingStartMs) / 1000;
  struct tm timeinfo;
  if (time_synced && getLocalTime(&timeinfo, 10)) {
    char dateBuf[24], timeBuf[12];
    strftime(dateBuf, sizeof(dateBuf), "%Y-%m-%d %H:%M:%S", &timeinfo);
    strftime(timeBuf, sizeof(timeBuf), "%H:%M:%S", &timeinfo);
    f.printf("%s,%s,", dateBuf, timeBuf);
  } else {
    char timeBuf[12];
    formatTimestamp(timeBuf, sizeof(timeBuf), elapsedSec);
    f.printf("session %s,%s,", timeBuf, timeBuf);
  }

  for (int i = 0; i < 10; i++) {
    f.printf("%u,", as7341_readings[i]);
  }

  f.printf("%.2f,%u,%u,%u,", tsl_lux, tsl_ir, tsl_full, tsl_visible);

  f.printf("%.1f,%.1f,%.2f,%u,%u,%u,%u,",
           veml_uva, veml_uvb, veml_uvi,
           veml_raw_uva, veml_raw_uvb, veml_comp1, veml_comp2);

  f.printf("%lu\n", elapsedSec);

  size_t newSize = f.size();
  f.close();

  recordingRowCount++;

  // Flash housekeeping every 50 rows (listing files every row would be slow)
  if (recFS == &LittleFS && recordingRowCount % 50 == 0) {
    flashHousekeeping(newSize);
  }
}

// ─────────────────────────────────────────
//  LOW-BATTERY SHUTDOWN
// ─────────────────────────────────────────
// Deep sleep with a timer wake. On each wake, setup() checks the battery
// BEFORE switching the sensor rail on and goes straight back to sleep if
// it's still low. Plug in USB to charge; once the cell is above
// BATT_WAKE_MIN_V the next wake boots normally.
void goToSleepLowBattery() {
  Serial.flush();
  esp_sleep_enable_timer_wakeup(BATT_RECHECK_SLEEP_US);
  esp_deep_sleep_start();
}

void lowBatteryShutdown() {
  Serial.printf("[BATT] %.2f V — saving and going to sleep\n", batt_v);
  stopRecording();                       // file is closed after every row already

  u8g2.clearBuffer();
  u8g2.setFont(FONT_SMALL);
  drawCentered("LOW BATTERY", 9);
  char buf[16];
  snprintf(buf, sizeof(buf), "%.2f V", batt_v);
  drawCentered(buf, 19);
  drawCentered("please charge", 29);
  u8g2.sendBuffer();
  delay(3000);
  u8g2.setPowerSave(1);

  server.stop();
  dnsServer.stop();
  MDNS.end();
  WiFi.disconnect(true);
  WiFi.mode(WIFI_OFF);
  powerRailOff();
  goToSleepLowBattery();
}

void updateBattery(unsigned long now) {
  static unsigned long lastSample = 0;
  static unsigned long lastPoll = 0;

  // A quick reading every 250 ms into the window...
  if (batt_win_n == 0 || now - lastSample >= BATT_SAMPLE_MS) {
    lastSample = now;
    batt_win[batt_win_pos] = readBatteryVoltsNow();
    batt_win_pos = (batt_win_pos + 1) % BATT_WINDOW;
    if (batt_win_n < BATT_WINDOW) batt_win_n++;
  }

  // ...and every 2 s their median goes into the smoothed voltage.
  if (lastPoll != 0 && now - lastPoll < BATT_POLL_MS) return;
  lastPoll = now;

  float v = batteryMedian();
  if (!batt_seeded) { batt_v = v; batt_seeded = true; }
  else              { batt_v += BATT_EMA_ALPHA * (v - batt_v); }

  updateBatteryState(v);

  if (!LOW_BATT_PROTECT || !batteryPresent()) { batt_low_count = 0; return; }

  // Several low readings in a row, so a WiFi burst sag can't trigger it.
  if (batt_v <= BATT_SHUTDOWN_V) {
    if (++batt_low_count >= BATT_SHUTDOWN_COUNT) lowBatteryShutdown();
  } else {
    batt_low_count = 0;
  }
}

// ─────────────────────────────────────────
//  BUTTONS  (both read LOW when pressed)
// ─────────────────────────────────────────
// On the egg board B (SW1) is on the LEFT and A (SW2) on the RIGHT.
// If yours are the other way round, swap PIN_BTN_A and PIN_BTN_B here.
Button btnLeft  = { (uint8_t)PIN_BTN_B, false, 0, 0, false };
Button btnRight = { (uint8_t)PIN_BTN_A, false, 0, 0, false };

const unsigned long DEBOUNCE_MS   = 30;
const unsigned long LONG_PRESS_MS = 3000;

// Short = released before 3 s. Long = fires WHILE still held at 3 s, so you
// get the REC banner without having to let go.
BtnEvent pollButton(Button& b, unsigned long now) {
  bool isDown = (digitalRead(b.pin) == LOW);
  if (isDown != b.down && (now - b.changedAt) > DEBOUNCE_MS) {
    b.down = isDown;
    b.changedAt = now;
    if (isDown) {
      b.downAt = now;
      b.longFired = false;
    } else if (!b.longFired) {
      return BTN_SHORT;
    }
  }
  if (b.down && !b.longFired && now - b.downAt >= LONG_PRESS_MS) {
    b.longFired = true;
    return BTN_LONG;
  }
  return BTN_NONE;
}

// ─────────────────────────────────────────
//  SERIAL COMMANDS
// ─────────────────────────────────────────
// Type a word in the Serial Monitor's input line and send it:
//   sd     — test the microSD reader now and say what was found: first a
//            direct test of the lines (sdRawProbe), then a normal mount
//   sdpins — try the four card pins in every order, in case the slot is
//            wired differently from the pin map (sdPinSearch)
// (Works with or without a line ending: a word is also taken as finished
// when nothing more arrives for a moment.)
// Talks to the card slot directly, without the card library, and says in
// plain words what came back. Three steps:
//   1. Can the chip see the board's pull-up resistors on MISO and CS?
//   2. Send the very first command every SD card must answer ("go idle",
//      CMD0) at a gentle 400 kHz, a few times.
//   3. Judge the bytes that came back:
//        01          the card answered — card, power and all four wires work
//        FF FF FF …  nobody answered (the line just rests high)
//        00 00 00 …  the line is held low
void sdRawProbe() {
  SD.end();
  SPI.end();                                   // free the pins for step 1

  // 1. The board's own pull-up resistors as a wiring test.
  //    The egg board has R5 from MISO to the switched 3.3 V and R6 from CS
  //    to the switched 3.3 V, both next to the card module. The chip's
  //    internal pull-DOWN is weak (about 45 k), so if such a resistor is
  //    10 k or so and really connected to this pin, the pin still reads 1
  //    while being pulled down. Reading 0 means the chip can't "see" the
  //    resistor: the trace or via between the XIAO pin and the card corner
  //    is open, the card corner has no 3.3 V, or the resistor is missing
  //    or very large (47 k and up can't win against the pull-down).
  //    SCK and MOSI have no resistor, so they can't be checked this way.
  struct { const char* name; const char* res; int pin; } lines[2] = {
    { "MISO", "R5", PIN_SD_MISO }, { "CS", "R6", PIN_SD_CS } };
  for (int i = 0; i < 2; i++) {
    pinMode(lines[i].pin, INPUT_PULLUP);   delay(5); int up   = digitalRead(lines[i].pin);
    pinMode(lines[i].pin, INPUT_PULLDOWN); delay(5); int down = digitalRead(lines[i].pin);
    pinMode(lines[i].pin, INPUT);
    Serial.printf("[SD] line test: %s (GPIO%d) reads %d pulled up, %d pulled down — %s%s\n",
                  lines[i].name, lines[i].pin, up, down,
                  (up == 1 && down == 1) ? "pull-up seen: this pin reaches the card corner and 3.3 V is there (" :
                  (up == 1 && down == 0) ? "NO pull-up seen: open trace/via to the card corner, no 3.3 V there, or a missing/large " :
                  (up == 0 && down == 0) ? "STUCK LOW: short to ground (" : "odd (",
                  lines[i].res);
    Serial.println((up == 1 && down == 0) ? "" : ")");
  }
  pinMode(PIN_SD_CS, OUTPUT);
  digitalWrite(PIN_SD_CS, HIGH);               // card not selected

  // 2. CMD0 by hand
  SPI.begin(PIN_SD_SCK, PIN_SD_MISO, PIN_SD_MOSI, -1);
  gpio_pullup_en((gpio_num_t)PIN_SD_MISO);     // an unanswered line then reads FF, not noise
  const uint8_t cmd0[6] = { 0x40, 0x00, 0x00, 0x00, 0x00, 0x95 };
  bool answered = false, allFF = true, all00 = true;
  for (int attempt = 1; attempt <= 4 && !answered; attempt++) {
    uint8_t got[10];
    SPI.beginTransaction(SPISettings(400000, MSBFIRST, SPI_MODE0));
    digitalWrite(PIN_SD_CS, HIGH);
    for (int i = 0; i < 12; i++) SPI.transfer(0xFF);     // wake-up clocks, card not selected
    digitalWrite(PIN_SD_CS, LOW);
    SPI.transfer(0xFF);
    for (int i = 0; i < 6; i++) SPI.transfer(cmd0[i]);
    for (int i = 0; i < 10; i++) got[i] = SPI.transfer(0xFF);
    digitalWrite(PIN_SD_CS, HIGH);
    SPI.transfer(0xFF);
    SPI.endTransaction();

    Serial.printf("[SD] line test: CMD0 try %d, card sent:", attempt);
    for (int i = 0; i < 10; i++) {
      Serial.printf(" %02X", got[i]);
      if (got[i] == 0x01) answered = true;
      if (got[i] != 0xFF) allFF = false;
      if (got[i] != 0x00) all00 = false;
    }
    Serial.println();
    delay(20);
  }
  gpio_pullup_dis((gpio_num_t)PIN_SD_MISO);
  SPI.end();

  // 3. Verdict
  if (answered) {
    Serial.println("[SD] line test: the card ANSWERED (01 = idle). Card, power and wiring work at this level;");
    Serial.println("[SD]            if mounting still fails it is the card's format or the library, not the hardware.");
  } else if (allFF) {
    Serial.println("[SD] line test: NO ANSWER (all FF). Nothing is talking on the card's data-out line. Either there is");
    Serial.println("[SD]            no card contact, the card has no power, or CS / clock / data-in are not reaching it.");
  } else if (all00) {
    Serial.println("[SD] line test: the data-out line is held LOW (all 00): a short to ground or a damaged card/slot.");
  } else {
    Serial.println("[SD] line test: something answered, but not what a card should say — poor contact or a failing card.");
  }
}

// Sends CMD0 once with the four card lines on the given pins. Returns true
// if a card answered 01. Leaves SPI stopped and the pins as inputs.
bool sdTryPins(int cs, int sck, int miso, int mosi) {
  const int all[4] = { cs, sck, miso, mosi };
  SPI.end();
  for (int i = 0; i < 4; i++) pinMode(all[i], INPUT);
  pinMode(cs, OUTPUT);
  digitalWrite(cs, HIGH);
  SPI.begin(sck, miso, mosi, -1);
  gpio_pullup_en((gpio_num_t)miso);
  const uint8_t cmd0[6] = { 0x40, 0x00, 0x00, 0x00, 0x00, 0x95 };
  bool answered = false;
  for (int attempt = 0; attempt < 2 && !answered; attempt++) {
    SPI.beginTransaction(SPISettings(400000, MSBFIRST, SPI_MODE0));
    for (int i = 0; i < 12; i++) SPI.transfer(0xFF);
    digitalWrite(cs, LOW);
    SPI.transfer(0xFF);
    for (int i = 0; i < 6; i++) SPI.transfer(cmd0[i]);
    for (int i = 0; i < 10; i++) if (SPI.transfer(0xFF) == 0x01) answered = true;
    digitalWrite(cs, HIGH);
    SPI.transfer(0xFF);
    SPI.endTransaction();
    delay(5);
  }
  gpio_pullup_dis((gpio_num_t)miso);
  SPI.end();
  for (int i = 0; i < 4; i++) pinMode(all[i], INPUT);
  return answered;
}

// "sdpins": is the card slot perhaps wired to the four pins in a different
// ORDER than the pin map says (data-in and data-out swapped is the classic
// one)? Tries the same first command with the four card pins in all 24
// possible roles and reports any arrangement in which a card answers.
// Each pin is briefly driven in each role; with a card in the slot the
// worst case is two outputs facing each other for a few milliseconds,
// which these pins tolerate — but run it as a diagnostic, not routinely.
void sdPinSearch() {
  if (recording_active) { Serial.println("[SD] stop the recording first"); return; }
  if (sd_ok) { SD.end(); sd_ok = false; }
  int p[4] = { PIN_SD_CS, PIN_SD_SCK, PIN_SD_MISO, PIN_SD_MOSI };
  std::sort(p, p + 4);
  int found = 0;
  Serial.printf("[SD] pin search: trying GPIO %d, %d, %d, %d in every role...\n", p[0], p[1], p[2], p[3]);
  do {
    if (sdTryPins(p[0], p[1], p[2], p[3])) {
      found++;
      bool asMapped = (p[0] == PIN_SD_CS && p[1] == PIN_SD_SCK && p[2] == PIN_SD_MISO && p[3] == PIN_SD_MOSI);
      Serial.printf("[SD] pin search: a card ANSWERS with CS=GPIO%d SCK=GPIO%d MISO=GPIO%d MOSI=GPIO%d%s\n",
                    p[0], p[1], p[2], p[3], asMapped ? "  (the pin map as it is)" : "  <-- NOT the pin map in the sketch");
    }
  } while (std::next_permutation(p, p + 4));
  if (found == 0) {
    Serial.println("[SD] pin search: no arrangement of these four pins gets an answer. So it is not a mix-up among them:");
    Serial.println("[SD]             the card has no power, is not making contact, is faulty, or a line goes to a pin outside these four.");
  } else {
    Serial.println("[SD] pin search: if an arrangement marked NOT the pin map answered, put those numbers in PIN_SD_CS / _SCK / _MISO / _MOSI.");
  }
  selectStorage();
}

void sdReport() {
  if (recording_active && sd_ok) {
    Serial.printf("[SD] in use: recording to %s on the card right now\n", currentRecPath);
    return;
  }
  if (recording_active) {
    Serial.println("[SD] a recording to internal flash is running — stop it first, then try again");
    return;
  }
  Serial.println("[SD] testing the card reader...");
  if (sd_ok) { SD.end(); sd_ok = false; }      // start from scratch
  sdRawProbe();
  mountSD(true);
  selectStorage();
  Serial.printf("[REC] recordings will go to: %s\n", recStorage);
  lastDisplay = 0;
}

void serviceSerial(unsigned long now) {
  static char cmd[12];
  static uint8_t n = 0;
  static unsigned long lastChar = 0;
  bool finished = false;
  while (Serial.available()) {
    char c = (char)Serial.read();
    lastChar = now;
    if (c == '\n' || c == '\r') { finished = (n > 0); break; }
    if (n < sizeof(cmd) - 1) cmd[n++] = (char)tolower((unsigned char)c);
  }
  if (n > 0 && !finished && now - lastChar > 300) finished = true;
  if (!finished) return;
  cmd[n] = '\0';
  n = 0;
  if (strcmp(cmd, "sd") == 0) sdReport();
  else if (strcmp(cmd, "sdpins") == 0) sdPinSearch();
  else Serial.printf("Unknown command \"%s\". Commands: sd, sdpins\n", cmd);
}

// ─────────────────────────────────────────
//  BOOT
// ─────────────────────────────────────────
// Like delay(), but keeps answering phones while it waits — used for the
// boot animations that play after the web server has started.
bool serverUp = false;
void pumpDelay(unsigned long ms) {
  unsigned long t0 = millis();
  while (millis() - t0 < ms) {
    if (serverUp) {
      dnsServer.processNextRequest();
      server.handleClient();
      serviceNetwork(millis());
    }
    delay(4);
  }
}

void setup() {
  Serial.begin(115200);
#if ARDUINO_USB_CDC_ON_BOOT
  // Serial is the USB port. If USB is plugged into a computer but no
  // Serial Monitor is reading, every print would otherwise wait for space
  // that never comes — slowing the boot badly, or on some core versions
  // stopping it. With this, such prints are simply dropped.
  Serial.setTxTimeoutMs(10);
#endif
  delay(500);
  Serial.println("\nSunny the Light Reader — V2 hardware, firmware 2.0");

  // Buttons. A has R7 as its pull-up; B uses the internal one.
  pinMode(PIN_BTN_A, INPUT);
  pinMode(PIN_BTN_B, INPUT_PULLUP);

  // ── Battery check BEFORE anything draws current ──
  // The rail is still off here (R3 holds D0 high), so this is a resting
  // reading. If we woke from a low-battery sleep and the cell is still low,
  // go straight back to sleep.
  analogSetPinAttenuation(PIN_BATT, ADC_11db);
  float v0 = readBatteryVoltsNow();
  batt_v = v0;
  batt_seeded = true;
  Serial.printf("[BATT] %.2f V at boot\n", v0);
  // Only when waking from our own low-battery sleep: a normal power-on or
  // reset always boots, so you can never get locked out on USB power.
  bool wokeFromLowBattSleep = (esp_sleep_get_wakeup_cause() == ESP_SLEEP_WAKEUP_TIMER);
  if (LOW_BATT_PROTECT && wokeFromLowBattSleep &&
      v0 >= BATT_PRESENT_MIN_V && v0 < BATT_WAKE_MIN_V) {
    Serial.printf("[BATT] below %.2f V — sleeping, next check in 5 min\n", BATT_WAKE_MIN_V);
    goToSleepLowBattery();
  }

  // ── Sensor / OLED / SD power rail ──
  powerRailOn();

  Wire.begin(PIN_SDA, PIN_SCL);
  Wire.setClock(400000);

  // Timezone up front, so a browser-set clock is shown in local time too.
  setenv("TZ", TZ_POSIX, 1);
  tzset();
  sntp_set_time_sync_notification_cb(onNtpSync);

  u8g2.begin();          // Wire is already running on 6/7; U8g2 reuses it
  u8g2.setFont(FONT_SMALL);
  u8g2.setFontMode(1);   // transparent text, so black-on-white (QR screens) works too

  // ── Saved settings ──
  prefs.begin("sunny", false);

  // Recording interval (falls back to the default if invalid)
  rec_interval_ms = prefs.getULong("rec_ms", REC_INTERVAL_DEFAULT_MS);
  {
    bool allowed = false;
    for (int i = 0; i < NUM_REC_INTERVALS; i++) if (REC_INTERVALS_MS[i] == rec_interval_ms) allowed = true;
    if (!allowed) rec_interval_ms = REC_INTERVAL_DEFAULT_MS;
  }
  Serial.printf("[REC] row interval: %lu ms\n", rec_interval_ms);

  // UV dark calibration
  if (prefs.isKey("uva_off") && prefs.isKey("uvb_off")) {
    veml_uva_offset = prefs.getFloat("uva_off", veml_uva_offset);
    veml_uvb_offset = prefs.getFloat("uvb_off", veml_uvb_offset);
    prefs.getString("uv_cal_at", veml_cal_when, sizeof(veml_cal_when));
    veml_calibrated = true;
    Serial.printf("[VEML6075] saved calibration loaded: uva=%.1f uvb=%.1f (%s)\n",
                  veml_uva_offset, veml_uvb_offset, veml_cal_when[0] ? veml_cal_when : "date unknown");
  } else {
    Serial.println("[VEML6075] not calibrated yet — using default offsets");
  }

  // Owner PIN (none unless the owner set one) and WiFi networks added from Settings
  ownerPin = prefs.isKey("pin") ? prefs.getString("pin", "") : String("");   // isKey first: no error line in the log when none is saved
  if (ownerPin.length() && !validPin(ownerPin)) ownerPin = "";
  Serial.printf("[PIN] owner PIN: %s\n", ownerPin.length() ? "set" : "none");
  loadSavedNets();

  // ─────────────────────────────────────────────────────────────
  //  STAGE 1 — SUNNY'S WIFI FIRST
  // ─────────────────────────────────────────────────────────────
  // Sunny's own network is up before the animation starts, so a phone can
  // already be joining while the sun bursts. Any other WiFi is looked for
  // in the background and never holds the boot up.
  WiFi.persistent(false);                 // this sketch keeps its own list of networks
  WiFi.setHostname(DEVICE_ID);            // the name routers show for Sunny
  WiFi.mode(WIFI_AP_STA);
  WiFi.setAutoReconnect(false);           // serviceNetwork() decides when to retry
  WiFi.setTxPower(TX_POWER);
  WiFi.setSleep(false);
  WiFi.onEvent(onStaDisconnected, ARDUINO_EVENT_WIFI_STA_DISCONNECTED);
  WiFi.onEvent(onApIpAssigned, ARDUINO_EVENT_WIFI_AP_STAIPASSIGNED);

  startAP();

  if (MDNS.begin(DEVICE_ID)) {
    MDNS.addService("http", "tcp", 80);
    Serial.printf("[mDNS] http://%s.local\n", DEVICE_ID);
  }

  nextJoinAt = millis() + WIFI_RETRY_INTERVAL_MS;
  if (candidateCount() > 0) startScan(true);     // result is picked up in serviceNetwork()

  playSunBurst();

  // ─────────────────────────────────────────────────────────────
  //  STAGE 2 — STORAGE, SENSORS, WEB SERVER
  // ─────────────────────────────────────────────────────────────
  // Normally about a second in all. The word under the title says what is
  // being done, so if the boot ever sticks you can see where; the Serial
  // Monitor also gets how long each step took.
  unsigned long stepStart = millis();
  drawBootSplash("storage...");
  scanBus();

  // Storage: internal flash always, microSD if a card is in.
  // The very first start after the flash was erased or the Partition Scheme
  // changed FORMATS the internal storage here, which can take half a minute.
  littlefs_ok = LittleFS.begin(true);
  if (!littlefs_ok) {
    Serial.println("[LittleFS] FAILED to mount");
  } else {
    Serial.printf("[LittleFS] OK — total: %u bytes, used: %u bytes\n",
                  (unsigned)LittleFS.totalBytes(), (unsigned)LittleFS.usedBytes());
  }
  Serial.printf("[BOOT] internal storage: %lu ms\n", millis() - stepStart);

  stepStart = millis();
  drawBootSplash("SD card...");
  mountSD(false);
  selectStorage();
  Serial.printf("[REC] recordings will go to: %s\n", recStorage);
  Serial.printf("[BOOT] SD card: %lu ms\n", millis() - stepStart);
  Serial.println("[SD] tip: type  sd  here and press Enter for a full test of the card reader");

  stepStart = millis();
  drawBootSplash("sensors...");
  Serial.println("Initializing sensors...");
  tryInitAS7341();
  tryInitTSL2591();
  tryInitVEML6075();
  Serial.printf("[BOOT] sensors: %lu ms\n", millis() - stepStart);

  drawBootSplash("web page...");
  server.on("/", handleRoot);
  server.on("/hello", handleHello);
  server.on("/go", handleGo);
  server.on("/settings", handleSettings);
  server.on("/light", handleLight);
  server.on("/settime", handleSetTime);
  server.on("/recording.csv", handleRecording);
  server.on("/recording_status", handleRecordingStatus);
  server.on("/files", handleFiles);
  server.on("/rec", handleRec);
  server.on("/rec_interval", handleRecInterval);
  server.on("/veml_zero", handleVemlZero);
  server.on("/veml_debug", handleVemlDebug);
  server.on("/owner_check", handleOwnerCheck);
  server.on("/wifi_status", handleWifiStatus);
  server.on("/wifi_scan", handleWifiScan);
  server.on("/wifi_saved", handleWifiSaved);
  server.on("/wifi_add", handleWifiAdd);
  server.on("/wifi_forget", handleWifiForget);
  server.on("/pin_set", handlePinSet);
  server.onNotFound(handleNotFound);       // captive portal: everything else → welcome page
  server.begin();
  udp.begin(UDP_PORT);
  serverUp = true;
  Serial.printf("Server started. Dashboard: join \"%s\", then http://%s\n",
                ap_ssid_full, ap_ip.toString().c_str());

  // ───── "Boot complete" flourish: sliding XOR highlight ─────
  // From here on the waits use pumpDelay(), so the web page already works.
  const int blockW = 10;
  for (int bx = -blockW; bx <= OLED_W; bx += 2) {
    u8g2.clearBuffer();
    u8g2.setFont(FONT_SMALL);
    drawCentered("sunny the",    9);
    drawCentered("light reader", 18);
    u8g2.setDrawColor(2);                 // XOR: inverts the text under the block
    u8g2.drawBox(bx, 1, blockW, 20);
    u8g2.setDrawColor(1);
    u8g2.sendBuffer();
    pumpDelay(28);
  }
  drawBootSplash("");
  pumpDelay(300);

  // "I am sunny-N" with the sun icon
  u8g2.clearBuffer();
  u8g2.drawBitmap(0, (OLED_H - SUN_ICON_H) / 2, SUN_ICON_W / 8, SUN_ICON_H, SUN_ICON_24);
  u8g2.setFont(FONT_SMALL);
  drawAt(27, 13, "I am");
  drawAt(27, 23, DEVICE_ID);
  u8g2.sendBuffer();
  pumpDelay(1500);
}

// ─────────────────────────────────────────
//  LOOP
// ─────────────────────────────────────────
void loop() {
  dnsServer.processNextRequest();
  server.handleClient();
  unsigned long now = millis();

  serviceSerial(now);
  updateBattery(now);

  // Retry failed sensors every 10s
  if (now - lastSensorRetry >= RETRY_INTERVAL) {
    if (!as7341_ok)  { Serial.println("[AS7341]   retrying..."); tryInitAS7341(); }
    if (!tsl2591_ok) { Serial.println("[TSL2591]  retrying..."); tryInitTSL2591(); }
    if (!veml_ok)    { Serial.println("[VEML6075] retrying..."); tryInitVEML6075(); }
    lastSensorRetry = now;
  }

  // Phones on Sunny's WiFi. A new one gets a "phone joined" banner.
  static unsigned long lastStationPoll = 0;
  if (now - lastStationPoll >= 500) {
    lastStationPoll = now;
    uint8_t n = WiFi.softAPgetStationNum();
    if (n > apStations) {
      Serial.printf("[Sunny's WiFi] a phone joined (%u connected)\n", (unsigned)n);
      joinBannerEnd = now + JOIN_BANNER_MS;
      lastDisplay = 0;
      // Leave the radio alone while this phone settles in (and while a
      // second one may be trying to join).
      if ((long)(nextJoinAt - now) < (long)WIFI_QUIET_AFTER_PHONE_MS) nextJoinAt = now + WIFI_QUIET_AFTER_PHONE_MS;
    }
    apStations = n;
  }

  // Home / venue WiFi: scans and joins move along in the background.
  serviceNetwork(now);

  // 1. AS7341 — not while a WiFi join is in progress: the library's read
  //    waits without limit for the sensor, and during a failing join the
  //    sensor bus was seen to stop answering, which froze screen and buttons.
  if (as7341_ok && netState != NET_CONNECTING && as7341.getIsDataReady()) {
    as7341.readAllChannels();
    as7341_readings[0] = as7341.getChannel(AS7341_CHANNEL_415nm_F1);
    as7341_readings[1] = as7341.getChannel(AS7341_CHANNEL_445nm_F2);
    as7341_readings[2] = as7341.getChannel(AS7341_CHANNEL_480nm_F3);
    as7341_readings[3] = as7341.getChannel(AS7341_CHANNEL_515nm_F4);
    as7341_readings[4] = as7341.getChannel(AS7341_CHANNEL_555nm_F5);
    as7341_readings[5] = as7341.getChannel(AS7341_CHANNEL_590nm_F6);
    as7341_readings[6] = as7341.getChannel(AS7341_CHANNEL_630nm_F7);
    as7341_readings[7] = as7341.getChannel(AS7341_CHANNEL_680nm_F8);
    as7341_readings[8] = as7341.getChannel(AS7341_CHANNEL_CLEAR);
    as7341_readings[9] = as7341.getChannel(AS7341_CHANNEL_NIR);
  }

  // 2. TSL2591 — read every 1s.
  if (tsl2591_ok) {
    static unsigned long lastTSL = 0;
    if (now - lastTSL >= 1000) {
      uint32_t lum = tsl.getFullLuminosity();
      tsl_ir      = lum >> 16;
      tsl_full    = lum & 0xFFFF;
      tsl_visible = (tsl_full > tsl_ir) ? (tsl_full - tsl_ir) : 0;
      tsl_lux     = tsl.calculateLux(tsl_full, tsl_ir);
      lastTSL = now;
    }
  }

  // 3. VEML6075 — non-blocking, continuous mode
  if (veml_ok) {
    if (now - veml_lastPoll >= VEML_POLL_MS) {
      veml_lastPoll = now;

      if (!readVEML6075()) {
        Serial.println("[VEML6075] bus read failed — marking offline");
        veml_ok = false;
        if (veml_zero_requested) {           // abandon: put the old offsets back
          veml_zero_requested = false;
          veml_uva_offset = veml_prev_uva_offset;
          veml_uvb_offset = veml_prev_uvb_offset;
        }
      } else if (veml_zero_requested) {
        veml_zero_uva_accum += veml_uva_inst;
        veml_zero_uvb_accum += veml_uvb_inst;
        veml_zero_samples_left--;

        if (veml_zero_samples_left == 0) {
          veml_uva_offset = veml_zero_uva_accum / (float)VEML_ZERO_SAMPLES;
          veml_uvb_offset = veml_zero_uvb_accum / (float)VEML_ZERO_SAMPLES;
          veml_zero_requested = false;

          veml_uva_signed -= veml_uva_offset;
          veml_uvb_signed -= veml_uvb_offset;

          Serial.printf("[VEML6075] dark calibration done: "
                        "uva_offset=%.1f uvb_offset=%.1f\n",
                        veml_uva_offset, veml_uvb_offset);
          // Save, so it survives power-off and firmware uploads
          veml_calibrated = true;
          struct tm ti;
          if (time_synced && getLocalTime(&ti, 10)) strftime(veml_cal_when, sizeof(veml_cal_when), "%Y-%m-%d %H:%M", &ti);
          else veml_cal_when[0] = '\0';
          prefs.putFloat("uva_off", veml_uva_offset);
          prefs.putFloat("uvb_off", veml_uvb_offset);
          prefs.putString("uv_cal_at", veml_cal_when);
          Serial.println("[VEML6075] calibration saved (kept after power-off)");
        }
      }
    }
  }

  // 3b. RECORDING
  if (recording_active && now - lastRecord >= rec_interval_ms) {
    writeRecordingRow();
    lastRecord = now;
  }

  // 4. UDP — tab-separated packet (format unchanged from V1)
  //   [0]      DEVICE_ID
  //   [1..10]  AS7341 F1..F8, Clear, NIR
  //   [11..14] TSL2591 lux, ir, full, visible
  //   [15..17] VEML6075 uva, uvb, uvi  (clamped, never negative)
  static unsigned long lastUDP = 0;
  static unsigned long udpStaggerOffset = 0;
  static bool udpStaggered = false;
  if (!udpStaggered) {
    lastUDP = now;
    udpStaggerOffset = random(0, UDP_INTERVAL_MS);
    udpStaggered = true;
  }

  if (WiFi.status() == WL_CONNECTED &&
      now - lastUDP >= UDP_INTERVAL_MS + udpStaggerOffset) {
    udpStaggerOffset = 0;
    String packet = String(DEVICE_ID); packet += '\t';
    for (int i = 0; i < 10; i++) {
      packet += String(as7341_readings[i]); packet += '\t';
    }
    packet += String(tsl_lux, 2);   packet += '\t';
    packet += String(tsl_ir);       packet += '\t';
    packet += String(tsl_full);     packet += '\t';
    packet += String(tsl_visible);  packet += '\t';
    packet += String(veml_uva, 1);  packet += '\t';
    packet += String(veml_uvb, 1);  packet += '\t';
    packet += String(veml_uvi, 2);  packet += '\n';

    for (int i = 0; i < NUM_UDP_TARGETS; i++) {
      udp.beginPacket(UDP_TARGETS[i], UDP_PORT);
      udp.print(packet);
      udp.endPacket();
    }
    lastUDP = now;
  }

  // 5. Buttons  (left = B / GPIO9, right = A / GPIO8 — see the pin map)
  //    The button bar at the bottom of the screen always says this in words.
  //    RIGHT short → "next ›": next screen
  //    LEFT  short → "● rec" / "■ stop": asks "Start / Stop recording?"
  //    While that question is up:  LEFT = "‹ no",  RIGHT = "yes ›"
  //    The question cancels itself after CONFIRM_TIMEOUT_MS.
  //    RIGHT hold 3 s → look for a known WiFi network now (owner's shortcut)
  //    Any press also dismisses the "phone joined" banner.
  BtnEvent evRight = pollButton(btnRight, now);
  BtnEvent evLeft  = pollButton(btnLeft,  now);

  if (evRight != BTN_NONE || evLeft != BTN_NONE) { joinBannerEnd = 0; wifiBannerEnd = 0; }

  // Confirm screen expired → quietly cancel
  if (recConfirmPending && now - recConfirmStarted >= CONFIRM_TIMEOUT_MS) {
    recConfirmPending = false;
    lastDisplay = 0;
  }

  if (evLeft == BTN_SHORT) {
    if (!recConfirmPending) {
      recConfirmPending = true;              // ask first
      recConfirmStarted = now;
    } else {
      recConfirmPending = false;             // "no"
      Serial.println("[BTN] recording change cancelled");
    }
    lastDisplay = 0;
  }

  if (evRight == BTN_SHORT) {
    if (recConfirmPending) {
      setRecording(!recording_active, "buttons");       // "yes"
    } else {
      displayMode = (displayMode + 1) % NUM_DISPLAY_MODES;
      // The "also on WiFi" screen only exists when Sunny knows another
      // network; otherwise the round ends at Status.
      if (displayMode == SCR_WIFI && WiFi.status() != WL_CONNECTED && candidateCount() == 0) {
        displayMode = 0;
      }
      // Opening the Status screen looks for a card again, so one pushed in
      // after power-on shows up there ("log: SD") without starting a
      // recording. The look happens a moment later (see below), so the
      // screen itself appears at once.
      if (displayMode == SCR_STATUS && !sd_ok && !recording_active &&
          (sdLastRecheck == 0 || now - sdLastRecheck > SD_RECHECK_GAP_MS)) {
        sdRecheckAt = now + 400;
      }
    }
    lastDisplay = 0;
  } else if (evRight == BTN_LONG) {
    recConfirmPending = false;
    if (WiFi.status() == WL_CONNECTED || candidateCount() > 0) {
      displayMode = SCR_WIFI;                // shows "searching..." / the result
    }
    if (WiFi.status() != WL_CONNECTED && candidateCount() > 0) {
      Serial.println("[WiFi] manual retry (right button held)");
      joinTried.clear();
      joinRetryMs = WIFI_RETRY_INTERVAL_MS;
      startScan(true);
      nextJoinAt = now + WIFI_RETRY_INTERVAL_MS;
    }
    lastDisplay = 0;
  }

  // Look for a card (asked for when the Status screen was opened). Without
  // a card this takes ~1.5 s during which Sunny is deaf to its buttons, so
  // it is done at most once every SD_RECHECK_GAP_MS.
  if (sdRecheckAt != 0 && (long)(now - sdRecheckAt) >= 0) {
    sdRecheckAt = 0;
    if (displayMode == SCR_STATUS && !sd_ok && !recording_active) {
      sdLastRecheck = now;
      mountSD(false);
      selectStorage();
      lastDisplay = 0;
    }
  }

  // 6. OLED (64x32). Every screen: three content lines, then the button
  //    bar (see SCREEN LAYOUT near the top). The join-QR screen draws its
  //    own right-hand column instead.
  bool buttonHeld    = false;
  bool bannerShowing = (now < recBannerEnd);
  unsigned long oledInterval;
  if (buttonHeld || bannerShowing) oledInterval = 60;
  else if (recording_active)       oledInterval = 250;   // smooth blinking of the ■
  else                             oledInterval = 1000;

  if (now - lastDisplay >= oledInterval) {
    lastDisplay = now;
    u8g2.clearBuffer();
    u8g2.setDrawColor(1);
    u8g2.setFont(FONT_SMALL);

    char buf[24];
    char qr[64];
    bool sta = (WiFi.status() == WL_CONNECTED);

    switch (displayMode) {

      case SCR_JOIN: // QR code that joins Sunny's WiFi (draws its own "next ›")
        buildJoinQrText(qr, sizeof(qr));
        drawQrScreen(now, qr, "scan to", "join", ap_ssid_full);
        break;

      case SCR_NOQR: // the join step as text, for when the QR won't scan
        snprintf(buf, sizeof(buf), "join %s", ap_ssid_full);     // "join Sunny-2"
        drawAt(0, LINE1, buf);
        drawAt(0, LINE2, "password:");
        u8g2.setFont(FONT_TINY);                                 // 16 characters across
        drawAt(0, LINE3, AP_PASSWORD);
        u8g2.setFont(FONT_SMALL);
        break;

      case SCR_WIFI: // the OTHER network (home / venue), never Sunny's own
        if (sta) {
          // Two pages take turns: which network, then its address, big.
          // "at address:" at the bottom of page 1 is the label for page 2.
          if ((now / WIFI_PAGE_MS) % 2 == 0) {
            drawAt(0, LINE1, "also on WiFi");
            fitName(buf, sizeof(buf), WiFi.SSID());
            drawAt(0, LINE2, buf);
            drawAt(0, LINE3, "at address:");
          } else {
            drawBigIp(WiFi.localIP().toString().c_str());
          }
        } else if (netState == NET_CONNECTING) {
          drawCentered("joining", LINE1);
          fitName(buf, sizeof(buf), joinSsid);
          drawCentered(buf, LINE2);
        } else if (netState == NET_SCANNING && netJoinAfterScan) {
          drawCentered("WiFi:", LINE1);
          drawCentered("searching...", LINE2);
        } else if (candidateCount() == 0) {
          drawCentered("no WiFi set", LINE1);
          drawCentered("add one in", LINE2);
          drawCentered("Settings", LINE3);
        } else {
          drawCentered("not on WiFi", LINE1);
          drawCentered("hold right", LINE2);
          drawCentered("to retry", LINE3);
        }
        break;

      case SCR_AS7341: // 10-bar mini spectrum, using the whole content area
        if (!as7341_ok) {
          drawCentered("spectrum", LINE1);
          drawCentered("sensor", LINE2);
          drawCentered("OFFLINE", LINE3);
        } else {
          uint16_t localMax = 100;
          for (int i = 0; i < 10; i++) {
            if (as7341_readings[i] > localMax) localMax = as7341_readings[i];
          }
          const int barBottom = 24;                // bars grow up from just above the button bar
          const int barMaxH   = 24;
          for (int i = 0; i < 10; i++) {
            int h = map(as7341_readings[i], 0, localMax, 0, barMaxH);
            if (as7341_readings[i] > 5 && h == 0) h = 1;
            if (h > 0) u8g2.drawBox(2 + i * 6, barBottom - h, 4, h);
          }
        }
        break;

      case SCR_TSL2591: // infrared only, big. (Lux and "visible" are on the web
                        // dashboard and in recordings; here they raised more
                        // questions than they answered.)
        if (!tsl2591_ok) {
          drawCentered("infrared", LINE1);
          drawCentered("sensor", LINE2);
          drawCentered("OFFLINE", LINE3);
        } else {
          drawCentered("Infrared", LINE1);
          snprintf(buf, sizeof(buf), "%u", tsl_ir);
          u8g2.setFont(FONT_BIG);
          drawCentered(buf, 22);
          u8g2.setFont(FONT_SMALL);
        }
        break;

      case SCR_VEML6075: // clamped values
        if (!veml_ok) {
          drawCentered("UV", LINE1);
          drawCentered("sensor", LINE2);
          drawCentered("OFFLINE", LINE3);
        } else if (veml_zero_requested) {
          drawCentered("UV sensor", LINE1);
          drawCentered("DARK CAL", LINE2);
          snprintf(buf, sizeof(buf), "%d left", (int)veml_zero_samples_left);
          drawCentered(buf, LINE3);
        } else {
          snprintf(buf, sizeof(buf), "UVA %d", (int)veml_uva);
          drawAt(0, LINE1, buf);
          snprintf(buf, sizeof(buf), "UVB %d", (int)veml_uvb);
          drawAt(0, LINE2, buf);
          snprintf(buf, sizeof(buf), "UVI %.1f", veml_uvi);
          drawAt(0, LINE3, buf);
        }
        break;

      case SCR_STATUS: // battery in numbers, sensor icons, recording
        if (batteryPresent() && batt_charging) {
          snprintf(buf, sizeof(buf), "%.2fV charge", batt_v);     // no % while charging
        } else if (batteryPresent()) {
          snprintf(buf, sizeof(buf), "%.2fV ~%d%%", batt_v, batt_pct < 0 ? 0 : batt_pct);
        } else {
          snprintf(buf, sizeof(buf), "battery n/a");
        }
        drawAt(0, LINE1, buf);
        // sensor icons, top edge at y = 9
        drawSensorIcon(1,  9, 0, as7341_ok);
        drawSensorIcon(22, 9, 1, tsl2591_ok);
        drawSensorIcon(43, 9, 2, veml_ok);
        if (recording_active) snprintf(buf, sizeof(buf), "REC %lu", (unsigned long)recordingRowCount);
        else                  snprintf(buf, sizeof(buf), "log: %s", recStorage);
        drawAt(0, LINE3, buf);
        break;
    }

    // The button bar, on every screen but the QR one (which drew its own).
    if (displayMode != SCR_JOIN) {
      drawButtonBar(now, recording_active ? "stop" : "rec",
                    recording_active ? BAR_SQUARE : BAR_DOT, "next");
    }

    // ── JOINED WIFI: shown for a few seconds when Sunny gets onto another network ──
    if (now < wifiBannerEnd) {
      u8g2.clearBuffer();
      u8g2.setDrawColor(1);
      u8g2.setFont(FONT_SMALL);
      drawCentered("joined WiFi", 13);
      drawCentered(wifiBannerName, 24);
    }

    // ── PHONE JOINED: shown for a few seconds when a phone joins Sunny's WiFi ──
    if (now < joinBannerEnd) {
      u8g2.clearBuffer();
      u8g2.setDrawColor(1);
      u8g2.setFont(FONT_SMALL);
      drawCentered("phone joined", 9);
      drawCentered("go to", 19);
      drawCentered(ap_ip.toString().c_str(), 29);
    }

    // ── THE QUESTION: drawn over whatever screen is showing ──
    //    left button = "no", right button = "yes"
    if (recConfirmPending) {
      u8g2.clearBuffer();
      u8g2.setDrawColor(1);
      u8g2.setFont(FONT_SMALL);
      drawCentered(recording_active ? "Stop" : "Start", 9);
      drawCentered("recording?", 19);
      drawButtonBar(now, "no", BAR_LEFT, "yes");
    }

    // ── REC BANNER: big "REC ON/OFF/ERR" for 1.5 s after toggling ──
    if (now < recBannerEnd) {
      u8g2.clearBuffer();
      u8g2.setFont(FONT_BIG);
      const char* line2;
      switch (recBannerState) {
        case 1:  line2 = "ON";  break;
        case 2:  line2 = "ERR"; break;
        default: line2 = "OFF"; break;
      }
      drawCentered("REC", 14);
      drawCentered(line2, 30);
      u8g2.setFont(FONT_SMALL);
    }

    u8g2.sendBuffer();
  }
}


// ═══════════════════════════════════════════════════════════════════════
//  APPENDIX — VEML6075 COEFFICIENT CALIBRATION PROCEDURE
// ═══════════════════════════════════════════════════════════════════════
//
//  The dark calibration at /veml_zero removes a constant bias. This
//  procedure fixes the thing that CAUSES the bias, and is worth doing once
//  properly if you care about the UV numbers at all.
//
//  The insight: indoors under artificial light there is essentially NO UV.
//  So the correct coefficients are whichever ones make UVA_calc come out at
//  zero under a bright, UV-free source. Two different sources give you two
//  equations and you can solve for both coefficients.
//
//  STEP 1 — Set veml_uva_offset and veml_uvb_offset to 0 and flash.
//           Open http://<ip>/veml_debug in a browser tab.
//
//  STEP 2 — Point the sensor at a WHITE LED lamp, as close as you can get
//           without saturating (keep raw_uva below ~60000). LEDs are
//           visible-heavy and IR-poor, so this loads comp1.
//           Record: uva1, uvb1, c1_1, c2_1
//
//  STEP 3 — Repeat with an INCANDESCENT or halogen bulb. These are
//           IR-heavy, so this loads comp2.
//           Record: uva2, uvb2, c1_2, c2_2
//
//           The two sources MUST have meaningfully different visible:IR
//           ratios or the system is degenerate and the solve blows up.
//           Check that c1_1/c2_1 differs from c1_2/c2_2 by at least ~2x.
//
//  STEP 4 — Solve. Setting UVA_calc = 0 for both measurements:
//
//             a*c1_1 + b*c2_1 = uva1
//             a*c1_2 + b*c2_2 = uva2
//
//           det = (c1_1 * c2_2) - (c1_2 * c2_1)
//
//           a = ((uva1 * c2_2) - (uva2 * c2_1)) / det
//           b = ((c1_1 * uva2) - (c1_2 * uva1)) / det
//
//           The same arithmetic with uvb1/uvb2 gives c and d.
//
//  STEP 5 — Put the results in VEML_A..VEML_D, reflash, and confirm both
//           lamps now read near zero. Then run /veml_zero to mop up
//           whatever small residual bias remains, and hardcode those
//           offsets too.
//
//  STEP 6 — Sanity-check outdoors. Midday summer sun should land somewhere
//           in the UVI 5-9 range depending on latitude and season; compare
//           against a weather service's UV index for your location at that
//           hour. This is the only step that validates the responsivity
//           constants rather than the compensation coefficients.
//
//  IF THE SOLVE PRODUCES NONSENSE (negative a, or a > 10): the two light
//  sources were too similar, or one of them saturated a channel. Redo
//  steps 2-3 with more contrast between the sources.
//
//  EXPECTATION MANAGEMENT: indoors and behind window glass, UV-B genuinely
//  is zero — ordinary glass blocks essentially all of it. A flat zero on
//  UV-B under artificial light is correct physics, not a fault. Only trust
//  a UV reading that you have confirmed against direct sunlight or a known
//  UV-A source.
//
// ═══════════════════════════════════════════════════════════════════════
