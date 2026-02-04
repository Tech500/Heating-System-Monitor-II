# Heating System Monitor II

**Version 2.0** - Upgraded with HeatingSystemLogger Arduino Library

An ESP-NOW-based solution to monitor heating system activity without direct integration. This project logs heating events to a Google Sheets spreadsheet with improved reliability and maintainability using the HeatingSystemLogger library.

## What's New in Version 2.0

### ✨ Major Improvements

- **HeatingSystemLogger Library Integration**: Simplified Google Sheets communication with automatic retries and error handling
- **Cleaner Code**: Removed ~50 lines of HTTPClient boilerplate
- **Better Error Reporting**: Clear status codes and error messages
- **Automatic WiFi Reconnection**: Built-in WiFi management
- **Debug Mode**: Easy troubleshooting with detailed logging
- **Same Functionality**: All original features preserved (NTP, ESP-NOW, FTP, sound detection, etc.)

### 📊 Logging Improvements

**Before (V1):**
```cpp
// Manual URL construction, no retries, basic error handling
String urlFinal = "https://script.google.com/macros/s/" + GOOGLE_SCRIPT_ID + "/exec?" + keyValue;
http.begin(urlFinal.c_str());
int httpCode = http.GET();
```

**After (V2):**
```cpp
// Clean API, automatic retries, comprehensive error handling
LoggerStatus status = logger.logData(
  dtStamp, globalTemp, insideTemp, registerTemp,
  thermostat, elapsedMinutes, dailyTotalMinutes
);
```

## System Overview

This project uses three ESP32 microcontrollers communicating via ESP-NOW:
1. **Master ESP32**: Consolidates data and logs to Google Sheets
2. **BME280 Slave**: Outside temperature monitoring
3. **Blower Sound Detector**: Heating system activity detection using DSP

## Features

### Core Functionality (Preserved from V1)
- ✅ Wireless monitoring via ESP-NOW
- ✅ Non-invasive heating system detection
- ✅ NTP time synchronization (15-minute intervals)
- ✅ Local LittleFS logging with FTP access
- ✅ Google Sheets perpetual logging
- ✅ Sound-based blower detection (DSP bandpass filtering)
- ✅ LED status indicators
- ✅ Midnight automatic reset

### New Features (V2)
- ✅ HeatingSystemLogger library integration
- ✅ Automatic retry logic (configurable)
- ✅ WiFi auto-reconnection
- ✅ Detailed error reporting
- ✅ Debug mode
- ✅ Status codes for all operations

## Hardware Requirements

### Master ESP32
- ESP32 DevKit V1
- MCP9808 temperature sensor
- MLX90614 infrared temperature sensor
- Connection to WiFi network

### Slave 1: BME280 Temperature
- ESP32 DevKit V1
- BME280 environmental sensor

### Slave 2: Blower Detector
- ESP32 DevKit V1
- MAX9914 microphone amplifier
- Microphone

## Software Dependencies

### Arduino Libraries (Install via Library Manager)

**Required for all boards:**
- ESP32 Board Support (via Boards Manager)
- WiFi (built-in)
- esp_now (built-in)

**Master ESP32:**
- HeatingSystemLogger (included with this project)
- Wire
- Adafruit MCP9808
- Adafruit MLX90614
- LittleFS (built-in)
- FTPServer (SimpleFTPServer)
- Time (built-in)
- Ticker (built-in)
- WiFiManager

**BME280 Slave:**
- BME280I2C
- Wire

**Blower Detector Slave:**
- Filters (DSP library)

## Installation & Setup

### Step 1: Install HeatingSystemLogger Library

1. Download the HeatingSystemLogger library
2. In Arduino IDE: **Sketch** → **Include Library** → **Add .ZIP Library**
3. Select the HeatingSystemLogger ZIP file
4. Restart Arduino IDE

### Step 2: Set Up Google Sheets

Follow the detailed guide in the HeatingSystemLogger library documentation:

1. Create a Google Sheet
2. Get your Sheet ID from the URL
3. Open Apps Script (Extensions → Apps Script)
4. Paste the logging script (see below)
5. Deploy as Web App
6. Copy the deployment URL

