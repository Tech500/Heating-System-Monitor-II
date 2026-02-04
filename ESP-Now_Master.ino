/*
    Heating System Monitor II << ESP Now --Master>> February 4, 2026
                
                  ESP-Now --Master code with HeatingSystemLogger library.
            
            Developed by William Lucid in Collaboration with Claude (Anthropic)
            Based on original collaboration with Microsoft's Copilot, OpenAI's ChatGPT, and Google's Gemini
                
                Project uses 3- ESP32 DevKit V1 Boards, 1- BME280, 1- MCP9808, 1- MLX90614, 1- MAX9914
                
    Changes in V2:
    - Integrated HeatingSystemLogger library for cleaner Google Sheets logging
    - Simplified HTTP communication code
    - Improved error handling
    - Maintained all original functionality (NTP, ESP-NOW, FTP, etc.)
*/

#include <Wire.h>
#include "mcp9808.h"
#include "Adafruit_MLX90614.h"
#include <esp_now.h>
#include <WiFi.h>
#include <esp_wifi.h>
#include <WiFiUdp.h>
#include <SPIFFS.h>
#include <LittleFS.h>
#include <FTPServer.h>
#include <time.h>
#include <Ticker.h>
#include <WiFiManager.h>
#include <HeatingSystemLogger.h>  // ✅ New library!

Ticker secondTicker;
FTPServer ftpSrv(LittleFS);

// ✅ Create logger instance
HeatingSystemLogger logger;

volatile unsigned long lastISRTime = 0;

bool blowerOn = false;
bool blowerIsOn = false;
bool blowerWasOn = false;
unsigned long blowerStartTime = 0;
unsigned long blowerElapsedTime = 0;
unsigned long lastEventMinutes = 0;
unsigned long blowerDailyTotal = 0;

volatile bool oneSecondElapsed = false;

void IRAM_ATTR countSecondsISR() {
  oneSecondElapsed = true;
}

String getDateTime();
float readSensorTemperature();
void enabledaily();
void enableCooling();
void disabledailyCooling();
void resetDailyStats();
void processRequest();
void calculateAverageRuntime();
void sendGoogleSheetsData();
void simulateTemperatureChange();

// WiFi credentials - ✅ Update these with your credentials
const char *ssid = "YOUR_WIFI_SSID";
const char *password = "YOUR_WIFI_PASSWORD";

WiFiUDP udp;
char incomingPacket[255];
char replyPacket[] = "Hi there! Got the message :-)";
const char *udpAddress1 = "pool.ntp.org";
const char *udpAddress2 = "time.nist.gov";

// ✅ Google Apps Script URL - Update with your deployment URL
const char *GOOGLE_SCRIPT_URL = "https://script.google.com/macros/s/YOUR_SCRIPT_ID/exec";

//master MAC address
uint8_t masterAddress[] = { 0x3C, 0xE9, 0x0E, 0x84, 0xEE, 0x80 };

// First peer (BME280 sender)
uint8_t slave1Address[] = { 0xE4, 0x65, 0xB8, 0x25, 0x42, 0xF8 };

// Second peer (Blower sound detector)
uint8_t slave2Address[] = { 0x30, 0x30, 0xF9, 0x33, 0x4B, 0x78 };

WiFiClient client;

boolean connected = false;

WiFiUDP ntpUDP;

int DOW, MONTH, DATE, YEAR, HOUR, MINUTE, SECOND;
String weekDay;

int lc = 0;
time_t tnow;

char strftime_buf[64];
String dtStamp(strftime_buf);
String lastUpdate;

float elapsedMinutes = 0;
float dailyTotalMinutes = 0;
float secondsCounter = 0;

volatile bool alertFlag = false;

enum MessageType : uint8_t {
  MSG_BME280 = 0,
  MSG_ALERT_FLAG = 1,
  MSG_BLOWER_STATE = 2
};

float temp;
float hum;
float pres;

struct BME280Data {
  MessageType type;
  float temp;
  float hum;
  float pres;
};

BME280Data localReadings;
BME280Data data;
BME280Data incomingReadings;

volatile float globalTemp;

struct __attribute__((packed)) AlertFlag {
  MessageType type;
  bool alert;
};

struct __attribute__((packed)) BlowerData {
  MessageType type;
  bool on;
};

struct RtcData {
  char timestamp[20];
  int cycleCount;
};

RtcData rtcData;

void onSent(const uint8_t *macAddr, esp_now_send_status_t status) {
  Serial.print("Send Status: ");
  Serial.println(status == ESP_NOW_SEND_SUCCESS ? "Success" : "Fail");
}

esp_now_peer_info_t peerInfo;

