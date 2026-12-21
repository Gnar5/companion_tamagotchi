// Fake hardware for running the real companion sketch on a desktop.
// Everything the sketch touches on the board is replaced with something the tests can steer and inspect.
#pragma once
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <cstdarg>
#include <cmath>
#include <cctype>
#include <ctime>
#include <time.h>
#include <string>
#include <map>
#include <vector>
#include <deque>
#include <functional>
#include <memory>
#include <new>
#include <algorithm>
#include <fstream>
#include <sstream>
#include <sys/stat.h>
#include <dirent.h>
#include <unistd.h>

typedef uint8_t byte;
#define PI 3.1415926535897932384626433832795
#define HIGH 1
#define LOW 0
#define INPUT 0
#define OUTPUT 1
#define INPUT_PULLUP 2
#define constrain(v, lo, hi) ((v) < (lo) ? (lo) : ((v) > (hi) ? (hi) : (v)))

// ---------- What the tests can steer ----------
struct SimHalt { std::string why; };          // thrown when the board would lose power or go to deep sleep

namespace sim {
  inline unsigned long ms = 0;                // milliseconds since "power on"
  inline long long epochAtBoot = 1796500000;  // wall-clock time when this boot started (UTC seconds)
  inline bool clockSet = false, ntpWorks = true, sntpOk = false;
  inline long clockDriftS = 0;                // how far the clock has drifted (naps), until the internet clock fixes it
  inline std::string dir = "/tmp/simstate";   // where things that survive a restart are kept
  // power
  inline float batV = 0;                      // battery pin voltage; 0 = no battery
  inline bool usbPower = true;                // USB is supplying power
  inline bool pwrKey = false, bootKey = false;
  inline int pwrHold = 0;
  inline int backlight = 0;
  inline int resetReason = 1;
  // touch
  inline bool tDown = false, tLift = false;
  inline bool tpIntStuck = false;             // the touch pin held low with nothing to report
  inline int tMute = 0;                       // the touch chip has nothing to say for this many readings, finger or no finger
  inline int tX = 0, tY = 0;
  // motion and sound
  inline float accelG = 1.0f;
  inline float accelX = 0.0f;                 // sideways tilt, in g
  inline float micLevel = 0;
  inline int notes = 0;
  // network
  inline bool wifiSaved = false, wifiInRange = true, wifiConnected = false;
  inline bool plainWorks = true, httpsWorks = true;
  inline float wxTemp = 70, wxWind = 5, wxGust = 8; inline int wxCode = 0; inline long wxUtcOff = -25200;
  inline std::string wxRegion = "Nevada";
  inline bool portalUser = false; inline std::string portalCity = "", portalOwner = "", portalBday = ""; inline int portalScene = 0, portalPet = 2;
  inline std::string portalPetName = ""; inline bool portalTalk = true;      // the creature's name, and the "Let it talk" tick box
  inline bool portalTalkBox = true;                                          // false: a page that has no such box at all
  inline size_t nvsFree = 400;                                               // what the settings store says it has free (entries)
  inline bool nvsFailBytes = false;                                          // true: writing a block of bytes fails
  inline int portalsShown = 0, wifiErased = 0;
  inline std::string portalName;                   // the WiFi network the setup page was offered on
  inline std::string portalPass;                   // and the password it was given ("" = an open network)
  inline bool whereWorks = true;                   // the relay's GET /where answers
  inline std::string certBad;                      // only requests whose address contains this fail the certificate check ("" = none; certOk = false fails them all)
  inline std::vector<std::string> portalScreen;    // the pieces of text on the screen while the setup page was open
  inline std::string geoLat = "40.0000", geoLon = "-100.000";   // where the geocoding service says a typed city is
  inline std::vector<std::string> urls;
  // screen
  inline long frames = 0; inline uint32_t frameSum = 0;
  // (v0.11.13) What the screen is told, call by call, as the real driver would see it: a window is opened, the dots
  // go into it in order (in one go or in several), and the write is ended. Anything out of turn is counted as a
  // fault. With glassOn, every dot is also kept as the glass would show it (412x412, plain RGB565), for the checks
  // that compare whole pictures; without it only every seventh dot is read, as before, to keep long runs quick.
  inline bool glassOn = false;
  inline std::vector<uint16_t> glass;
  inline long glassFaults = 0; inline std::string glassWhy;
  inline int gwX = 0, gwY = 0, gwW = 0, gwH = 0;
  inline long gwAt = -1;                      // dots in the open window so far (-1: no window open)
  inline bool gwWriting = false; inline uint32_t gwSum = 0;
  inline long gwCalls = 0;                    // how many separate sends the last whole picture took
  inline long bands = 0, bandRows = 0;        // (v0.11.15) windows filled that were less than the whole glass, and the rows in them
  inline long narrow = 0;                     // windows that were not the full width of the glass
  inline long gwCallsNow = 0;
  // the microsecond clock: the millisecond clock times a thousand, plus what the checks add at every reading
  inline unsigned long usExtra = 0, usPerCall = 0;
  inline unsigned long micWaitMs = 0;         // the microphone takes this long to answer (one slow piece of the loop)
  inline long dotsPainted = 0;                // dots written to the canvas through the drawing library since this was last zeroed
  inline uint64_t mac = 0x0000A1B2C3D4E5F6ULL;
  inline std::string serialOut;
  inline bool serialEcho = false;
  // over-the-air updates
  inline bool certOk = true;                  // GitHub's certificate checks out
  inline std::string otaManifest;             // what the manifest request returns; empty = 404
  inline long otaBinSize = 1500000;           // the size the server reports for the firmware file
  inline long otaDeliver = -1;                // how many bytes actually arrive; -1 = all of them
  inline std::string otaMd5 = "0123456789abcdef0123456789abcdef";   // the checksum of what arrives
  inline bool otaBeginFails = false;
  inline int otaInstalled = 0, markedValid = 0;
  inline bool pendingVerify = false;          // this start-up is a freshly installed version on trial
  inline std::vector<std::string> checkedUrls;   // requests made with certificate checking on
  // The friend relay: tests plug in a function that answers POST /sync (status, and the reply text)
  inline std::function<int(const std::string& url, const std::string& body, std::string& reply)> relay;
  inline std::vector<std::string> relayPosts;    // the bodies sent to the relay
  // A piece of text the sketch drew: what it said, the box the library lays it out in (x, y, w, h: the full
  // width of the text and the full height of the font), which font, and the box of the dots it really lit
  // (ix0..ix1, iy0..iy1; ix1 < ix0 when it lit none, as for a line of spaces).
  struct Drawn { std::string t; int x, y, w, h; const char* font; int ix0, iy0, ix1, iy1; };
  inline long oddLetters = 0;                    // letters drawn or measured that the fonts do not have (not plain ASCII)
  inline std::vector<Drawn> texts;               // the most recent ones (a test clears this, runs a frame, then looks)
}
inline bool simUsbHost = false;

