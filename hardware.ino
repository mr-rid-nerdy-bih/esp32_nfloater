#include <OneWire.h>
#include <DallasTemperature.h>

// --- Pin Definitions ---
const int phPin        = 34; // PH-4502C Analog Output (Po)
const int turbidityPin = 35; // Turbidity Module Analog Output (Ao)
const int tempBusPin   = 4;  // DS18B20 OneWire Data Pin

// --- Sensor Objects & Global Variables ---
OneWire oneWire(tempBusPin);
DallasTemperature tempSensors(&oneWire);

float currentPH        = 7.0;
float currentTempC     = 25.0;
float currentTurbidity = 0.0;

// pH Calibration parameters (Adjust with buffer solutions if needed)
const float neutralVoltage = 2.5; // Expected voltage at pH 7.0
const float phStep         = 0.18; // Volts per unit pH drop

void setupSensors() {
  pinMode(phPin, INPUT);
  pinMode(turbidityPin, INPUT);
  
  tempSensors.begin(); // Initialize DS18B20 probe bus
  Serial.println("[Hardware] Initialized: pH (GPIO 34), Turbidity (GPIO 35), Temp (GPIO 4)");
}

void handleRobotLogic() {
  // 1. Process PH-4502C Analog Signal
  int rawPhAdc = analogRead(phPin);
  float phVoltage = rawPhAdc * (3.3 / 4095.0);
  float calcPH = 7.0 + ((neutralVoltage - phVoltage) / phStep);
  currentPH = (currentPH * 0.9) + (calcPH * 0.1); // Exponential Moving Average Filter

  // 2. Process Turbidity Analog Signal
  int rawTurbAdc = analogRead(turbidityPin);
  currentTurbidity = rawTurbAdc * (3.3 / 4095.0); // Convert raw ADC to 0-3.3V voltage signal

  // 3. Process DS18B20 Temperature Probe (Polled once per second)
  static unsigned long lastTempRead = 0;
  if (millis() - lastTempRead > 1000) {
    lastTempRead = millis();
    tempSensors.requestTemperatures();
    float readT = tempSensors.getTempCByIndex(0);
    if (readT != DEVICE_DISCONNECTED_C) {
      currentTempC = readT;
    }
  }
}