void onRecv(const uint8_t *mac, const uint8_t *incomingData, int len) {
  if (len <= 0) {
    Serial.println("Error: Empty or invalid message received.");
    return;
  }

  uint8_t type = incomingData[0];

  switch (type) {
    case MSG_BME280:
      if (len == sizeof(BME280Data)) {
        BME280Data data;
        memcpy(&data, incomingData, sizeof(data));
        incomingReadings = data;

        Serial.println("Updated BME280 Readings:");
        Serial.print("Temperature: ");
        Serial.println(data.temp);
        Serial.print("Humidity: ");
        Serial.println(data.hum);
        Serial.print("Pressure: ");
        Serial.println(data.pres * 0.02952998751);

        globalTemp = data.temp;
      } else {
        Serial.println("BME280 message size mismatch");
      }
      break;

    case MSG_ALERT_FLAG:
      {
        if (len == sizeof(AlertFlag)) {
          AlertFlag receivedAlert;
          memcpy(&receivedAlert, incomingData, sizeof(AlertFlag));
          Serial.print("Alert flag received: ");
          Serial.println(receivedAlert.alert ? "TRUE" : "FALSE");
        } else {
          Serial.println("Error: Incorrect AlertFlag size.");
        }
        break;
      }

    case MSG_BLOWER_STATE:
      if (len == sizeof(BlowerData)) {
        BlowerData blower;
        memcpy(&blower, incomingData, sizeof(BlowerData));
        Serial.print("Blower on: ");
        Serial.println(blower.on ? "YES" : "NO");

        blowerIsOn = blower.on;

      } else {
        Serial.print("Invalid BlowerData size. Received: ");
        Serial.println(len);
      }
      break;
  }
}

MCP9808 ts(24);
Adafruit_MLX90614 mlx = Adafruit_MLX90614();

#define ALERT_PIN 2
#define ALERT_PIN_INTERRUPT 2

String getDateTime() {
  struct tm *ti;

  tnow = time(nullptr) + 1;
  ti = localtime(&tnow);
  DOW = ti->tm_wday;
  YEAR = ti->tm_year + 1900;
  MONTH = ti->tm_mon + 1;
  DATE = ti->tm_mday;
  HOUR = ti->tm_hour;
  MINUTE = ti->tm_min;
  SECOND = ti->tm_sec;
  strftime(strftime_buf, sizeof(strftime_buf), "%a %m %d %Y  %H:%M:%S", localtime(&tnow));
  dtStamp = strftime_buf;
  dtStamp.replace(" ", "-");
  return (dtStamp);
}

struct heatingData {
  float outsideTemp;
  float insideTemp;
  float registerTemp;
  float thermostat;
  float lastEventMinutes;
  float dailyTotalMinutes;
  float lastRecordedMinute;
};

heatingData sensordata;

bool checkTemp = false;

volatile bool heatAlert = false;

void IRAM_ATTR heatISR() {
  heatAlert = true;
}

void configTime() {
  configTime(0, 0, udpAddress1, udpAddress2);
  setenv("TZ", "EST+5EDT,M3.2.0/2,M11.1.0/2", 2);
  tzset();

  Serial.print("wait for first valid timestamp\n");

  while (time(nullptr) < 100000ul) {
    Serial.print(".");
    delay(5000);
  }

  getDateTime();
  Serial.println(dtStamp);
}

// Thermostat setpoint
float thermostatSetpoint = 70.0;

float heatStartTime = 0;
bool heatActive = false;

float LOW_TEMP_F = 65.0;
float HIGH_TEMP_F = 74.0;

float LOW_TEMP_C = (LOW_TEMP_F - 32) / 1.8;
float HIGH_TEMP_C = (HIGH_TEMP_F - 32) / 1.8;

float registerTemp = 65;
float simulatedroomRegister = 65;

void updateHeatingData() {
  sensordata.outsideTemp = globalTemp;
  sensordata.insideTemp = mlx.readAmbientTempF();
  sensordata.registerTemp = mlx.readObjectTempF();
  sensordata.thermostat = 70.0;
  sensordata.lastEventMinutes = lastEventMinutes;
  sensordata.dailyTotalMinutes = dailyTotalMinutes;
}

void resetDailySum() {
  sensordata.dailyTotalMinutes = 0;
  Serial.println("Total daily minutes reset for new day.");
}

void displayData() {
  getDateTime();
  Serial.println("\n----- Heating System Monitor -----");
  Serial.print(dtStamp);
  Serial.printf("\nOutside temp: %.2f°F\n", globalTemp);
  Serial.printf("Inside Temp: %.2f°F\n", sensordata.insideTemp);
  Serial.printf("Register Temp: %.2f°F\n", sensordata.registerTemp);
  Serial.printf("Thermostat: %.2f°F\n", sensordata.thermostat);
  Serial.printf("Elapsed time of event (minutes): %d\n", lastEventMinutes);
  Serial.printf("Total elapsed time (24 hr): %d\n", dailyTotalMinutes);
  Serial.println("----------Resets at Midnight---------");
}