inline long long sim_time_now() { return sim::clockSet ? sim::epochAtBoot + (long long)(sim::ms / 1000) + sim::clockDriftS : (long long)(sim::ms / 1000); }
#define time(x) ((time_t)sim_time_now())

inline unsigned long millis() { return sim::ms; }
inline void delay(unsigned long d) { sim::ms += d; }
inline void delayMicroseconds(unsigned long) {}
// 32 bits wide, as on the board, where it starts over every 71.6 minutes
inline unsigned long micros() { sim::usExtra += sim::usPerCall; return (unsigned long)(uint32_t)(sim::ms * 1000UL + sim::usExtra); }
inline long random(long n) { return n <= 0 ? 0 : rand() % n; }
inline long random(long a, long b) { return b <= a ? a : a + rand() % (b - a); }
inline void randomSeed(unsigned long) {}
inline uint32_t esp_random() { return (uint32_t)rand(); }
inline void* ps_malloc(size_t n) { return malloc(n); }
inline void configTime(long, int, const char*, const char*) { sim::sntpOk = sim::ntpWorks && sim::wifiConnected; if (sim::sntpOk) { sim::clockSet = true; sim::clockDriftS = 0; } }

// ---------- String ----------
class String {
 public:
  std::string s;
  String() {}
  String(const char* c) : s(c ? c : "") {}
  String(const std::string& x) : s(x) {}
  String(char c) : s(1, c) {}
  String(int v) : s(std::to_string(v)) {}
  String(unsigned int v) : s(std::to_string(v)) {}
  String(long v) : s(std::to_string(v)) {}
  String(unsigned long v) : s(std::to_string(v)) {}
  String(float v, int dec = 2) { char b[48]; snprintf(b, sizeof(b), "%.*f", dec, (double)v); s = b; }
  String(double v, int dec = 2) { char b[48]; snprintf(b, sizeof(b), "%.*f", dec, v); s = b; }
  unsigned int length() const { return (unsigned int)s.size(); }
  const char* c_str() const { return s.c_str(); }
  void trim() {
    size_t a = 0, b = s.size();
    while (a < b && isspace((unsigned char)s[a])) a++;
    while (b > a && isspace((unsigned char)s[b - 1])) b--;
    s = s.substr(a, b - a);
  }
  int indexOf(char c, unsigned int from = 0) const { size_t p = s.find(c, from); return p == std::string::npos ? -1 : (int)p; }
  int indexOf(const String& t, unsigned int from = 0) const { size_t p = s.find(t.s, from); return p == std::string::npos ? -1 : (int)p; }
  String substring(unsigned int from, unsigned int to = 0xFFFFFFFFu) const {
    if (from >= s.size()) return String();
    if (to > s.size()) to = (unsigned int)s.size();
    return String(s.substr(from, to > from ? to - from : 0));
  }
  float toFloat() const { return strtof(s.c_str(), nullptr); }
  long toInt() const { return atol(s.c_str()); }
  char operator[](unsigned int i) const { return i < s.size() ? s[i] : 0; }
  String& operator+=(const String& o) { s += o.s; return *this; }
  String& operator+=(const char* o) { s += o; return *this; }
  String& operator+=(char o) { s += o; return *this; }
  String& operator+=(int o) { s += std::to_string(o); return *this; }
  bool operator==(const String& o) const { return s == o.s; }
  bool operator==(const char* o) const { return s == o; }
  bool operator!=(const String& o) const { return s != o.s; }
  bool operator!=(const char* o) const { return s != o; }
  friend String operator+(String a, const String& b) { a.s += b.s; return a; }
};

// ---------- Serial ----------
struct SerialFake {
  std::deque<char> in;
  void begin(int) {}
  int available() { return (int)in.size(); }
  void flush() {}
  int read() { if (in.empty()) return -1; char c = in.front(); in.pop_front(); return (unsigned char)c; }
  void emit(const char* t) { sim::serialOut += t; if (sim::serialEcho) fputs(t, stdout); }
  size_t write(uint8_t c) { char b[2] = { (char)c, 0 }; emit(b); return 1; }
  void print(const char* t) { emit(t); }
  void print(const String& t) { emit(t.c_str()); }
  void println(const char* t) { emit(t); emit("\n"); }
  void println(const String& t) { emit(t.c_str()); emit("\n"); }
  void println() { emit("\n"); }
  void printf(const char* fmt, ...) __attribute__((format(printf, 2, 3))) {
    char b[1024]; va_list ap; va_start(ap, fmt); vsnprintf(b, sizeof(b), fmt, ap); va_end(ap); emit(b);
  }
};
inline SerialFake Serial;

// ---------- Pins ----------
#define SIM_PIN_BL 5
#define SIM_PIN_BAT 8
#define SIM_PIN_PWR_KEY 6
#define SIM_PIN_PWR_HOLD 7
#define SIM_PIN_BTN 0
inline void pinMode(int, int) {}
inline int digitalRead(int pin) {
  if (pin == SIM_PIN_PWR_KEY) return sim::pwrKey ? LOW : HIGH;
  if (pin == SIM_PIN_BTN) return sim::bootKey ? LOW : HIGH;
  if (pin == 4) return (sim::tDown || sim::tLift || sim::tpIntStuck) ? LOW : HIGH;     // touch chip's interrupt pin
  return HIGH;
}
inline void digitalWrite(int pin, int v) {
  if (pin == SIM_PIN_PWR_HOLD) {
    sim::pwrHold = v;
    if (v == LOW && !sim::usbPower) throw SimHalt{ "power cut (battery latch released)" };
  }
}
inline uint32_t analogReadMilliVolts(int pin) {
  if (pin != SIM_PIN_BAT) return 0;
  float jitter = ((rand() % 21) - 10) / 1000.0f;     // a little ADC noise, in volts at the battery
  float v = sim::batV > 0.1f ? sim::batV + jitter : 0;
  return (uint32_t)(v / 3.0f * 0.990476f * 1000.0f);
}
inline void analogReadResolution(int) {}
inline bool ledcAttach(int, int, int) { return true; }
inline void ledcWrite(int pin, uint32_t duty) { if (pin == SIM_PIN_BL) sim::backlight = (int)duty; }