**Google Apps Script:**
```javascript
const sheet_id = "YOUR_SHEET_ID_HERE";

const headers = ['lastUpdate', 'outsideTemp', 'insideTemp', 'registerTemp', 
                 'thermostat', 'elapsedMinutes', 'dailyTotalMinutes'];

const now = new Date();
const sheetName = `${getMonthNames(now.getMonth())} ${now.getFullYear()}`;
const ss = SpreadsheetApp.openById(sheet_id);
let sheet = ss.getSheetByName(sheetName);

function doGet(e) {  
  var lastUpdate = e.parameter.lastUpdate || "N/A";
  var outsideTemp = e.parameter.outsideTemp ? parseFloat(e.parameter.outsideTemp) : NaN;
  var insideTemp = e.parameter.insideTemp ? parseFloat(e.parameter.insideTemp) : NaN;
  var registerTemp = e.parameter.registerTemp ? parseFloat(e.parameter.registerTemp) : NaN;
  var thermostat = e.parameter.thermostat ? parseFloat(e.parameter.thermostat) : NaN;
  var elapsedMinutes = e.parameter.elapsedMinutes ? parseFloat(e.parameter.elapsedMinutes) : NaN;
  var dailyTotalMinutes = e.parameter.dailyTotalMinutes ? parseFloat(e.parameter.dailyTotalMinutes) : NaN;

  const data = [lastUpdate, outsideTemp, insideTemp, registerTemp, thermostat, 
                elapsedMinutes, dailyTotalMinutes];

  if (isEndOfMonth(now)) {
    createNewSheet(sheetName, ss, data);
  } else {
    logData(sheet, data);
  }
  
  return ContentService.createTextOutput(JSON.stringify(data))
    .setMimeType(ContentService.MimeType.JSON);
}

function getMonthNames(index) {
  const months = ["January", "February", "March", "April", "May", "June", 
                  "July", "August", "September", "October", "November", "December"];
  return index !== undefined ? months[index] : months;
}

function isEndOfMonth(date) {
  const endOfMonth = new Date(date.getFullYear(), date.getMonth() + 1, 0);
  return date.getDate() === endOfMonth.getDate();
}

function createNewSheet(sheetName, ss, data) {
  let sheet = ss.getSheetByName(sheetName);
  if (!sheet) {
    sheet = ss.insertSheet(sheetName);
    sheet.appendRow(headers);
  }
  sheet.appendRow(data);
}

function logData(sheet, data) {
  if (!sheet) {
    const ss = SpreadsheetApp.openById(sheet_id);
    sheet = ss.insertSheet(sheetName);
    sheet.appendRow(headers);
  }
  sheet.appendRow(data);
}
```

### Step 3: Configure ESP32 Code

#### Master ESP32 (ESP-Now_Master.ino)

Update these values at the top of the file:

```cpp
// WiFi credentials
const char *ssid = "YOUR_WIFI_SSID";
const char *password = "YOUR_WIFI_PASSWORD";

// Google Apps Script URL from deployment
const char *GOOGLE_SCRIPT_URL = "https://script.google.com/macros/s/YOUR_SCRIPT_ID/exec";

// MAC addresses (get from Serial Monitor output)
uint8_t masterAddress[] = { 0x3C, 0xE9, 0x0E, 0x84, 0xEE, 0x80 };  // This device
uint8_t slave1Address[] = { 0xE4, 0x65, 0xB8, 0x25, 0x42, 0xF8 };  // BME280 slave
uint8_t slave2Address[] = { 0x30, 0x30, 0xF9, 0x33, 0x4B, 0x78 };  // Blower slave
```

#### Slave 1: BME280 (BME280_Slave.ino)

Update WiFi and MAC addresses:

```cpp
const char *ssid = "YOUR_WIFI_SSID";
const char *password = "YOUR_WIFI_PASSWORD";

uint8_t masterAddress[] = { 0x3C, 0xE9, 0x0E, 0x84, 0xEE, 0x80 };  // Master MAC
```

#### Slave 2: Blower Detector (Blower_Sound_Detection.ino)

Update WiFi and MAC addresses:

```cpp
const char* ssid = "YOUR_WIFI_SSID";
const char* password = "YOUR_WIFI_PASSWORD";

uint8_t masterAddress[] = { 0x3C, 0xE9, 0x0E, 0x84, 0xEE, 0x80 };  // Master MAC
```

### Step 4: Upload Sketches

1. Upload BME280_Slave.ino to Slave 1 ESP32
2. Upload Blower_Sound_Detection.ino to Slave 2 ESP32
3. Upload ESP-Now_Master.ino to Master ESP32

### Step 5: Monitor & Test

1. Open Serial Monitor for Master ESP32 (115200 baud)
2. Watch for successful initialization messages
3. Verify ESP-NOW communication
4. Check Google Sheets for data after first heating event

## Usage

Once deployed, the system automatically:
- Detects heating events via sound analysis
- Collects temperature data from sensors
- Logs runtime and temperatures every heating cycle
- Resets daily totals at midnight
- Creates new monthly sheets in Google Sheets

### Serial Output Example

```
Heating System Monitor II --ESP-Now Master with HeatingSystemLogger

Connecting to WiFi...
WiFi connected
Local IP: 192.168.1.100

Initializing HeatingSystemLogger...
[HeatingLogger] Connecting to WiFi: YourNetwork
[HeatingLogger] WiFi connected! IP: 192.168.1.100
✓ HeatingSystemLogger initialized successfully!

ESP-NOW initialized successfully
Blower peer added.

----- Heating System Monitor -----
Mon-02-04-2026--14:30:15
Outside temp: 32.50°F
Inside Temp: 68.20°F
Register Temp: 125.30°F
Thermostat: 70.00°F
Elapsed time of event (minutes): 15
Total elapsed time (24 hr): 120
----------Resets at Midnight---------

[HeatingLogger] Sending data to Google Sheets...
[HeatingLogger] Success! HTTP Code: 302
✓ Data successfully logged to Google Sheets!
```

