/**
 * BasicLogging Example
 * 
 * This example demonstrates basic usage of the HeatingSystemLogger library
 * to log heating system data to Google Sheets.
 * 
 * Hardware Required:
 * - ESP32 board
 * - Temperature sensors (optional for this example)
 * 
 * Setup:
 * 1. Create a Google Sheet and deploy the Apps Script (see README.md)
 * 2. Update WiFi credentials below
 * 3. Update GOOGLE_SCRIPT_URL with your deployed script URL
 * 4. Upload and monitor Serial output
 */

#include <HeatingSystemLogger.h>

// WiFi credentials
const char* WIFI_SSID = "YourWiFiSSID";
const char* WIFI_PASSWORD = "YourWiFiPassword";

// Google Apps Script web app URL
// Get this from: Extensions > Apps Script > Deploy > Web App
const char* GOOGLE_SCRIPT_URL = "https://script.google.com/macros/s/YOUR_SCRIPT_ID/exec";

// Create logger instance
HeatingSystemLogger logger;

// Timing variables
unsigned long lastLogTime = 0;
const unsigned long LOG_INTERVAL = 60000; // Log every 60 seconds

void setup() {
  Serial.begin(115200);
  delay(1000);
  
  Serial.println("\n\n=== Heating System Logger - Basic Example ===");
  Serial.println("Library Version: " + logger.getVersion());
  
  // Enable debug output
  logger.setDebug(true);
  
  // Optional: Configure retry settings
  logger.setMaxRetries(3);
  logger.setRetryDelay(2000);
  logger.setTimeout(10000);
  
  // Initialize the logger
  Serial.println("\nInitializing logger...");
  if (logger.begin(WIFI_SSID, WIFI_PASSWORD, GOOGLE_SCRIPT_URL)) {
    Serial.println("Logger initialized successfully!");
  } else {
    Serial.println("Failed to initialize logger!");
    Serial.println("Error: " + logger.getLastError());
    Serial.println("Please check your WiFi credentials and try again.");
    while (1) {
      delay(1000);
    }
  }
}

void loop() {
  // Check if it's time to log data
  if (millis() - lastLogTime >= LOG_INTERVAL) {
    lastLogTime = millis();
    
    // Generate timestamp
    String timestamp = getTimestamp();
    
    // Simulate sensor readings (replace with actual sensor data)
    float outsideTemp = 45.5 + random(-50, 50) / 10.0;  // Random temp around 45°F
    float insideTemp = 68.2 + random(-20, 20) / 10.0;   // Random temp around 68°F
    float registerTemp = 72.0 + random(-30, 30) / 10.0; // Random temp around 72°F
    float thermostat = 70.0;                             // Thermostat setting
    float elapsedMinutes = random(0, 30);                // Random runtime
    float dailyTotalMinutes = 120.5 + random(0, 100);   // Cumulative daily runtime
    
    Serial.println("\n--- Logging Data ---");
    Serial.println("Timestamp: " + timestamp);
    Serial.println("Outside Temp: " + String(outsideTemp, 1) + "°F");
    Serial.println("Inside Temp: " + String(insideTemp, 1) + "°F");
    Serial.println("Register Temp: " + String(registerTemp, 1) + "°F");
    Serial.println("Thermostat: " + String(thermostat, 1) + "°F");
    Serial.println("Elapsed: " + String(elapsedMinutes, 1) + " min");
    Serial.println("Daily Total: " + String(dailyTotalMinutes, 1) + " min");
    
    // Log data to Google Sheets
    LoggerStatus status = logger.logData(
      timestamp,
      outsideTemp,
      insideTemp,
      registerTemp,
      thermostat,
      elapsedMinutes,
      dailyTotalMinutes
    );
    
    // Check result
    if (status == LOGGER_SUCCESS) {
      Serial.println("✓ Data logged successfully!");
    } else {
      Serial.println("✗ Failed to log data");
      Serial.println("Status code: " + String(status));
      Serial.println("Error: " + logger.getLastError());
      Serial.println("HTTP Code: " + String(logger.getLastHTTPCode()));
    }
  }
  
  // Small delay to prevent watchdog issues
  delay(10);
}

/**
 * Generate a simple timestamp string
 * For production, consider using NTP time sync
 */
String getTimestamp() {
  unsigned long seconds = millis() / 1000;
  unsigned long minutes = seconds / 60;
  unsigned long hours = minutes / 60;
  
  return String(hours % 24) + ":" + 
         String(minutes % 60) + ":" + 
         String(seconds % 60);
}