// ---------- Chip ----------
struct EspFake {
  uint64_t getEfuseMac() { return sim::mac; }
  uint32_t getFreeHeap() { return 200000; }
  [[noreturn]] void restart() { throw SimHalt{ "restart" }; }
};
inline EspFake ESP;
enum esp_reset_reason_t { ESP_RST_UNKNOWN, ESP_RST_POWERON, ESP_RST_EXT, ESP_RST_SW, ESP_RST_PANIC, ESP_RST_INT_WDT, ESP_RST_TASK_WDT,
                          ESP_RST_WDT, ESP_RST_DEEPSLEEP, ESP_RST_BROWNOUT, ESP_RST_SDIO, ESP_RST_USB };
inline esp_reset_reason_t esp_reset_reason() { return (esp_reset_reason_t)sim::resetReason; }
typedef int gpio_num_t;
namespace sim {
  inline unsigned long timerWakeUs = 0;       // light sleep: the timer wake-up that is set, 0 = none
  inline bool gpioWake = false, wakePwr = false, wakeTouch = false, extWake = false;
  inline bool holdPwr = false, holdBl = false;
  inline long lightSleeps = 0; inline unsigned long sleptMs = 0;
  inline int lastCause = 0;
}
enum esp_sleep_wakeup_cause_t { ESP_SLEEP_WAKEUP_UNDEFINED, ESP_SLEEP_WAKEUP_ALL, ESP_SLEEP_WAKEUP_EXT0, ESP_SLEEP_WAKEUP_EXT1,
                                ESP_SLEEP_WAKEUP_TIMER, ESP_SLEEP_WAKEUP_TOUCHPAD, ESP_SLEEP_WAKEUP_ULP, ESP_SLEEP_WAKEUP_GPIO };
enum gpio_int_type_t { GPIO_INTR_DISABLE, GPIO_INTR_POSEDGE, GPIO_INTR_NEGEDGE, GPIO_INTR_ANYEDGE, GPIO_INTR_LOW_LEVEL, GPIO_INTR_HIGH_LEVEL };
inline void esp_sleep_enable_ext0_wakeup(gpio_num_t, int) { sim::extWake = true; }
inline int esp_sleep_enable_timer_wakeup(uint64_t us) { sim::timerWakeUs = (unsigned long)us; return 0; }
inline int esp_sleep_enable_gpio_wakeup() { sim::gpioWake = true; return 0; }
inline int esp_sleep_disable_wakeup_source(esp_sleep_wakeup_cause_t) { sim::timerWakeUs = 0; sim::gpioWake = false; sim::extWake = false; return 0; }
inline int gpio_wakeup_enable(gpio_num_t pin, gpio_int_type_t) { if (pin == 6) sim::wakePwr = true; if (pin == 4) sim::wakeTouch = true; return 0; }
inline int gpio_wakeup_disable(gpio_num_t pin) { if (pin == 6) sim::wakePwr = false; if (pin == 4) sim::wakeTouch = false; return 0; }
inline int gpio_hold_en(gpio_num_t pin) { if (pin == 7) sim::holdPwr = true; if (pin == 5) sim::holdBl = true; return 0; }
inline int gpio_hold_dis(gpio_num_t pin) { if (pin == 7) sim::holdPwr = false; if (pin == 5) sim::holdBl = false; return 0; }
inline int gpio_sleep_sel_dis(gpio_num_t) { return 0; }
// Light sleep: wakes at once for a pressed PWR button or a finger (if those wake-ups are on), else after the timer
inline int esp_light_sleep_start() {
  sim::lightSleeps++;
  if (sim::gpioWake && ((sim::wakePwr && sim::pwrKey) || (sim::wakeTouch && (sim::tDown || sim::tLift || sim::tpIntStuck)))) {
    sim::ms += 1; sim::sleptMs += 1; sim::lastCause = ESP_SLEEP_WAKEUP_GPIO; return 0;
  }
  unsigned long d = sim::timerWakeUs ? sim::timerWakeUs / 1000 : 1000;
  sim::ms += d; sim::sleptMs += d; sim::lastCause = ESP_SLEEP_WAKEUP_TIMER; return 0;
}
inline uint32_t esp_sleep_get_wakeup_causes() { return 1UL << sim::lastCause; }
[[noreturn]] inline void esp_deep_sleep_start() {
  if (sim::timerWakeUs || sim::gpioWake) throw SimHalt{ "deep sleep WITH NAP WAKE-UPS STILL SET" };
  throw SimHalt{ "deep sleep" };
}

// ---------- Flash slots and going back after a bad update ----------
#define CONFIG_APP_ROLLBACK_ENABLE 1
#define ESP_OK 0
#define ESP_ARDUINO_VERSION_STR "sim"
struct esp_partition_t { char label[17]; };
enum esp_ota_img_states_t { ESP_OTA_IMG_NEW, ESP_OTA_IMG_PENDING_VERIFY, ESP_OTA_IMG_VALID };
inline const esp_partition_t* esp_ota_get_running_partition() { static esp_partition_t p = { "app0" }; return &p; }
inline int esp_ota_get_state_partition(const esp_partition_t*, esp_ota_img_states_t* st) { *st = sim::pendingVerify ? ESP_OTA_IMG_PENDING_VERIFY : ESP_OTA_IMG_VALID; return ESP_OK; }
inline int esp_ota_mark_app_valid_cancel_rollback() { sim::pendingVerify = false; sim::markedValid++; return ESP_OK; }

// ---------- FreeRTOS bits ----------
struct SimQueue { int waiting = 0; };
typedef SimQueue* QueueHandle_t;
typedef int BaseType_t;
#define pdTRUE 1
#define pdFALSE 0
#define portMAX_DELAY 0xFFFFFFFFu
#define pdMS_TO_TICKS(x) (x)
inline QueueHandle_t xQueueCreate(int, int) { return new SimQueue(); }
inline BaseType_t xQueueSend(QueueHandle_t, const void*, int) { sim::notes++; return pdTRUE; }
inline BaseType_t xQueueReceive(QueueHandle_t, void*, unsigned) { return pdFALSE; }
inline int uxQueueMessagesWaiting(QueueHandle_t) { return 0; }
inline BaseType_t xTaskCreatePinnedToCore(void (*)(void*), const char*, int, void*, int, void*, int) { return pdTRUE; }
inline void vTaskDelay(int) {}
inline unsigned uxTaskGetStackHighWaterMark(void*) { return 5000; }

