/*
  ВАЗ-2105 — тестовая приборная панель на iPad.

  Плата поднимает Wi-Fi и отдаёт веб-интерфейс с двумя режимами:
  eDash и JZX100. Данные пока демонстрационные: speed и oilTemp = null,
  потому что этих датчиков пока нет. Остальные каналы — демо-значения;
  после сборки датчиков сюда встанет реальное чтение АЦП/тахометра.

  Библиотеки: только встроенные WiFi и WebServer.
*/

#include <WiFi.h>
#include <WebServer.h>
#include "dashboard.h"

static const char *AP_SSID = "VAZ_DASH";
static const char *AP_PASS = "12345678";

WebServer server(80);

// --- Тахометр: импульсы с PC817 на GPIO8, считаем падающие фронты ---
static const int PIN_RPM = 8;
volatile unsigned long rpmLastPulseUs = 0;
volatile unsigned long rpmPeriods[4] = {0, 0, 0, 0};
volatile uint8_t rpmPeriodIndex = 0;
volatile uint8_t rpmPeriodCount = 0;
volatile bool rpmHavePulse = false;

void IRAM_ATTR onRpmPulse() {
  unsigned long now = micros();
  if (rpmHavePulse) {
    unsigned long period = now - rpmLastPulseUs;
    if (period >= 2000UL && period <= 200000UL) {
      rpmPeriods[rpmPeriodIndex] = period;
      rpmPeriodIndex = (rpmPeriodIndex + 1) & 3;
      if (rpmPeriodCount < 4) rpmPeriodCount++;
    }
  }
  rpmLastPulseUs = now;
  rpmHavePulse = true;
}

// 4-цилиндровый 4-тактный: 2 импульса на оборот -> RPM = 30 000 000 / период_мкс
float readRpm() {
  noInterrupts();
  unsigned long last = rpmLastPulseUs;
  bool have = rpmHavePulse;
  unsigned long periods[4] = {rpmPeriods[0], rpmPeriods[1], rpmPeriods[2], rpmPeriods[3]};
  uint8_t count = rpmPeriodCount;
  interrupts();

  if (!have) return 0.0;
  if (micros() - last > 1000000UL) {
    noInterrupts();
    rpmHavePulse = false;
    rpmPeriodCount = 0;
    rpmPeriodIndex = 0;
    interrupts();
    return 0.0;
  }
  if (count == 0) return 0.0;
  unsigned long sum = 0;
  for (uint8_t i = 0; i < count; i++) sum += periods[i];
  if (sum == 0) return 0.0;
  float avg = (float)sum / (float)count;
  return 30000000.0 / avg;
}

void logLine(const String &text) {
  Serial.println(text);   // native USB CDC
  Serial0.println(text);  // UART0 (порт UART/COM)
}

// Демо-данные для визуальной части. Позже заменим на реальные датчики.
void sendData() {
  float t = millis() / 1000.0;

  float rpm      = readRpm();              // реальный тахометр с GPIO8
  float temp     = 90.0 + 20.0 * sin(t * 0.11);
  float oilPress = 3.2 + 1.1 * sin(t * 0.17 + 2.0);
  float voltage  = 14.1 + 0.35 * sin(t * 0.09 + 0.5);
  float fuel     = 40.0 + 22.0 * sin(t * 0.05);

  String json = "{\"speed\":null";
  json += ",\"rpm\":";
  json += String(rpm, 0);
  json += ",\"temp\":";
  json += String(temp, 1);
  json += ",\"oilTemp\":null";
  json += ",\"oilPress\":";
  json += String(oilPress, 2);
  json += ",\"voltage\":";
  json += String(voltage, 2);
  json += ",\"fuel\":";
  json += String(fuel, 1);
  json += ",\"demo\":true}";

  server.sendHeader("Cache-Control", "no-store");
  server.send(200, "application/json", json);
}

void setup() {
  Serial.begin(115200);   // native USB CDC
  Serial0.begin(115200);  // UART0 (порт UART/COM)
  delay(600);
  logLine("");
  logLine("BOOT bench-test dashboard");

  WiFi.mode(WIFI_AP);
  bool ok = WiFi.softAP(AP_SSID, AP_PASS);
  logLine(String("softAP ok=") + (ok ? "1" : "0"));
  logLine(String("AP IP: ") + WiFi.softAPIP().toString());

  pinMode(PIN_RPM, INPUT_PULLUP);
  attachInterrupt(digitalPinToInterrupt(PIN_RPM), onRpmPulse, FALLING);

  server.on("/", HTTP_GET, []() {
    server.sendHeader("Cache-Control", "no-store");
    server.send_P(200, "text/html", DASHBOARD_HTML);
  });
  server.on("/data", HTTP_GET, sendData);
  server.onNotFound([]() {
    server.send(404, "text/plain", "not found");
  });
  server.begin();
  logLine("HTTP server started");
}

void loop() {
  server.handleClient();
  static unsigned long lastPrint = 0;
  if (millis() - lastPrint >= 2000) {
    lastPrint = millis();
    logLine(String("alive, AP clients=") + WiFi.softAPgetStationNum());
  }
}
