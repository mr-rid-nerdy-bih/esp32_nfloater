#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <HTTPClient.h>

// --- Network & Firebase Firestore Configuration ---
const char* ssid         = "YOUR_WIFI_SSID";
const char* password     = "YOUR_WIFI_PASSWORD";

// Your Firebase Project ID (e.g., "neutra-floater-12345")
const char* projectId    = "YOUR_FIREBASE_PROJECT_ID"; 
const char* collection   = "telemetry";

WiFiClientSecure secureClient;

unsigned long lastPublishTime = 0;
// Set to 30 seconds (30000 ms) to keep daily writes well under Firebase's free 20k/day limit
const long publishInterval = 90000; 

// Function prototypes implemented in other tabs
void setupSensors();
void handleRobotLogic();
void sendTelemetry();

void connectToWiFi() {
  if (WiFi.status() == WL_CONNECTED) return;

  Serial.print("[Wi-Fi] Connecting to: ");
  Serial.println(ssid);
  WiFi.begin(ssid, password);

  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println("\n[Wi-Fi] Connected successfully!");
  Serial.print("[Wi-Fi] IP Address: ");
  Serial.println(WiFi.localIP());
}

void setup() {
  Serial.begin(115200);
  delay(1000);

  Serial.println("\n===========================================");
  Serial.println("   NEUTRA-FLOATER: RESEARCH NODE V1.0      ");
  Serial.println("===========================================");

  setupSensors();
  connectToWiFi();

  // Disable certificate validation for development prototyping
  secureClient.setInsecure();
}

void loop() {
  if (WiFi.status() != WL_CONNECTED) {
    connectToWiFi();
  }

  handleRobotLogic(); // Continuous sensor processing and filtering

  // Non-blocking timer for telemetry dispatch
  unsigned long currentMillis = millis();
  if (currentMillis - lastPublishTime >= publishInterval || lastPublishTime == 0) {
    lastPublishTime = currentMillis;
    sendTelemetry();
  }
}