// ---------- I2C: I/O expander, touch chip, motion sensor ----------
struct TwoWire {
  uint8_t addr = 0; std::vector<uint8_t> tx; std::deque<uint8_t> rx;
  uint16_t tpReg = 0; uint8_t imuReg = 0;
  void begin(int, int, int) {}
  void beginTransmission(uint8_t a) { addr = a; tx.clear(); }
  size_t write(uint8_t b) { tx.push_back(b); return 1; }
  uint8_t endTransmission(bool = true) {
    if (addr == 0x20) return 0;
    if (addr == 0x6B) { if (!tx.empty()) imuReg = tx[0]; return 0; }
    if (addr == 0x53) { if (tx.size() >= 2) tpReg = (uint16_t)((tx[0] << 8) | tx[1]); return 0; }
    return 2;
  }
  size_t requestFrom(uint8_t a, size_t n) {
    rx.clear();
    std::vector<uint8_t> d(n, 0);
    if (a == 0x6B) {
      if (imuReg == 0x00 && n >= 1) d[0] = 0x05;
      else if (imuReg == 0x35 && n >= 6) {
        int16_t z = (int16_t)(sim::accelG * 8192.0f > 32000 ? 32000 : sim::accelG * 8192.0f);
        d[4] = (uint8_t)(z & 0xFF); d[5] = (uint8_t)((z >> 8) & 0xFF);
        int16_t x = (int16_t)(sim::accelX * 8192.0f);
        d[0] = (uint8_t)(x & 0xFF); d[1] = (uint8_t)((x >> 8) & 0xFF);
      }
    } else if (a == 0x53) {
      bool event = sim::tDown || sim::tLift;
      if (tpReg == 0x2000 && sim::tMute > 0) { sim::tMute--; event = false; }
      if (tpReg == 0x2000 && n >= 4) { d[0] = event ? 0x01 : 0x00; d[1] = 0x08; d[2] = event ? 10 : 0; d[3] = 0; }
      else if (tpReg == 0x0003 && n >= 10) {
        d[4] = 1; d[5] = (uint8_t)(sim::tX & 0xFF); d[6] = (uint8_t)(sim::tY & 0xFF);
        d[7] = (uint8_t)(((sim::tX >> 8) << 4) | ((sim::tY >> 8) & 0x0F));
        d[8] = sim::tDown ? 50 : 0;
        if (!sim::tDown) sim::tLift = false;
      } else if (tpReg == 0xFC02 && n >= 8) { d[5] = 0x82; }
    } else return 0;
    for (uint8_t b : d) rx.push_back(b);
    return n;
  }
  int available() { return (int)rx.size(); }
  int read() { if (rx.empty()) return -1; uint8_t b = rx.front(); rx.pop_front(); return b; }
};
inline TwoWire Wire;

// ---------- Settings that survive a restart ----------
namespace sim {
  inline std::map<std::string, std::string> nvs;
  inline void nvsSave() {
    std::ofstream f(dir + "/prefs.txt", std::ios::binary | std::ios::trunc);
    for (auto& kv : nvs) { f << kv.first << '\t'; for (char c : kv.second) { if (c == '\n') f << "\\n"; else if (c == '\\') f << "\\\\"; else f << c; } f << '\n'; }
  }
  inline void nvsLoad() {
    nvs.clear();
    std::ifstream f(dir + "/prefs.txt", std::ios::binary);
    std::string line;
    while (std::getline(f, line)) {
      size_t t = line.find('\t'); if (t == std::string::npos) continue;
      std::string v; for (size_t i = t + 1; i < line.size(); i++) { if (line[i] == '\\' && i + 1 < line.size()) { i++; v += line[i] == 'n' ? '\n' : line[i]; } else v += line[i]; }
      nvs[line.substr(0, t)] = v;
    }
  }
}
class Preferences {
  void put(const char* k, const std::string& v) { sim::nvs[k] = v; sim::nvsSave(); }
  bool has(const char* k) { return sim::nvs.count(k) > 0; }
 public:
  bool begin(const char*, bool) { return true; }
  bool clear() { sim::nvs.clear(); sim::nvsSave(); return true; }
  bool remove(const char* k) { sim::nvs.erase(k); sim::nvsSave(); return true; }
  bool isKey(const char* k) { return has(k); }
  size_t putFloat(const char* k, float v) { char b[40]; snprintf(b, sizeof(b), "%.9g", (double)v); put(k, b); return 4; }
  float getFloat(const char* k, float d = 0) { return has(k) ? strtof(sim::nvs[k].c_str(), nullptr) : d; }
  size_t putUChar(const char* k, uint8_t v) { put(k, std::to_string(v)); return 1; }
  uint8_t getUChar(const char* k, uint8_t d = 0) { return has(k) ? (uint8_t)atoi(sim::nvs[k].c_str()) : d; }
  size_t putBool(const char* k, bool v) { put(k, v ? "1" : "0"); return 1; }
  bool getBool(const char* k, bool d = false) { return has(k) ? sim::nvs[k] == "1" : d; }
  size_t putUShort(const char* k, uint16_t v) { put(k, std::to_string(v)); return 2; }
  uint16_t getUShort(const char* k, uint16_t d = 0) { return has(k) ? (uint16_t)atoi(sim::nvs[k].c_str()) : d; }
  size_t putShort(const char* k, int16_t v) { put(k, std::to_string(v)); return 2; }
  int16_t getShort(const char* k, int16_t d = 0) { return has(k) ? (int16_t)atoi(sim::nvs[k].c_str()) : d; }
  size_t putULong(const char* k, uint32_t v) { put(k, std::to_string(v)); return 4; }
  uint32_t getULong(const char* k, uint32_t d = 0) { return has(k) ? (uint32_t)strtoul(sim::nvs[k].c_str(), nullptr, 10) : d; }
  size_t putLong(const char* k, int32_t v) { put(k, std::to_string(v)); return 4; }
  int32_t getLong(const char* k, int32_t d = 0) { return has(k) ? (int32_t)atol(sim::nvs[k].c_str()) : d; }
  size_t putString(const char* k, const String& v) { put(k, v.s); return v.s.size(); }
  String getString(const char* k, const String& d = String()) { return has(k) ? String(sim::nvs[k]) : d; }
  // Bytes are kept as hex so the settings file stays text
  size_t freeEntries() { return sim::nvsFree; }
  size_t putBytes(const char* k, const void* v, size_t n) {
    if (sim::nvsFailBytes) return 0;
    static const char* hx = "0123456789abcdef"; std::string h; const uint8_t* b = (const uint8_t*)v;
    for (size_t i = 0; i < n; i++) { h += hx[b[i] >> 4]; h += hx[b[i] & 15]; }
    put(k, h); return n;
  }
  size_t getBytesLength(const char* k) { return has(k) ? sim::nvs[k].size() / 2 : 0; }
  size_t getBytes(const char* k, void* buf, size_t max) {
    if (!has(k)) return 0;
    const std::string& h = sim::nvs[k]; size_t n = h.size() / 2; if (n > max) return 0;
    for (size_t i = 0; i < n; i++) ((uint8_t*)buf)[i] = (uint8_t)strtoul(h.substr(i * 2, 2).c_str(), nullptr, 16);
    return n;
  }
};