void sendData(bool alertFlag) {
  AlertFlag alertData;
  alertData.type = MSG_ALERT_FLAG;
  alertData.alert = alertFlag;

  esp_err_t result = esp_now_send(slave1Address, (uint8_t *)&alertData, sizeof(AlertFlag));

  if (result == ESP_OK) {
    Serial.print("Alert flag sent successfully: ");
    Serial.println(alertFlag);
  } else {
    Serial.print("Error sending alert flag: ");
    Serial.println(esp_err_to_name(result));
  }
}

#define SCL 22
#define SDA 21

#define CHANNEL 4

int connect = 0;

String macAddr = WiFi.macAddress();

float ambientTemp = 0;
float objectTemp = 0;

bool dailyOn = false;
unsigned long totalRuntime = 0;
int cycleCount = 0;
unsigned long lastLogTime = 0;
const unsigned long logInterval = 86400000;

bool flag = true;

float simulatedAmbient = 65.0;
const float minTemperature = 65.0;
const float maxTemperature = 75.0;

unsigned long previousMillis = 0;
const unsigned long interval = 10000;

void setup() {
  Serial.begin(115200);
  while (!Serial) {};

  Serial.println("\n\n\nHeating System Monitor II --ESP-Now Master with HeatingSystemLogger\n\n");

  while (!Serial) {};
  randomSeed(analogRead(0));
  WiFi.begin(ssid, password);
  Serial.print("Connecting to WiFi");

  WiFi.mode(WIFI_STA);
  Serial.println("WiFi STA mode set");

  while (WiFi.status() != WL_CONNECTED) {
    delay(1000);
    Serial.print(".");
  }

  Serial.println("WiFi connected");
  Serial.println("Local IP: " + WiFi.localIP().toString());
  Serial.print("STA MAC: ");
  Serial.println(WiFi.macAddress());
  Serial.print("STA CHANNEL ");
  Serial.println(WiFi.channel());

  configTime();

  // ✅ Initialize HeatingSystemLogger
  Serial.println("\nInitializing HeatingSystemLogger...");
  logger.setDebug(true);  // Enable debug output
  
  if (logger.begin(ssid, password, GOOGLE_SCRIPT_URL)) {
    Serial.println("✓ HeatingSystemLogger initialized successfully!");
  } else {
    Serial.println("✗ Failed to initialize HeatingSystemLogger");
    Serial.println("Error: " + logger.getLastError());
  }

  bool fsok = LittleFS.begin(true);
  Serial.printf_P(PSTR("FS init: %s\n"), fsok ? PSTR("ok") : PSTR("fail!"));

  ftpSrv.begin(F("admin"), F("admin"));

  secondTicker.attach(1, countSecondsISR);

  // Init ESP-NOW
  if (esp_now_init() != ESP_OK) {
    Serial.println("Error initializing ESP-NOW");
    return;
  }

  esp_err_t result = esp_now_init();
  if (result == ESP_OK) {
    Serial.println("ESP-NOW initialized successfully");
  } else {
    Serial.print("ESP-NOW initialization failed, error code: ");
    Serial.println(result);
  }

  esp_now_register_send_cb(onSent);

  // Register peer 1
  memcpy(peerInfo.peer_addr, slave1Address, 6);
  peerInfo.channel = 0;
  peerInfo.encrypt = false;
  if (esp_now_add_peer(&peerInfo) != ESP_OK) {
    Serial.println("Failed to add peer 1");
  }

  // Register peer 2
  esp_now_peer_info_t peerInfo2 = {};
  memcpy(peerInfo2.peer_addr, slave2Address, 6);
  peerInfo2.channel = 0;
  peerInfo2.encrypt = false;

  if (!esp_now_is_peer_exist(slave2Address)) {
    if (esp_now_add_peer(&peerInfo2) != ESP_OK) {
      Serial.println("Failed to add Blower peer");
    } else {
      Serial.println("Blower peer added.");
    }
  }

  esp_now_register_recv_cb(esp_now_recv_cb_t(onRecv));

  // Set thresholds
  ts.setTlower(LOW_TEMP_C);
  ts.setTupper(HIGH_TEMP_C);
  ts.setTcritical(23);

  pinMode(ALERT_PIN, INPUT_PULLUP);
  attachInterrupt(digitalPinToInterrupt(ALERT_PIN), heatISR, FALLING);

  // SET ALERT PARAMETERS
  uint16_t cfg = ts.getConfigRegister();
  cfg &= ~0x0001;
  cfg |= 0x0002;
  cfg &= ~0x0004;
  cfg |= 0x0008;
  ts.setConfigRegister(cfg);

  if (!mlx.begin(0x5A)) {
    Serial.println("Error connecting to MLX sensor. Check wiring.");
  }
}

