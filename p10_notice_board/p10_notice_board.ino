#include <Wire.h>
#include <RTClib.h>
#include <DMD32.h>
#include "fonts/Arial_black_16.h"
#include <WiFi.h>
#include <WebServer.h>
#include <Preferences.h>

// ===== Hardware =====
#define DISPLAYS_ACROSS 2
#define DISPLAYS_DOWN   1
DMD dmd(DISPLAYS_ACROSS, DISPLAYS_DOWN);

#define SDA_PIN 25
#define SCL_PIN 26
RTC_DS3231 rtc;
bool rtcOk = false;

hw_timer_t *timer = NULL;

// ===== Wi-Fi =====
const char *ssid     = "UNIBEN_P10_DISPLAY";
const char *password = "ChangeMe-2026";   // use your own (min 8 characters)
WebServer server(80);
Preferences prefs;

// ===== Message and timing =====
const unsigned int MAX_MSG = 200;         // DMD32 marquee limit is 255 in total
String customMessage = "Welcome to Dept. of Electrical & Electronics Eng.";

const unsigned long SCROLL_MS = 40;
const unsigned long CLOCK_MS  = 5000;     // how long the live clock stays up

enum Mode { START_SCROLL, SCROLLING, CLOCK };
Mode mode = START_SCROLL;
unsigned long lastScroll = 0;
unsigned long clockStart = 0;
int shownMinute = -1;

void IRAM_ATTR triggerScan() {
  dmd.scanDisplayBySPI();
}

// Works on ESP32 Arduino core 2.x and 3.x
void startScanTimer() {
#if ESP_ARDUINO_VERSION_MAJOR >= 3
  timer = timerBegin(1000000);            // 1 MHz
  timerAttachInterrupt(timer, &triggerScan);
  timerAlarm(timer, 1000, true, 0);       // every 1 ms
#else
  timer = timerBegin(0, 80, true);
  timerAttachInterrupt(timer, &triggerScan, true);
  timerAlarmWrite(timer, 1000, true);
  timerAlarmEnable(timer);
#endif
}

// ===== Web page =====
String escapeHtml(String s) {
  s.replace("&", "&amp;");
  s.replace("<", "&lt;");
  s.replace(">", "&gt;");
  s.replace("\"", "&quot;");
  s.replace("'", "&#39;");
  return s;
}

void handleRoot() {
  String html = "<!DOCTYPE html><html><head><meta charset='utf-8'><meta name='viewport' content='width=device-width, initial-scale=1'>";
  html += "<style>body{font-family:Arial;text-align:center;margin-top:40px;background:#f4f4f4;}";
  html += "input[type=text]{width:80%;padding:12px;margin:10px 0;font-size:16px;border-radius:5px;border:1px solid #ccc;}";
  html += "input[type=submit]{padding:12px 25px;font-size:16px;background:#0056b3;color:white;border:none;border-radius:5px;}</style></head><body>";
  html += "<h2>Dot Matrix Display Control</h2>";
  html += "<p>Current Message: <b>" + escapeHtml(customMessage) + "</b></p>";
  html += "<form action='/update' method='GET'>";
  html += "<input type='text' name='msg' maxlength='" + String(MAX_MSG) + "' placeholder='Enter new notice...' required><br>";
  html += "<input type='submit' value='Update Display'></form></body></html>";
  server.send(200, "text/html", html);
}

void handleUpdate() {
  String msg = server.arg("msg");
  msg.trim();
  if (msg.length() == 0) {
    server.send(400, "text/plain", "Empty message");
    return;
  }
  if (msg.length() > MAX_MSG) msg = msg.substring(0, MAX_MSG);
  customMessage = msg;

  timerStop(timer);                       // pause scanning during the flash write
  prefs.putString("msg", customMessage);
  timerStart(timer);

  mode = START_SCROLL;
  server.sendHeader("Location", "/");
  server.send(303);
}

// ===== Display =====
void startScroll() {
  String text = customMessage;
  if (rtcOk) {
    DateTime now = rtc.now();
    char date[20];
    snprintf(date, sizeof(date), " | %02d/%02d/%04d", now.day(), now.month(), now.year());
    text += date;
  }
  dmd.clearScreen(true);
  dmd.drawMarquee(text.c_str(), text.length(), 32 * DISPLAYS_ACROSS - 1, 0);
  lastScroll = millis();
  mode = SCROLLING;
}

void drawClock() {
  DateTime now = rtc.now();
  if (now.minute() == shownMinute) return;
  shownMinute = now.minute();

  char t[6];
  snprintf(t, sizeof(t), "%02d:%02d", now.hour(), now.minute());
  dmd.clearScreen(true);
  dmd.drawString(8, 0, t, strlen(t), GRAPHICS_NORMAL);
}

// ===== Setup and loop =====
void setup() {
  Serial.begin(115200);

  Wire.begin(SDA_PIN, SCL_PIN);
  rtcOk = rtc.begin();
  if (!rtcOk) {
    Serial.println("Couldn't find DS3231 RTC! Check wiring.");
  } else if (rtc.lostPower()) {
    // Sets the compile time only if the RTC lost its time
    rtc.adjust(DateTime(F(__DATE__), F(__TIME__)));
  }

  prefs.begin("notice", false);
  customMessage = prefs.getString("msg", customMessage);

  dmd.clearScreen(true);
  dmd.selectFont(Arial_Black_16);
  startScanTimer();

  WiFi.softAP(ssid, password);
  Serial.print("Portal IP: ");
  Serial.println(WiFi.softAPIP());

  server.on("/", handleRoot);
  server.on("/update", handleUpdate);
  server.begin();
}

void loop() {
  server.handleClient();

  if (mode == START_SCROLL) {
    startScroll();
  } else if (mode == SCROLLING) {
    if (millis() - lastScroll >= SCROLL_MS) {
      lastScroll = millis();
      if (dmd.stepMarquee(-1, 0)) {
        if (rtcOk) {
          mode = CLOCK;
          clockStart = millis();
          shownMinute = -1;
        } else {
          mode = START_SCROLL;
        }
      }
    }
  } else {
    drawClock();
    if (millis() - clockStart >= CLOCK_MS) mode = START_SCROLL;
  }
}