// ---------- The storage area (FFat) ----------
#define FILE_READ "r"
#define FILE_APPEND "a"
#define FILE_WRITE "w"
namespace sim {
  inline std::map<std::string, std::string> files;
  inline std::string fpath(const std::string& p) { std::string q = p; for (char& c : q) if (c == '/') c = '_'; return dir + "/fat" + q; }
  inline void fileSave(const std::string& p) { std::ofstream f(fpath(p), std::ios::binary | std::ios::trunc); f << files[p]; }
  inline void filesLoad() {
    files.clear();
    DIR* d = opendir(dir.c_str()); if (!d) return;
    while (dirent* e = readdir(d)) {
      std::string n = e->d_name;
      if (n.rfind("fat_", 0) != 0) continue;
      std::ifstream f(dir + "/" + n, std::ios::binary); std::stringstream ss; ss << f.rdbuf();
      files["/" + n.substr(4)] = ss.str();
    }
    closedir(d);
  }
}
class File {
 public:
  std::string path; bool ok = false; size_t pos = 0;
  File() {}
  File(const std::string& p, bool o) : path(p), ok(o) {}
  operator bool() const { return ok; }
  size_t size() { return ok ? sim::files[path].size() : 0; }
  size_t print(const char* t) { if (!ok) return 0; sim::files[path] += t; return strlen(t); }
  int available() { return ok ? (int)(sim::files[path].size() - pos) : 0; }
  int read() { if (!ok || pos >= sim::files[path].size()) return -1; return (unsigned char)sim::files[path][pos++]; }
  void close() { if (ok) sim::fileSave(path); ok = false; }
};
struct FFatFake {
  bool begin(bool = false) { return true; }
  bool exists(const char* p) { return sim::files.count(p) > 0; }
  File open(const char* p, const char* mode) {
    if (mode[0] == 'r') return File(p, exists(p));
    if (mode[0] == 'w') sim::files[p] = "";
    if (!exists(p)) sim::files[p] = "";
    return File(p, true);
  }
  bool remove(const char* p) { if (!exists(p)) return false; sim::files.erase(p); ::remove(sim::fpath(p).c_str()); return true; }
  bool rename(const char* a, const char* b) {
    if (!exists(a)) return false;
    sim::files[b] = sim::files[a]; sim::files.erase(a); ::remove(sim::fpath(a).c_str()); sim::fileSave(b); return true;
  }
};
inline FFatFake FFat;

// ---------- WiFi, the setup portal, and HTTP ----------
#define WL_CONNECTED 3
#define WL_DISCONNECTED 6
#define WIFI_OFF 0
#define WIFI_STA 1
struct WiFiFake {
  bool on = false;
  void mode(int m) { on = (m != WIFI_OFF); if (!on) sim::wifiConnected = false; }
  void begin() { if (sim::wifiSaved && sim::wifiInRange) sim::wifiConnected = true; }
  int status() { return (on && sim::wifiConnected) ? WL_CONNECTED : WL_DISCONNECTED; }
  bool disconnect(bool = false, bool erase = false) { sim::wifiConnected = false; if (erase) { sim::wifiSaved = false; sim::wifiErased++; } return true; }
};
inline WiFiFake WiFi;

struct WM_WebServer {
  std::map<std::string, std::string> args;
  bool hasArg(const char* k) { return args.count(k) > 0; }
  String arg(const char* k) { return String(args[k]); }
};
class WiFiManagerParameter {
 public:
  std::string id, val; const char* custom = nullptr;
  WiFiManagerParameter() {}
  WiFiManagerParameter(const char* customHtml) : custom(customHtml) {}
  WiFiManagerParameter(const char* i, const char*, const char* def, int) : id(i), val(def ? def : "") {}
  const char* getValue() const { return val.c_str(); }
  void setValue(const char* v, int) { val = v ? v : ""; }
};
class WiFiManager {
  std::vector<WiFiManagerParameter*> params;
  std::function<void(WiFiManager*)> apCb; std::function<void()> saveCb;
  bool portalEnabled = true; int portalTimeout = 180;
 public:
  std::unique_ptr<WM_WebServer> server;
  bool addParameter(WiFiManagerParameter* p) { params.push_back(p); return true; }
  void setTitle(const char*) {}
  void setAPCallback(std::function<void(WiFiManager*)> f) { apCb = f; }
  void setSaveParamsCallback(std::function<void()> f) { saveCb = f; }
  void setConfigPortalTimeout(int s) { portalTimeout = s; }
  void setConnectTimeout(int) {}
  void setEnableConfigPortal(bool e) { portalEnabled = e; }
  bool getWiFiIsSaved() { return sim::wifiSaved; }
  bool autoConnect(const char* name, const char* pass = nullptr) {
    WiFi.on = true;
    if (sim::wifiSaved && sim::wifiInRange) { delay(1500); sim::wifiConnected = true; return true; }
    if (sim::wifiSaved) delay(20000);
    if (!portalEnabled) return false;
    return startConfigPortal(name, pass);
  }
  bool startConfigPortal(const char* name, const char* pass = nullptr) {
    WiFi.on = true;
    sim::portalsShown++; sim::portalName = name ? name : "";
    sim::portalPass = pass ? pass : "";
    if (sim::portalPass.size() && (sim::portalPass.size() < 8 || sim::portalPass.size() > 63)) sim::portalPass = "";   // (the real library ignores a password it cannot use, and opens the network without one)
    sim::texts.clear();
    if (apCb) apCb(this);
    sim::portalScreen.clear(); for (auto& d : sim::texts) sim::portalScreen.push_back(d.t);
    if (!sim::portalUser) { delay((unsigned long)portalTimeout * 1000UL); return false; }
    delay(40000);                                    // someone fills in the page
    for (auto* p : params) { if (p->id == "city") p->val = sim::portalCity; if (p->id == "owner") p->val = sim::portalOwner; if (p->id == "bday") p->val = sim::portalBday; if (p->id == "pname") p->val = sim::portalPetName; }
    server.reset(new WM_WebServer());
    server->args["scene"] = std::to_string(sim::portalScene);
    server->args["pet"] = std::to_string(sim::portalPet);
    if (sim::portalTalkBox) server->args["talkbox"] = "1";                       // (the hidden field that says the box was on the page)
    if (sim::portalTalkBox && sim::portalTalk) server->args["talk"] = "1";       // a tick box that is not ticked is left out of what the page sends
    if (saveCb) saveCb();
    server.reset();
    sim::wifiSaved = true; sim::wifiConnected = sim::wifiInRange;
    return sim::wifiConnected;
  }
  void resetSettings() { WiFi.on = true; delay(500); WiFi.disconnect(true, true); }
};

