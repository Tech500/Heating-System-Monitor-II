# Migration Guide: V1 to V2

This guide helps you upgrade from Heating-System-Monitor (V1) to Heating-System-Monitor-II (V2) with the HeatingSystemLogger library.

## Should You Upgrade?

### Reasons to Upgrade
✅ **Simplified Code**: 50+ lines of HTTP code replaced with clean library API  
✅ **Better Reliability**: Automatic retries and WiFi reconnection  
✅ **Easier Debugging**: Comprehensive error messages and debug mode  
✅ **Future-Proof**: Maintained library vs. custom HTTP code  
✅ **Same Functionality**: All V1 features preserved  

### When to Stay on V1
- System is stable and you don't want to change anything
- Custom modifications to HTTP code that can't easily migrate
- Using very old Arduino IDE version

## Migration Steps

### 1. Backup Your Current System ⚠️

Before starting, save:
- [ ] Current sketches (all 3 .ino files)
- [ ] Google Script code
- [ ] Google Sheet data (export to CSV)
- [ ] Configuration notes (MAC addresses, WiFi credentials)

### 2. Install HeatingSystemLogger Library

**Option A - ZIP Install:**
```
1. Download HeatingSystemLogger.zip
2. Arduino IDE → Sketch → Include Library → Add .ZIP Library
3. Select the ZIP file
4. Restart Arduino IDE
```

**Option B - Manual Install:**
```
1. Extract HeatingSystemLogger folder
2. Copy to: ~/Documents/Arduino/libraries/HeatingSystemLogger/
3. Restart Arduino IDE
```

**Verify Installation:**
```
File → Examples → HeatingSystemLogger
```
You should see example sketches.

### 3. Update Master Code

#### Find and Replace

**Old code (V1):**
```cpp
// Near top of file
String GOOGLE_SCRIPT_ID = "YOUR_SCRIPT_ID";

// In setup()
WiFi.begin(ssid, password);
// ... no logger initialization

// At bottom of file
void sendDataToServer(String lastUpdate, float outsideTemp, float insideTemp, 
                     float registerTemp, float thermostat, float lastEventMinutes, 
                     float dailyTotalMinutes) {
  if (WiFi.status() != WL_CONNECTED) {
    Serial.println("Not connected to WiFi!");
    return;
  }

  getDateTime();
  String keyValue = "&lastUpdate=" + dtStamp
                    + "&outsideTemp=" + globalTemp
                    + "&insideTemp=" + mlx.readAmbientTempF()
                    + "&registerTemp=" + mlx.readObjectTempF()
                    + "&thermostat=" + sensordata.thermostat
                    + "&elapsedMinutes=" + sensordata.lastEventMinutes
                    + "&dailyTotalMinutes=" + sensordata.dailyTotalMinutes;

  String urlFinal = "https://script.google.com/macros/s/" + GOOGLE_SCRIPT_ID + "/exec?" + keyValue;
  urlFinal.replace(" ", "%20");
  HTTPClient http;
  http.begin(urlFinal.c_str());
  http.addHeader("Content-Type", "application/x-www-form-urlencoded");
  http.setFollowRedirects(HTTPC_STRICT_FOLLOW_REDIRECTS);
  int httpCode = http.GET();
  Serial.print("\nHTTP Status Code: ");
  Serial.println(httpCode);

  String payload;
  if (httpCode > 0) {
    payload = http.getString();
    Serial.println("Payload: " + payload);
  }
  http.end();
}
```

**New code (V2):**
```cpp
// Near top of file
#include <HeatingSystemLogger.h>

HeatingSystemLogger logger;

const char *GOOGLE_SCRIPT_URL = "https://script.google.com/macros/s/YOUR_SCRIPT_ID/exec";

// In setup()
Serial.println("\nInitializing HeatingSystemLogger...");
logger.setDebug(true);

if (logger.begin(ssid, password, GOOGLE_SCRIPT_URL)) {
  Serial.println("✓ HeatingSystemLogger initialized successfully!");
} else {
  Serial.println("✗ Failed to initialize HeatingSystemLogger");
  Serial.println("Error: " + logger.getLastError());
}

// Simplified function
void sendGoogleSheetsData() {
  if (dailyTotalMinutes < 1) {
    return;
  }

  getDateTime();
  
  LoggerStatus status = logger.logData(
    dtStamp,
    globalTemp,
    sensordata.insideTemp,
    sensordata.registerTemp,
    sensordata.thermostat,
    lastEventMinutes,
    dailyTotalMinutes
  );

  if (status == LOGGER_SUCCESS) {
    Serial.println("\n✓ Data successfully logged to Google Sheets!");
  } else {
    Serial.println("\n✗ Failed to log data to Google Sheets");
    Serial.print("Error: ");
    Serial.println(logger.getLastError());
  }
}
```

#### Step-by-Step Code Changes

**1. Add include at top:**
```cpp
#include <HeatingSystemLogger.h>
```

**2. Add logger instance after includes:**
```cpp
HeatingSystemLogger logger;
```

**3. Change GOOGLE_SCRIPT_ID to URL:**
```cpp
// Old:
String GOOGLE_SCRIPT_ID = "AKfycby...";

// New:
const char *GOOGLE_SCRIPT_URL = "https://script.google.com/macros/s/AKfycby.../exec";
```