## Configuration Options

### Adjust Logging Behavior

In the Master sketch, you can configure the logger:

```cpp
void setup() {
  // ... existing code ...
  
  logger.setDebug(true);         // Enable/disable debug output
  logger.setTimeout(15000);      // Set HTTP timeout (milliseconds)
  logger.setMaxRetries(5);       // Number of retry attempts
  logger.setRetryDelay(3000);    // Delay between retries (milliseconds)
  
  // ... rest of setup ...
}
```

### Blower Detection Sensitivity

In Blower_Sound_Detection.ino:

```cpp
const float thresholdOn = 0.800;   // Adjust for your blower
const float thresholdOff = 0.600;  // Lower = more sensitive
```

## Troubleshooting

### Master Not Logging to Google Sheets

**Check:**
1. WiFi connection status
2. Google Script URL is correct (ends in `/exec`)
3. Google Script deployed with "Anyone" access
4. Enable debug mode: `logger.setDebug(true);`

**Serial Output:**
```cpp
✗ Failed to log data to Google Sheets
Status code: 2
Error: HTTP error code: 401
```

**Solution:** Redeploy Google Script with "Anyone" access

### ESP-NOW Communication Issues

**Check:**
1. All MAC addresses match actual device addresses
2. All devices on same WiFi channel
3. Devices within range (< 100m)

**Find MAC Address:**
```cpp
// Add to setup() and check Serial Monitor:
Serial.println(WiFi.macAddress());
```

### FTP Access

Connect to Master ESP32 for log viewing:
- **Server**: Master ESP32 IP address
- **Username**: admin
- **Password**: admin
- **Port**: 21

## File Structure

```
Heating-System-Monitor-II/
├── ESP-Now_Master.ino              # Master controller (upgraded with library)
├── BME280_Slave.ino                # Outside temperature sensor
├── Blower_Sound_Detection.ino     # Sound-based heating detection
├── README.md                       # This file
├── CHANGELOG.md                    # Version history
└── docs/
    ├── MIGRATION_GUIDE.md          # Upgrading from V1
    └── TROUBLESHOOTING.md          # Detailed troubleshooting
```

## Performance Comparison

| Feature | V1 (Original) | V2 (with Library) |
|---------|--------------|-------------------|
| Lines of HTTP code | ~40 | ~7 |
| Error handling | Basic | Comprehensive |
| Retry logic | None | Automatic (3x) |
| WiFi reconnection | Manual | Automatic |
| Debug output | Minimal | Detailed |
| Code maintainability | Good | Excellent |

## Data Logging

### Google Sheets Format

| lastUpdate | outsideTemp | insideTemp | registerTemp | thermostat | elapsedMinutes | dailyTotalMinutes |
|------------|-------------|------------|--------------|------------|----------------|-------------------|
| Mon-02-04-2026--14:30:15 | 32.5 | 68.2 | 125.3 | 70.0 | 15 | 120 |

### Local LittleFS Log

Located at `/log.txt` on Master ESP32:
```
Mon-02-04-2026--14:30:15 , OutsideTemp: 32.50 °F, Inside Temp: 68.20 °F, 
Thermostat: 70.00 °F, Elapsed Time of event: 15.00, Total Runtime (24 HR): 120.00
```

## Credits

**Created by:**
- **William Lucid (Tech500)** - Original system design, hardware integration, domain expertise
- **Claude (Anthropic)** - HeatingSystemLogger library development and V2 upgrade

**Original Development Team:**
- Microsoft Copilot
- OpenAI ChatGPT
- Google Gemini
- William Lucid (Tech500)

## License

This project is licensed under the MIT License.

## Support

- **Issues**: [GitHub Issues](https://github.com/Tech500/Heating-System-Monitor-II/issues)
- **Original Project**: [Heating-System-Monitor](https://github.com/Tech500/Heating-System-Monitor)
- **Library Documentation**: See HeatingSystemLogger library README

## Version History

### Version 2.0 (February 4, 2026)
- Integrated HeatingSystemLogger Arduino library
- Simplified HTTP/Google Sheets communication
- Added automatic retry logic
- Improved error handling and reporting
- Added debug mode
- Maintained all V1 functionality

### Version 1.0 (May 6, 2025)
- Initial release
- ESP-NOW communication
- Sound-based heating detection
- NTP time synchronization
- Google Sheets logging
- Local FTP logging

---

**Enjoy more reliable heating monitoring with cleaner, more maintainable code!** 🔥📊
