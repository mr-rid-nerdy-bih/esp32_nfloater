#include <ArduinoJson.h>

// --- External Variables from hardware.ino ---
extern float currentPH;
extern float currentTempC;
extern float currentTurbidity;

// --- External Objects & Config from main.ino ---
extern WiFiClientSecure secureClient;
extern const char* projectId;
extern const char* collection;

void sendTelemetry() {
  if (WiFi.status() != WL_CONNECTED) {
    Serial.println("[Telemetry Error] Wi-Fi not connected!");
    return;
  }

  // 1. Calculate derived parameters
  float estimatedDO = 14.6 - (0.2 * currentTempC); // Derived Dissolved Oxygen estimation
  String statusMsg;

  if (currentPH < 6.0 || currentPH > 8.5 || currentTurbidity < 1.0) {
    statusMsg = "ALERT: Eco-Imbalance Detected";
  } else {
    statusMsg = "SYSTEM_NOMINAL";
  }

  // 2. Build Firestore REST API Compatible JSON
  StaticJsonDocument<512> doc;
  JsonObject fields = doc.createNestedObject("fields");

  fields["pH"]["doubleValue"]                = serialized(String(currentPH, 2));
  fields["temp_C"]["doubleValue"]            = serialized(String(currentTempC, 1));
  fields["turbidity_V"]["doubleValue"]       = serialized(String(currentTurbidity, 2));
  fields["est_dissolved_O2"]["doubleValue"]  = serialized(String(estimatedDO, 1));
  fields["rssi"]["integerValue"]             = WiFi.RSSI();
  fields["uptime_sec"]["integerValue"]       = millis() / 1000;
  fields["status"]["stringValue"]            = statusMsg;

  char jsonBuffer[512];
  serializeJson(doc, jsonBuffer);

  // 3. Construct Firestore REST URL
  String firestoreUrl = "https://firestore.googleapis.com/v1/projects/";
  firestoreUrl += projectId;
  firestoreUrl += "/databases/(default)/documents/";
  firestoreUrl += collection;

  // 4. Send HTTPS POST Request directly to Firestore
  HTTPClient http;
  http.begin(secureClient, firestoreUrl);
  http.addHeader("Content-Type", "application/json");

  Serial.println("[Telemetry -> Firestore] Sending HTTPS POST...");
  int httpResponseCode = http.POST(jsonBuffer);

  if (httpResponseCode > 0) {
    Serial.print("[Firestore] Response Code: ");
    Serial.println(httpResponseCode); // Code 200 = Success!
    if (httpResponseCode == 200) {
      Serial.println("[Firestore] Document logged successfully.");
    }
  } else {
    Serial.print("[Firestore Error] Request failed. Code: ");
    Serial.println(httpResponseCode);
    Serial.println(http.errorToString(httpResponseCode).c_str());
  }

  http.end(); // Free memory resources
}