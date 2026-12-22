// ============================================================
// VAZ 2105 Dashboard - Wokwi Test (с тахометром)
// ESP32-S3 + 4x Potentiometer + программная имитация RPM
// ============================================================

const int PIN_TEMP = 4;
const int PIN_OIL  = 5;
const int PIN_FUEL = 6;
const int PIN_RPM_SET = 7;   // потенциометр задания оборотов

const float R_PULLUP_TEMP = 2200.0;
const float R_PULLUP_OIL  = 1000.0;
const float R_PULLUP_FUEL = 1000.0;

const float VREF = 3.3;
const int ADC_MAX = 4095;

unsigned long lastTime = 0;

float voltageToResistance(float voltage, float rPullup) {
  if (voltage >= VREF - 0.01) return 999999.0;
  return rPullup * voltage / (VREF - voltage);
}

float resistanceToTemp(float r) {
  const float R25 = 2200.0;
  const float B = 3900.0;
  const float T25 = 298.15;
  if (r <= 0) return -999.0;
  float invT = (1.0 / T25) + (1.0 / B) * log(r / R25);
  float tempK = 1.0 / invT;
  return tempK - 273.15;
}

float resistanceToOilPressure(float r) {
  const float R_Table[] = {305.0, 118.0, 68.0, 8.0};
  const float P_Table[] = {0.0,   4.0,   6.0,  8.0};
  if (r >= R_Table[0]) return 0.0;
  if (r <= R_Table[3]) return 8.0;
  for (int i = 0; i < 3; i++) {
    if (r <= R_Table[i] && r >= R_Table[i+1]) {
      float t = (R_Table[i] - r) / (R_Table[i] - R_Table[i+1]);
      return P_Table[i] + t * (P_Table[i+1] - P_Table[i]);
    }
  }
  return 0.0;
}

float resistanceToFuelLevel(float r) {
  const float R_Empty = 330.0;
  const float R_Half  = 118.0;
  const float R_Full  = 7.0;
  if (r >= R_Empty) return 0.0;
  if (r <= R_Full)  return 100.0;
  if (r >= R_Half) {
    return 50.0 * (R_Empty - r) / (R_Empty - R_Half);
  } else {
    return 50.0 + 50.0 * (R_Half - r) / (R_Half - R_Full);
  }
}

void setup() {
  Serial.begin(115200);
  delay(500);
  Serial.println("BOOT");
  analogReadResolution(12);
}

void loop() {
  int adcTemp = analogRead(PIN_TEMP);
  int adcOil  = analogRead(PIN_OIL);
  int adcFuel = analogRead(PIN_FUEL);
  int adcRpmSet = analogRead(PIN_RPM_SET);

  float vTemp = (adcTemp / (float)ADC_MAX) * VREF;
  float vOil  = (adcOil  / (float)ADC_MAX) * VREF;
  float vFuel = (adcFuel / (float)ADC_MAX) * VREF;

  float rTemp = voltageToResistance(vTemp, R_PULLUP_TEMP);
  float rOil  = voltageToResistance(vOil,  R_PULLUP_OIL);
  float rFuel = voltageToResistance(vFuel, R_PULLUP_FUEL);

  float tempC   = resistanceToTemp(rTemp);
  float oilBar  = resistanceToOilPressure(rOil);
  float fuelPct = resistanceToFuelLevel(rFuel);

  // Потенциометр 0..4095 -> 0..8000 об/мин
  float rpmSet = (adcRpmSet / (float)ADC_MAX) * 8000.0;

  unsigned long now = millis();
  if (now - lastTime >= 500) {
    // Программная имитация: за 500 мс число импульсов = freq * 0.5
    // freq = rpmSet / 30 (для 4-цил. 4-тактного)
    float freqHz = rpmSet / 30.0;
    unsigned long simulatedCount = (unsigned long)(freqHz * 0.5);

    float measuredFreq = simulatedCount / 0.5;
    float rpmMeasured = (measuredFreq * 60.0) / 2.0;

    Serial.print("T="); Serial.print(tempC, 1);
    Serial.print("C | Oil="); Serial.print(oilBar, 2);
    Serial.print("bar | Fuel="); Serial.print(fuelPct, 1);
    Serial.print("% | RPM_set="); Serial.print(rpmSet, 0);
    Serial.print(" | RPM_meas="); Serial.println(rpmMeasured, 0);

    lastTime = now;
  }
}
