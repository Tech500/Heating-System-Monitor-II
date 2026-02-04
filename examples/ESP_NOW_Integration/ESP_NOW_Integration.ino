/**
 * ESP-NOW Integration Example
 * 
 * This example demonstrates how to use HeatingSystemLogger with ESP-NOW
 * communication. This is the MASTER device that receives data from slave
 * devices and logs it to Google Sheets.
 * 
 * Hardware Required:
 * - ESP32 (Master) - this device
 * - ESP32 (Slave) - temperature sensor device(s)
 * - Temperature sensors on master (MCP9808, MLX90614, etc.)
 * 
 * Setup:
 * 1. Configure slave device(s) MAC addresses below
 * 2. Update WiFi credentials
 * 3. Update GOOGLE_SCRIPT_URL
 * 4. Upload to master ESP32
 */

#include <HeatingSystemLogger.h>
#include <esp_now.h>
#include <WiFi.h>

// WiFi credentials
const char* WIFI_SSID = "YourWiFiSSID";
const char* WIFI_PASSWORD = "YourWiFiPassword";

// Google Apps Script URL
const char* GOOGLE_SCRIPT_URL = "https://script.google.com/macros/s/YOUR_SCRIPT_ID/exec";

// Create logger instance
HeatingSystemLogger logger;

// Structure to receive data from slaves (must match slave structure)
typedef struct struct_message {
  float temperature;
  float humidity;
  int sensorID;
} struct_message;

// Data storage
struct_message incomingData;
float outsideTemp = 0.0;
float insideTemp = 0.0;
float registerTemp = 0.0;
float thermostatSetting = 70.0;

// Heating system tracking
bool heatingActive = false;
unsigned long heatingStartTime = 0;
float currentElapsedMinutes = 0.0;
float dailyTotalMinutes = 0.0;

// Timing
unsigned long lastLogTime = 0;
const unsigned long LOG_INTERVAL = 300000; // Log every 5 minutes

// ESP-NOW callback when data is received
void OnDataRecv(const uint8_t * mac, const uint8_t *incomingData, int len) {
  memcpy(&incomingData, incomingData, sizeof(incomingData));
  
  Serial.print("Data received from sensor ID: ");
  Serial.println(incomingData.sensorID);
  
  // Route data based on sensor ID
  switch(incomingData.sensorID) {
    case 1: // Outside sensor
      outsideTemp = incomingData.temperature;
      Serial.println("Outside temp updated: " + String(outsideTemp));
      break;
    case 2: // Inside sensor
      insideTemp = incomingData.temperature;
      Serial.println("Inside temp updated: " + String(insideTemp));
      break;
    case 3: // Register sensor
      registerTemp = incomingData.temperature;
      Serial.println("Register temp updated: " + String(registerTemp));
      checkHeatingStatus(); // Check if heating is on/off
      break;
  }
}

void setup() {
  Serial.begin(115200);
  delay(1000);
  
  Serial.println("\n=== ESP-NOW Master with Heating Logger ===");
  
  // Initialize WiFi in Station mode
  WiFi.mode(WIFI_STA);
  
  // Initialize ESP-NOW
  if (esp_now_init() != ESP_OK) {
    Serial.println("Error initializing ESP-NOW");
    return;
  }
  
  // Register receive callback
  esp_now_register_recv_cb(OnDataRecv);
  
  Serial.println("ESP-NOW initialized");
  Serial.print("Master MAC Address: ");
  Serial.println(WiFi.macAddress());
  
  // Initialize the logger
  logger.setDebug(true);
  
  Serial.println("\nInitializing Google Sheets logger...");
  if (logger.begin(WIFI_SSID, WIFI_PASSWORD, GOOGLE_SCRIPT_URL)) {
    Serial.println("Logger initialized successfully!");
  } else {
    Serial.println("Failed to initialize logger!");
    Serial.println("Error: " + logger.getLastError());
  }
}

void loop() {
  // Update heating runtime if active
  if (heatingActive) {
    currentElapsedMinutes = (millis() - heatingStartTime) / 60000.0;
  }
  
  // Log data at regular intervals
  if (millis() - lastLogTime >= LOG_INTERVAL) {
    lastLogTime = millis();
    logDataToSheets();
  }
  
  delay(10);
}

/**
 * Check if heating system is active based on register temperature
 */
void checkHeatingStatus() {
  const float HEATING_THRESHOLD = 85.0; // Degrees F - adjust as needed
  
  if (!heatingActive && registerTemp > HEATING_THRESHOLD) {
    // Heating just turned on
    heatingActive = true;
    heatingStartTime = millis();
    currentElapsedMinutes = 0.0;
    Serial.println("Heating activated!");
    
  } else if (heatingActive && registerTemp < HEATING_THRESHOLD) {
    // Heating just turned off
    heatingActive = false;
    dailyTotalMinutes += currentElapsedMinutes;
    Serial.println("Heating deactivated. Runtime: " + String(currentElapsedMinutes) + " min");
    
    // Log immediately when heating stops
    logDataToSheets();
    currentElapsedMinutes = 0.0;
  }
}

/**
 * Log all data to Google Sheets
 */
void logDataToSheets() {
  String timestamp = getFormattedTime();
  
  Serial.println("\n--- Logging to Google Sheets ---");
  Serial.println("Outside: " + String(outsideTemp, 1) + "°F");
  Serial.println("Inside: " + String(insideTemp, 1) + "°F");
  Serial.println("Register: " + String(registerTemp, 1) + "°F");
  Serial.println("Thermostat: " + String(thermostatSetting, 1) + "°F");
  Serial.println("Heating: " + String(heatingActive ? "ON" : "OFF"));
  Serial.println("Elapsed: " + String(currentElapsedMinutes, 1) + " min");
  Serial.println("Daily Total: " + String(dailyTotalMinutes, 1) + " min");
  
  LoggerStatus status = logger.logData(
    timestamp,
    outsideTemp,
    insideTemp,
    registerTemp,
    thermostatSetting,
    currentElapsedMinutes,
    dailyTotalMinutes
  );
  
  if (status == LOGGER_SUCCESS) {
    Serial.println("✓ Data logged successfully!");
  } else {
    Serial.println("✗ Logging failed: " + logger.getLastError());
  }
}

/**
 * Get formatted timestamp
 * Note: For production, use NTP time synchronization
 */
String getFormattedTime() {
  // Simple uptime-based timestamp
  unsigned long totalSeconds = millis() / 1000;
  int hours = (totalSeconds / 3600) % 24;
  int minutes = (totalSeconds / 60) % 60;
  int seconds = totalSeconds % 60;
  
  char timeStr[20];
  sprintf(timeStr, "%02d:%02d:%02d", hours, minutes, seconds);
  return String(timeStr);
}