bool googleSheetsSent = false;

void loop() {
  for (int x = 1; x < 5000; x++) {
    ftpSrv.handleFTP();
  }

  static bool lastBlowerState = false;

  if (oneSecondElapsed) {
    oneSecondElapsed = false;

    if (blowerIsOn) {
      secondsCounter++;
      elapsedMinutes = secondsCounter / 60;

      Serial.print("Seconds: ");
      Serial.print(secondsCounter);
      Serial.print("  Elapsed min: ");
      Serial.print(elapsedMinutes);
      Serial.print("  Daily total: ");
      Serial.println(dailyTotalMinutes);
    }

    if (lastBlowerState && !blowerIsOn) {
      lastEventMinutes = elapsedMinutes;
      dailyTotalMinutes += lastEventMinutes;

      Serial.printf("Blower OFF. Added %lu min to daily total. New total: %lu min\n",
                    lastEventMinutes, dailyTotalMinutes);

      updateHeatingData();
      alertFlag = true;

      elapsedMinutes = 0;
      secondsCounter = 0;
    }

    static bool didMidnightReset = false;

    if (HOUR == 0 && MINUTE == 0 && SECOND == 0) {
      if (!didMidnightReset) {
        dailyTotalMinutes = 0;
        Serial.println("Midnight reset: dailyTotalMinutes = 0");
        didMidnightReset = true;
      }
    } else {
      didMidnightReset = false;
    }

    lastBlowerState = blowerIsOn;
  }

  if (alertFlag) {
    alertFlag = true;
    sendData(alertFlag);
    delay(1000);
    displayData();
    logData();
    sendGoogleSheetsData();  // ✅ Now uses HeatingSystemLogger!

    googleSheetsSent = true;
    alertFlag = false;
  }

  if (googleSheetsSent) {
    secondsCounter = 0;
    lastEventMinutes = 0;
    googleSheetsSent = false;
  }
}

void resetDailyStats() {
  disabledailyCooling();
  Serial.println("Daily stats reset.");
}

void IRAM_ATTR temperatureInterrupt() {
  unsigned long currentTime = millis();
  if (currentTime - lastISRTime > 50) {
    alertFlag = 30;
    lastISRTime = currentTime;
  }
}

void logData() {
  if (!LittleFS.exists("/log.txt")) {
    Serial.println("File does not exist, creating...");
    File log = LittleFS.open("/log.txt", FILE_WRITE);
    if (!log) {
      Serial.println("Failed to create file!");
      return;
    }
    log.close();
  }

  File log = LittleFS.open("/log.txt", FILE_APPEND);
  if (!log) {
    Serial.println("File 'log.txt' open failed!");
    return;
  }

  Serial.println("Logging data...");

  log.print(dtStamp);
  log.print(" , ");
  log.print("\tOutsideTemp:  ");
  log.print(globalTemp, 2);
  log.print(" °F,  ");
  log.print("\tInside Temp: ");
  log.print(sensordata.insideTemp, 2);
  log.print(" °F,  ");
  log.print("\tThermostat: ");
  log.print(thermostatSetpoint, 2);
  log.print(" °F,  ");
  log.print("\tElapsed Time of event:  ");
  log.print(sensordata.lastEventMinutes, 2);
  log.print(", \tTotal Runtime (24 HR): ");
  log.print(sensordata.dailyTotalMinutes, 2);
  log.print("\n");

  log.close();
  Serial.println("Log written successfully.");
}

// ✅ Simplified Google Sheets logging with HeatingSystemLogger
void sendGoogleSheetsData() {
  if (dailyTotalMinutes < 1) {
    return;  // Skip if no runtime to log
  }

  getDateTime();
  
  // Use HeatingSystemLogger library to send data
  LoggerStatus status = logger.logData(
    dtStamp,                      // lastUpdate
    globalTemp,                   // outsideTemp
    sensordata.insideTemp,        // insideTemp
    sensordata.registerTemp,      // registerTemp
    sensordata.thermostat,        // thermostat
    lastEventMinutes,             // elapsedMinutes
    dailyTotalMinutes             // dailyTotalMinutes
  );

  // Handle result
  if (status == LOGGER_SUCCESS) {
    Serial.println("\n✓ Data successfully logged to Google Sheets!");
  } else {
    Serial.println("\n✗ Failed to log data to Google Sheets");
    Serial.print("Status code: ");
    Serial.println(status);
    Serial.print("Error: ");
    Serial.println(logger.getLastError());
    Serial.print("HTTP Code: ");
    Serial.println(logger.getLastHTTPCode());
  }
}

void disabledailyCooling() {
  // Stub function - implement as needed
}