class Stream { public: virtual ~Stream() {} };
class WiFiClient : public Stream { public: virtual ~WiFiClient() {} };
class WiFiClientSecure : public WiFiClient {
 public:
  bool checked = false;
  void setCACertBundle(const uint8_t*, size_t) { checked = true; }
  void setInsecure() {}
  void setHandshakeTimeout(int) {}
  int lastError(char* buf, size_t n) { snprintf(buf, n, "simulated handshake failure"); return -1; }
};
class HTTPClient {
  std::string url, body; bool checked = false; long binSize = -1; WiFiClient stream;
 public:
  void setConnectTimeout(int) {}
  void setTimeout(int) {}
  bool begin(WiFiClient& c, const String& u) {
    url = u.s; binSize = -1;
    WiFiClientSecure* s = dynamic_cast<WiFiClientSecure*>(&c);
    checked = s && s->checked;
    return true;
  }
  int GET() {
    sim::urls.push_back(url);
    if (checked) sim::checkedUrls.push_back(url);
    bool secure = url.rfind("https://", 0) == 0;
    delay(secure ? 900 : 300);
    if (!sim::wifiConnected) return -1;
    if (secure ? !sim::httpsWorks : !sim::plainWorks) { delay(4000); return -1; }
    if (checked && (!sim::certOk || (sim::certBad.size() && url.find(sim::certBad) != std::string::npos))) { delay(1500); return -1; }
    if (url.find("/ota/manifest.json") != std::string::npos) {
      if (sim::otaManifest.empty()) return 404;
      body = sim::otaManifest; return 200;
    }
    if (url.find("/ota/firmware-") != std::string::npos) { body.clear(); binSize = sim::otaBinSize; return 200; }
    char b[700];
    if (url.find("geocoding-api") != std::string::npos) {
      snprintf(b, sizeof(b), "{\"results\":[{\"id\":1,\"name\":\"Testville\",\"latitude\":%s,\"longitude\":%s,\"admin1\":\"%s\"}]}", sim::geoLat.c_str(), sim::geoLon.c_str(), sim::wxRegion.c_str());
    } else if (url.size() >= 6 && url.compare(url.size() - 6, 6, "/where") == 0) {      // the relay's rough place (v0.11.19)
      if (!sim::whereWorks) return 404;
      snprintf(b, sizeof(b), "ok\np 40.0 -100.0 %s\n", sim::wxRegion.c_str());
    } else if (url.find("api.open-meteo.com") != std::string::npos) {
      snprintf(b, sizeof(b), "{\"latitude\":40.0,\"longitude\":-100.0,\"utc_offset_seconds\":%ld,\"timezone\":\"Etc/GMT+7\","
               "\"current_units\":{\"temperature_2m\":\"F\"},\"current\":{\"time\":\"2026-12-05T19:00\",\"interval\":900,"
               "\"temperature_2m\":%.1f,\"weather_code\":%d,\"wind_speed_10m\":%.1f,\"wind_gusts_10m\":%.1f}}",
               sim::wxUtcOff, (double)sim::wxTemp, sim::wxCode, (double)sim::wxWind, (double)sim::wxGust);
    } else if (url.find("githubusercontent.com") != std::string::npos || url.find("github.com") != std::string::npos) {
      snprintf(b, sizeof(b), "# Companion Tamagotchi\nA tiny creature.\n");
    } else return 404;
    body = b;
    return 200;
  }
  void addHeader(const String&, const String&) {}
  int POST(const String& b) {
    sim::urls.push_back(url);
    if (checked) sim::checkedUrls.push_back(url);
    delay(url.rfind("https://", 0) == 0 ? 900 : 300);
    if (!sim::wifiConnected) return -1;
    if (!sim::httpsWorks || (checked && (!sim::certOk || (sim::certBad.size() && url.find(sim::certBad) != std::string::npos)))) { delay(1500); return -1; }
    sim::relayPosts.push_back(b.s);
    if (!sim::relay) return 404;
    body.clear();
    return sim::relay(url, b.s, body);
  }
  String getString() { return String(body); }
  int getSize() { return binSize >= 0 ? (int)binSize : (int)body.size(); }
  WiFiClient* getStreamPtr() { return &stream; }
  void end() {}
};

// ---------- Writing a new version into the spare flash slot ----------
struct UpdateFake {
  size_t size = 0; std::string md5, err; std::function<void(size_t, size_t)> cb;
  bool begin(size_t s) { if (sim::otaBeginFails) { err = "Not Enough Space"; return false; } size = s; err = ""; return true; }
  bool setMD5(const char* m) { md5 = m; return true; }
  UpdateFake& onProgress(std::function<void(size_t, size_t)> f) { cb = f; return *this; }
  size_t writeStream(Stream&) {
    size_t deliver = sim::otaDeliver < 0 ? size : std::min(size, (size_t)sim::otaDeliver);
    for (size_t done = 0; done < deliver; done += 4096) { delay(20); if (cb) cb(done, size); }
    if (cb) cb(deliver, size);
    if (deliver < size) { delay(2000); err = "Stream Read Timeout"; }
    return deliver;
  }
  bool end(bool = false) { if (md5 != sim::otaMd5) { err = "MD5 Check Failed"; return false; } sim::otaInstalled++; return true; }
  void abort() {}
  const char* errorString() { return err.c_str(); }
};
inline UpdateFake Update;

// ---------- Microphone and speaker ----------
#define I2S_MODE_STD 0
#define I2S_DATA_BIT_WIDTH_32BIT 32
#define I2S_DATA_BIT_WIDTH_16BIT 16
#define I2S_SLOT_MODE_STEREO 2
class I2SClass {
 public:
  void setPins(int, int, int, int = -1) {}
  bool begin(int, int, int, int) { return true; }
  size_t readBytes(char* buf, size_t n) {
    if (sim::micWaitMs) delay(sim::micWaitMs);
    int32_t* p = (int32_t*)buf; size_t cnt = n / 4;
    float rms = sim::micLevel <= 0 ? 0 : powf(10.0f, (sim::micLevel * 55.0f + 30.0f) / 20.0f) - 1.0f;
    for (size_t i = 0; i < cnt; i++) { int32_t v = (int32_t)rms << 14; p[i] = ((i / 2) % 2) ? v : -v; }
    return n;
  }
  size_t write(const uint8_t*, size_t n) { return n; }
};