**4. Initialize logger in setup() (after WiFi connects):**
```cpp
void setup() {
  // ... existing WiFi connection code ...
  
  // Add this after WiFi connects:
  Serial.println("\nInitializing HeatingSystemLogger...");
  logger.setDebug(true);  // Optional but recommended
  
  if (logger.begin(ssid, password, GOOGLE_SCRIPT_URL)) {
    Serial.println("✓ HeatingSystemLogger initialized successfully!");
  } else {
    Serial.println("✗ Failed to initialize HeatingSystemLogger");
    Serial.println("Error: " + logger.getLastError());
  }
  
  // ... rest of setup ...
}
```

**5. Replace sendDataToServer() function:**

Delete the entire old function and replace with:
```cpp
void sendGoogleSheetsData() {
  if (dailyTotalMinutes < 1) {
    return;
  }

  getDateTime();
  
  LoggerStatus status = logger.logData(
    dtStamp,
    globalTemp,
    sensordata.insideTemp,
    sensordata.registerTemp,
    sensordata.thermostat,
    lastEventMinutes,
    dailyTotalMinutes
  );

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
```

**6. No changes to loop() - it already calls sendGoogleSheetsData()**

### 4. Slave Code

**No changes needed!** Slave devices (BME280 and Blower Detector) work exactly the same.

### 5. Google Script

**No changes needed!** The same Google Apps Script works for both V1 and V2.

### 6. Testing Checklist

Upload the new Master code and verify:

- [ ] Compiles without errors
- [ ] WiFi connects successfully
- [ ] HeatingSystemLogger initializes (check Serial output)
- [ ] ESP-NOW communication still works
- [ ] BME280 data received from slave 1
- [ ] Blower detection works from slave 2
- [ ] Heating events trigger logging
- [ ] Data appears in Google Sheets
- [ ] Local log.txt file still updates
- [ ] FTP still works

### 7. Common Migration Issues

#### Issue: "HeatingSystemLogger.h: No such file or directory"
**Solution:** Library not installed correctly
```
1. Verify library is in Arduino/libraries/HeatingSystemLogger/
2. Restart Arduino IDE
3. Check File → Examples for HeatingSystemLogger
```

#### Issue: "LOGGER_SUCCESS was not declared"
**Solution:** Missing include
```cpp
// Add at top:
#include <HeatingSystemLogger.h>
```

#### Issue: Compile error about `LoggerStatus`
**Solution:** Old function signature
```cpp
// Change from:
void sendGoogleSheetsData() {
  sendDataToServer(lastUpdate, outsideTemp, ...);
}

// To:
void sendGoogleSheetsData() {
  LoggerStatus status = logger.logData(...);
}
```

#### Issue: WiFi won't connect
**Solution:** Logger trying to connect twice
```cpp
// Make sure WiFi.begin() happens BEFORE logger.begin()
WiFi.begin(ssid, password);
while (WiFi.status() != WL_CONNECTED) {
  delay(1000);
}
// Now initialize logger:
logger.begin(ssid, password, GOOGLE_SCRIPT_URL);
```

#### Issue: HTTP 401/403 errors
**Solution:** Google Script access setting
```
This isn't a V1→V2 issue, but verify:
Deploy → Manage Deployments → Edit
Set "Who has access" to "Anyone" (not "Anyone with Google account")
```

## Configuration Options (New in V2)

You can now configure retry behavior:

```cpp
void setup() {
  // ... WiFi connection ...
  
  logger.setDebug(true);         // Show detailed logs
  logger.setTimeout(15000);      // 15 second timeout
  logger.setMaxRetries(5);       // Try 5 times
  logger.setRetryDelay(3000);    // Wait 3s between retries
  
  logger.begin(ssid, password, GOOGLE_SCRIPT_URL);
}
```

## Benefits You'll See

### Before (V1):
```
POST data to spreadsheet:https://script.google.com/macros/s/.../exec?...
HTTP Status Code: 302
Payload: ...
```

### After (V2):
```
[HeatingLogger] Sending data to Google Sheets...
[HeatingLogger] URL: https://script.google.com/macros/s/.../exec?...
[HeatingLogger] Success! HTTP Code: 302
[HeatingLogger] Response: [...]
✓ Data successfully logged to Google Sheets!
```

If there's an error:
```
[HeatingLogger] Retry attempt 1 of 3
[HeatingLogger] Retry attempt 2 of 3
[HeatingLogger] ERROR: WiFi connection failed
✗ Failed to log data to Google Sheets
Status code: 1
Error: WiFi connection failed
HTTP Code: 0
```

## Rollback Plan

If something goes wrong and you need to revert:

1. Re-upload your backed-up V1 Master sketch
2. Everything works as before
3. Keep library installed for future attempts

The library doesn't affect V1 code - you can have both versions on your computer.

## Side-by-Side Comparison

| Aspect | V1 | V2 |
|--------|----|----|
| Lines of HTTP code | ~40 | ~7 |
| Error handling | Basic | Comprehensive |
| Retries | None | Automatic |
| WiFi recovery | Manual | Automatic |
| Debug output | Minimal | Detailed |
| URL encoding | Manual | Automatic |
| Status codes | HTTP only | Library + HTTP |
| Maintainability | Custom code | Library |

## Need Help?

1. **Enable debug mode:**
   ```cpp
   logger.setDebug(true);
   ```

2. **Check Serial Monitor** at 115200 baud

3. **Common fixes:**
   - Library not found → Reinstall library
   - Compile errors → Check includes
   - WiFi issues → Check initialization order
   - HTTP errors → Verify Google Script deployment

4. **Test the library independently:**
   ```
   File → Examples → HeatingSystemLogger → BasicLogging
   ```
   Upload this first to verify library works

---

**Migration usually takes 15-30 minutes. The cleaner code and better reliability are worth it!**
