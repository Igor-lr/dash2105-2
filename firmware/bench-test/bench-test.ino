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

void logLine(const String &text) {
  Serial.println(text);   // native USB CDC
  Serial0.println(text);  // UART0 (порт UART/COM)
}

// Демо-данные для визуальной части. Позже заменим на реальные датчики.
void sendData() {
  float t = millis() / 1000.0;

  float rpm      = 4500.0 + 3000.0 * sin(t * 0.80);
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