// ---------- The screen driver ----------
#define GFX_NOT_DEFINED -1
class Arduino_DataBus { public: virtual ~Arduino_DataBus() {} };
class Arduino_ESP32QSPI : public Arduino_DataBus { public: Arduino_ESP32QSPI(int, int, int, int, int, int) {} };
namespace sim {
  inline void glassFault(const char* why) { glassFaults++; if (glassWhy.empty()) glassWhy = why; }
  // n dots into the open window, handed over either as numbers (host) or as the bytes that go down the wire, high byte first
  inline void glassRun(uint32_t n, const uint16_t* host, const uint8_t* wire) {
    gwCallsNow++;
    if (gwAt < 0) { glassFault("dots sent with no window open"); return; }
    long room = (long)gwW * gwH - gwAt;
    if ((long)n > room) { glassFault("more dots sent than the window holds"); n = (uint32_t)room; }
    auto at = [&](uint32_t i) -> uint16_t { return host ? host[i] : (uint16_t)((wire[2 * i] << 8) | wire[2 * i + 1]); };
    for (uint32_t i = (uint32_t)((7 - gwAt % 7) % 7); i < n; i += 7) gwSum += at(i);   // every seventh dot of the picture: touches the whole of what was handed over, so a bad buffer is caught
    if (n) { (void)at(0); (void)at(n - 1); }
    if (glassOn) {
      if (glass.size() != 412u * 412u) glass.assign(412u * 412u, 0);
      for (uint32_t i = 0; i < n; i++) { long k = gwAt + (long)i; glass[(size_t)(gwY + k / gwW) * 412u + (size_t)(gwX + k % gwW)] = at(i); }
    }
    gwAt += (long)n;
  }
}
class Arduino_GFX {
 public:
  virtual ~Arduino_GFX() {}
  bool begin(int32_t = 0) { return true; }
  void invertDisplay(bool) {}
  virtual void startWrite() { if (sim::gwWriting) sim::glassFault("a write started before the last was ended"); sim::gwWriting = true; sim::gwCallsNow = 0; }
  virtual void endWrite() {
    if (!sim::gwWriting) sim::glassFault("a write ended that was never started");
    if (sim::gwAt >= 0) {
      if (sim::gwAt != (long)sim::gwW * sim::gwH) sim::glassFault("a window left before it was full");
      else if (sim::gwW == 412 && sim::gwH == 412) { sim::frameSum = sim::gwSum; sim::frames++; sim::gwCalls = sim::gwCallsNow; }
      else { sim::bands++; sim::bandRows += sim::gwH; }
      if (sim::gwX != 0 || sim::gwW != 412) sim::narrow++;
    }
    sim::gwAt = -1; sim::gwWriting = false;
  }
  virtual void draw16bitRGBBitmap(int, int, uint16_t*, int, int) {}
};
class Arduino_TFT : public Arduino_GFX {
 public:
  void writeAddrWindow(int16_t x, int16_t y, uint16_t w, uint16_t h) {
    if (!sim::gwWriting) sim::glassFault("a window opened outside a write");
    if (sim::gwAt >= 0 && sim::gwAt != (long)sim::gwW * sim::gwH) sim::glassFault("a new window before the last was full");
    if (x < 0 || y < 0 || w == 0 || h == 0 || x + w > 412 || y + h > 412) { sim::glassFault("a window that is not on the glass"); sim::gwAt = -1; return; }
    if (x % 4 || (x + w) % 4) sim::glassFault("this screen takes its columns in fours");
    sim::gwX = x; sim::gwY = y; sim::gwW = w; sim::gwH = h; sim::gwAt = 0; sim::gwSum = 0;
  }
  void writePixels(uint16_t* data, uint32_t n) { sim::glassRun(n, data, nullptr); }
  void writeBytes(uint8_t* data, uint32_t n) { if (n & 1) sim::glassFault("half a dot sent"); sim::glassRun(n / 2, nullptr, data); }
  void draw16bitRGBBitmap(int x, int y, uint16_t* buf, int w, int h) override {
    startWrite(); writeAddrWindow((int16_t)x, (int16_t)y, (uint16_t)w, (uint16_t)h); writePixels(buf, (uint32_t)w * (uint32_t)h); endWrite();
  }
};
class Arduino_SPD2010 : public Arduino_TFT { public: Arduino_SPD2010(Arduino_DataBus*, int) {} };

// ---------- The in-memory canvas (a small software renderer standing in for LovyanGFX) ----------
// Text is the exception: it is drawn with the library's own letters. real_fonts.h holds the five fonts the
// firmware uses (fonts::Font0, Font2, Font4, FreeSansBold9pt7b, FreeSansBold12pt7b), dumped from the real
// library, and textWidth() and drawString() below follow the library's own layout rules, so a piece of text
// is as wide here as on the board and lights the same dots. test/fonts/ has the dump and the comparison.
#include "real_fonts.h"
#define TFT_WHITE 0xFFFF
#define TFT_BLACK 0x0000
enum textdatum_t { top_left, middle_center, middle_left, middle_right };

