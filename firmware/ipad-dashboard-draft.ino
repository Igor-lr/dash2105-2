#include <WiFi.h>
#include <WebServer.h>
#include <WebSocketsServer.h>
#include <TinyGPS++.h>

// --- Пины ---
const int PIN_TEMP_COOLANT = 4;
const int PIN_OIL_TEMP     = 9;
const int PIN_OIL_PRESS    = 5;
const int PIN_FUEL         = 6;
const int PIN_VOLTAGE      = 7;
const int PIN_RPM          = 8;

// --- GPS ---
TinyGPSPlus gps;
HardwareSerial GPS(1);

// --- Web ---
WebServer server(80);
WebSocketsServer webSocket(81);

// --- Тахометр ---
volatile unsigned long rpmPulses = 0;
unsigned long lastRpmTime = 0;
unsigned long lastSendTime = 0;
float currentRpm = 0;

void IRAM_ATTR onRpmPulse() {
  rpmPulses++;
}

// --- Пересчёт сопротивления ---
float voltageToResistance(float v, float rPullup) {
  if (v >= 3.29) return 999999.0;
  return rPullup * v / (3.3 - v);
}

float resistanceToTemp(float r) {
  // Упрощённая формула для NTC 1G-FE (R25=2200, B=3900)
  if (r <= 0) return -999.0;
  float invT = (1.0 / 298.15) + (1.0 / 3900.0) * log(r / 2200.0);
  return (1.0 / invT) - 273.15;
}

float resistanceToOilPressure(float r) {
  const float R[] = {305.0, 118.0, 68.0, 8.0};
  const float P[] = {0.0, 4.0, 6.0, 8.0};
  if (r >= R[0]) return 0.0;
  if (r <= R[3]) return 8.0;
  for (int i = 0; i < 3; i++) {
    if (r <= R[i] && r >= R[i+1]) {
      float t = (R[i] - r) / (R[i] - R[i+1]);
      return P[i] + t * (P[i+1] - P[i]);
    }
  }
  return 0.0;
}

float resistanceToFuel(float r) {
  const float R_Empty = 330.0, R_Half = 118.0, R_Full = 7.0;
  if (r >= R_Empty) return 0.0;
  if (r <= R_Full) return 100.0;
  if (r >= R_Half) return 50.0 * (R_Empty - r) / (R_Empty - R_Half);
  return 50.0 + 50.0 * (R_Half - r) / (R_Half - R_Full);
}

// --- HTML страница ---
const char INDEX_HTML[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html>
<head>
<meta charset="utf-8">
<meta name="apple-mobile-web-app-capable" content="yes">
<meta name="viewport" content="width=device-width, initial-scale=1">
<title>VAZ 2105</title>
<style>
body { background:#111; color:#fff; font-family: Arial; margin:0; padding:10px; }
.grid { display:flex; flex-wrap:wrap; justify-content:center; }
.card { background:#222; border-radius:12px; margin:8px; padding:16px; min-width:180px; text-align:center; }
.label { font-size:16px; color:#aaa; }
.value { font-size:42px; font-weight:bold; }
.unit { font-size:16px; color:#aaa; }
</style>
</head>
<body>
<div class="grid">
  <div class="card"><div class="label">Скорость</div><div class="value" id="speed">0</div><div class="unit">км/ч</div></div>
  <div class="card"><div class="label">Обороты</div><div class="value" id="rpm">0</div><div class="unit">об/мин</div></div>
  <div class="card"><div class="label">Темп. ОЖ</div><div class="value" id="temp">0</div><div class="unit">°C</div></div>
  <div class="card"><div class="label">Темп. масла</div><div class="value" id="oilTemp">0</div><div class="unit">°C</div></div>
  <div class="card"><div class="label">Давл. масла</div><div class="value" id="oilPress">0</div><div class="unit">бар</div></div>
  <div class="card"><div class="label">Напряжение</div><div class="value" id="voltage">0</div><div class="unit">В</div></div>
  <div class="card"><div class="label">Топливо</div><div class="value" id="fuel">0</div><div class="unit">%</div></div>
</div>
<script>
var ws = new WebSocket('ws://' + window.location.hostname + ':81');
ws.onmessage = function(event) {
  var d = JSON.parse(event.data);
  document.getElementById('speed').innerText = d.speed;
  document.getElementById('rpm').innerText = d.rpm;
  document.getElementById('temp').innerText = d.temp;
  document.getElementById('oilTemp').innerText = d.oilTemp;
  document.getElementById('oilPress').innerText = d.oilPress;
  document.getElementById('voltage').innerText = d.voltage;
  document.getElementById('fuel').innerText = d.fuel;
};
</script>
</body>
</html>
)rawliteral";

void setup() {
  Serial.begin(115200);
  analogReadResolution(12);

  pinMode(PIN_RPM, INPUT_PULLDOWN);
  attachInterrupt(digitalPinToInterrupt(PIN_RPM), onRpmPulse, RISING);

  GPS.begin(9600, SERIAL_8N1, 18, 19);

  WiFi.softAP("VAZ_DASH", "12345678");
  Serial.print("AP IP: ");
  Serial.println(WiFi.softAPIP());

  server.on("/", HTTP_GET, []() {
    server.send_P(200, "text/html", INDEX_HTML);
  });
  server.begin();
  webSocket.begin();
}

void loop() {
  server.handleClient();
  webSocket.loop();

  while (GPS.available()) gps.encode(GPS.read());

  unsigned long now = millis();

  // Тахометр раз в 500 мс
  if (now - lastRpmTime >= 500) {
    noInterrupts();
    unsigned long pulses = rpmPulses;
    rpmPulses = 0;
    interrupts();
    currentRpm = pulses * 60.0; // 4-цил. 4-тактный
    lastRpmTime = now;
  }

  // Отправка данных раз в 200 мс
  if (now - lastSendTime >= 200) {
    lastSendTime = now;

    float vTemp = analogRead(PIN_TEMP_COOLANT) / 4095.0 * 3.3;
    float vOilT = analogRead(PIN_OIL_TEMP) / 4095.0 * 3.3;
    float vOilP = analogRead(PIN_OIL_PRESS) / 4095.0 * 3.3;
    float vFuel = analogRead(PIN_FUEL) / 4095.0 * 3.3;
    float vVolt = analogRead(PIN_VOLTAGE) / 4095.0 * 3.3;

    float rTemp = voltageToResistance(vTemp, 2200.0);
    float rOilT = voltageToResistance(vOilT, 2200.0);
    float rOilP = voltageToResistance(vOilP, 1000.0);
    float rFuel = voltageToResistance(vFuel, 1000.0);

    float tempC = resistanceToTemp(rTemp);
    float oilTempC = resistanceToTemp(rOilT);
    float oilBar = resistanceToOilPressure(rOilP);
    float fuelPct = resistanceToFuel(rFuel);
    float voltage = vVolt * (100.0 + 22.0) / 22.0;

    float speed = gps.speed.isValid() ? gps.speed.kmph() : 0.0;

    String json = "{\"speed\":" + String(speed, 1) +
                  ",\"rpm\":" + String(currentRpm, 0) +
                  ",\"temp\":" + String(tempC, 1) +
                  ",\"oilTemp\":" + String(oilTempC, 1) +
                  ",\"oilPress\":" + String(oilBar, 2) +
                  ",\"voltage\":" + String(voltage, 1) +
                  ",\"fuel\":" + String(fuelPct, 1) + "}";

    webSocket.broadcastTXT(json);
  }
}