class LGFX_Sprite {
  uint16_t* buf = nullptr; int W = 0, H = 0;
  const lgfx::IFont* font = &fonts::Font0; uint16_t textCol = 0xFFFF; int datum = top_left;
  inline void px(int x, int y, uint16_t c) { if (x >= 0 && y >= 0 && x < W && y < H) { buf[y * W + x] = (uint16_t)((c >> 8) | (c << 8)); sim::dotsPainted++; } }
 public:
  void setColorDepth(int) {}
  void setPsram(bool) {}
  void* createSprite(int w, int h) { W = w; H = h; buf = (uint16_t*)calloc((size_t)w * h, 2); return buf; }
  uint16_t color565(uint8_t r, uint8_t g, uint8_t b) { return (uint16_t)(((r >> 3) << 11) | ((g >> 2) << 5) | (b >> 3)); }
  void fillScreen(uint16_t c) { fillRect(0, 0, W, H, c); }
  void drawPixel(int x, int y, uint16_t c) { px(x, y, c); }
  void fillRect(int x, int y, int w, int h, uint16_t c) {
    if (w < 0) { x += w; w = -w; }
    if (h < 0) { y += h; h = -h; }
    int x0 = std::max(x, 0), y0 = std::max(y, 0), x1 = std::min(x + w, W), y1 = std::min(y + h, H);
    for (int j = y0; j < y1; j++) for (int i = x0; i < x1; i++) px(i, j, c);
  }
  void drawFastVLine(int x, int y, int h, uint16_t c) { fillRect(x, y, 1, h, c); }
  void drawFastHLine(int x, int y, int w, uint16_t c) { fillRect(x, y, w, 1, c); }
  void fillEllipse(int cx, int cy, int rx, int ry, uint16_t c) {
    if (rx < 0 || ry < 0) return;
    for (int dy = -ry; dy <= ry; dy++) {
      float t = ry ? (float)dy / ry : 0;
      int hw = (int)lroundf(rx * sqrtf(std::max(0.0f, 1 - t * t)));
      fillRect(cx - hw, cy + dy, hw * 2 + 1, 1, c);
    }
  }
  void fillCircle(int cx, int cy, int r, uint16_t c) { fillEllipse(cx, cy, r, r, c); }
  void drawCircle(int cx, int cy, int r, uint16_t c) {
    for (int a = 0; a < 360; a += 2) px(cx + (int)lroundf(cosf(a * 0.0174533f) * r), cy + (int)lroundf(sinf(a * 0.0174533f) * r), c);
  }
  void fillRoundRect(int x, int y, int w, int h, int r, uint16_t c) {
    if (w <= 0 || h <= 0) return;
    if (r > w / 2) r = w / 2;
    if (r > h / 2) r = h / 2;
    for (int j = 0; j < h; j++) {
      int inset = 0;
      int dj = j < r ? r - j : (j >= h - r ? j - (h - r - 1) : 0);
      if (dj > 0 && r > 0) inset = r - (int)lroundf(sqrtf((float)std::max(0, r * r - dj * dj)));
      fillRect(x + inset, y + j, w - inset * 2, 1, c);
    }
  }
  void drawLine(int x0, int y0, int x1, int y1, uint16_t c) {
    int dx = abs(x1 - x0), dy = -abs(y1 - y0), sx = x0 < x1 ? 1 : -1, sy = y0 < y1 ? 1 : -1, err = dx + dy;
    for (int guard = 0; guard < 4000; guard++) {
      px(x0, y0, c);
      if (x0 == x1 && y0 == y1) break;
      int e2 = 2 * err;
      if (e2 >= dy) { err += dy; x0 += sx; }
      if (e2 <= dx) { err += dx; y0 += sy; }
    }
  }
  void fillTriangle(int x0, int y0, int x1, int y1, int x2, int y2, uint16_t c) {
    int minY = std::max(0, std::min(y0, std::min(y1, y2))), maxY = std::min(H - 1, std::max(y0, std::max(y1, y2)));
    for (int y = minY; y <= maxY; y++) {
      float lo = 1e9f, hi = -1e9f;
      auto edge = [&](int ax, int ay, int bx, int by) {
        if (ay == by) { if (y == ay) { lo = std::min(lo, (float)std::min(ax, bx)); hi = std::max(hi, (float)std::max(ax, bx)); } return; }
        if ((y < std::min(ay, by)) || (y > std::max(ay, by))) return;
        float x = ax + (float)(bx - ax) * (y - ay) / (float)(by - ay);
        lo = std::min(lo, x); hi = std::max(hi, x);
      };
      edge(x0, y0, x1, y1); edge(x1, y1, x2, y2); edge(x2, y2, x0, y0);
      if (hi >= lo) fillRect((int)lroundf(lo), y, (int)lroundf(hi) - (int)lroundf(lo) + 1, 1, c);
    }
  }
  void fillArc(int cx, int cy, int r0, int r1, float a0, float a1, uint16_t c) {
    int ro = std::max(r0, r1), ri = std::min(r0, r1);
    for (int dy = -ro; dy <= ro; dy++) for (int dx = -ro; dx <= ro; dx++) {
      float d = sqrtf((float)(dx * dx + dy * dy));
      if (d > ro || d < ri) continue;
      float a = atan2f((float)dy, (float)dx) * 57.29578f; if (a < 0) a += 360;
      if (a >= a0 && a <= a1) px(cx + dx, cy + dy, c);
    }
  }
  void setFont(const lgfx::IFont* f) { font = f; }
  void setTextDatum(int d) { datum = d; }
  void setTextColor(uint16_t c) { textCol = c; }
  // One letter of the text at p, which is moved past it. Letters the fonts do not have (anything outside plain
  // ASCII: an accented letter arrives as a UTF-8 sequence and counts as one) get the font's stand-in.
  static const lgfx::Glyph* nextGlyph(const lgfx::IFont* f, const unsigned char*& p) {
    while (*p && *p < 0x20) p++;                          // the library skips control characters
    if (!*p) return nullptr;
    unsigned c = *p++;
    if (c >= 0xC0) { while ((*p & 0xC0) == 0x80) p++; sim::oddLetters++; return &f->g[95]; }
    if (c > 126) { sim::oddLetters++; return &f->g[95]; }
    return &f->g[c - 32];
  }
  int textWidth(const char* t) {                         // LGFXBase::text_width at size 1
    if (!t) return 0;
    int left = 0, right = 0;
    const unsigned char* p = (const unsigned char*)t;
    while (const lgfx::Glyph* g = nextGlyph(font, p)) {
      if (left == 0 && right == 0 && g->xoff < 0) left = right = -g->xoff;
      right = left + std::max<int>(g->adv, g->width + g->xoff);
      left += g->adv;
    }
    return right;
  }
  int fontHeight() { return font->h; }
  void drawString(const char* t, int x, int y) {         // LGFXBase::draw_string at size 1, no background
    if (!t) return;
    int w = textWidth(t), h = font->h, sumX = 0;
    const unsigned char* p = (const unsigned char*)t;
    if (const lgfx::Glyph* g = nextGlyph(font, p)) { if (g->xoff < 0) sumX = -g->xoff; }
    if (datum != top_left) y -= h >> 1;
    if (datum == middle_center) x -= w >> 1;
    else if (datum == middle_right) x -= w;
    int ix0 = 1 << 20, iy0 = 1 << 20, ix1 = -(1 << 20), iy1 = -(1 << 20);   // the dots actually lit (may be none)
    p = (const unsigned char*)t;
    while (const lgfx::Glyph* g = nextGlyph(font, p)) {
      int gx = x + sumX + g->bx, gy = y + g->by;
      const uint32_t* rows = font->rows + g->row;
      for (int r = 0; r < g->bh; r++) for (int c = 0; c < g->bw; c++) if (rows[r] >> c & 1) {
        px(gx + c, gy + r, textCol);
        ix0 = std::min(ix0, gx + c); ix1 = std::max(ix1, gx + c); iy0 = std::min(iy0, gy + r); iy1 = std::max(iy1, gy + r);
      }
      sumX += g->adv;
    }
    if (sim::texts.size() > 400) sim::texts.erase(sim::texts.begin(), sim::texts.begin() + 200);
    sim::texts.push_back({ t, x, y, w, h, font->name, ix0, iy0, ix1, iy1 });
  }
};
