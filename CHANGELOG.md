# Changelog

All notable changes to the Heating System Monitor project.

## [2.0.0] - 2026-02-04

### Added
- **HeatingSystemLogger library integration** - Professional Arduino library for Google Sheets communication
- **Automatic retry logic** - Configurable retry attempts for failed HTTP requests
- **WiFi auto-reconnection** - Automatically reconnects if WiFi drops
- **Debug mode** - Detailed logging for troubleshooting (`logger.setDebug(true)`)
- **Comprehensive error handling** - Status codes and detailed error messages
- **Configuration methods** - `setTimeout()`, `setMaxRetries()`, `setRetryDelay()`
- **Status reporting** - `getLastError()`, `getLastHTTPCode()` for diagnostics

### Changed
- **Simplified Google Sheets logging** - Reduced from ~40 lines to ~7 lines
- **Cleaner codebase** - Removed manual URL construction and HTTP boilerplate
- **Better maintainability** - Library handles HTTP complexity
- **Improved error messages** - More descriptive and actionable

### Improved
- **Code readability** - Clean API vs. manual HTTP implementation
- **Reliability** - Automatic retries prevent data loss from temporary network issues
- **Debugging** - Detailed output shows exactly what's happening

### Maintained
- **All V1 functionality** - NTP timing, ESP-NOW, FTP, sound detection unchanged
- **15-minute logging intervals** - Same timing as original
- **Google Sheets compatibility** - Same script works for V1 and V2
- **Midnight reset** - Daily totals still reset at midnight
- **Local logging** - LittleFS log.txt still maintained
- **FTP access** - Still available on Master ESP32

### Technical Details
**Before (V1):**
```cpp
void sendDataToServer(String lastUpdate, float outsideTemp, ...) {
  String keyValue = "&lastUpdate=" + dtStamp + "&outsideTemp=" + globalTemp + ...;
  String urlFinal = "https://script.google.com/macros/s/" + GOOGLE_SCRIPT_ID + "/exec?" + keyValue;
  urlFinal.replace(" ", "%20");
  HTTPClient http;
  http.begin(urlFinal.c_str());
  http.setFollowRedirects(HTTPC_STRICT_FOLLOW_REDIRECTS);
  int httpCode = http.GET();
  // ... basic error handling ...
}
```

**After (V2):**
```cpp
void sendGoogleSheetsData() {
  LoggerStatus status = logger.logData(
    dtStamp, globalTemp, sensordata.insideTemp, sensordata.registerTemp,
    sensordata.thermostat, lastEventMinutes, dailyTotalMinutes
  );
  
  if (status == LOGGER_SUCCESS) {
    Serial.println("✓ Data logged successfully!");
  } else {
    Serial.println("✗ Error: " + logger.getLastError());
  }
}
```

### Migration
- See [MIGRATION_GUIDE.md](MIGRATION_GUIDE.md) for upgrade instructions
- Backward compatible - V1 code still works if you don't upgrade
- Slave devices unchanged - only Master needs updating
- Google Script unchanged - same script for both versions

### Documentation
- New comprehensive README for V2
- Migration guide from V1 to V2
- Detailed troubleshooting guide
- Configuration examples

---

## [1.0.0] - 2025-05-06

### Initial Release

#### Features
- **ESP-NOW wireless communication** between 3 ESP32 devices
- **Sound-based heating detection** using DSP bandpass filtering
- **Multi-sensor monitoring:**
  - Outside temperature (BME280)
  - Inside temperature (MCP9808)
  - Register temperature (MLX90614)
  - Blower state (MAX9914 microphone)
- **NTP time synchronization** for accurate timestamps
- **Google Sheets logging** with perpetual monthly sheet creation
- **Local LittleFS logging** with FTP access
- **Automatic midnight reset** of daily statistics
- **Visual indicators** via LEDs
- **Non-invasive monitoring** - no heating system integration required

#### Hardware
- 3x ESP32 DevKit V1 boards
- 1x BME280 environmental sensor
- 1x MCP9808 temperature sensor
- 1x MLX90614 infrared temperature sensor
- 1x MAX9914 microphone amplifier

#### Software Dependencies
- WiFi, esp_now (built-in)
- Adafruit MCP9808 library
- Adafruit MLX90614 library
- BME280I2C library
- Filters library (DSP)
- FTPServer library
- WiFiManager library

#### Components
- **ESP-Now_Master.ino** - Main controller and Google Sheets logger
- **BME280_Slave.ino** - Outside temperature sensor
- **Blower_Sound_Detection.ino** - Heating activity detector
- **Google Apps Script** - Server-side data handler
- **Perpetual logging** - Auto-creates monthly sheets

#### Collaborators
- William Lucid (Tech500) - Hardware, system design
- Microsoft Copilot - Code assistance
- OpenAI ChatGPT - Development support
- Google Gemini - Development support

---

## Version Comparison

| Feature | V1.0 | V2.0 |
|---------|------|------|
| ESP-NOW | ✅ | ✅ |
| Sound Detection | ✅ | ✅ |
| Google Sheets | ✅ Manual | ✅ Library |
| Local Logging | ✅ | ✅ |
| FTP Access | ✅ | ✅ |
| NTP Time | ✅ | ✅ |
| Error Handling | Basic | Advanced |
| Retry Logic | ❌ | ✅ |
| WiFi Recovery | Manual | Automatic |
| Debug Mode | Limited | Comprehensive |
| Code Lines (HTTP) | ~40 | ~7 |
| Maintainability | Good | Excellent |

---

## Upgrade Path

### V1 → V2
1. Install HeatingSystemLogger library
2. Update Master sketch (see MIGRATION_GUIDE.md)
3. Keep slaves unchanged
4. Test with existing Google Script

### Benefits
- **Cleaner code** - Less boilerplate
- **Better reliability** - Automatic retries
- **Easier debugging** - Detailed logging
- **Future-proof** - Maintained library

### Risks
- Minimal - V1 functionality preserved
- Easy rollback - Keep V1 code as backup

---

## Roadmap

### Future Enhancements (Under Consideration)
- [ ] Web dashboard for real-time monitoring
- [ ] Mobile app integration
- [ ] Alert notifications (email/SMS)
- [ ] Historical data analysis
- [ ] Energy cost calculations
- [ ] Weather API integration
- [ ] Machine learning for predictive maintenance
- [ ] Multi-zone support
- [ ] Cloud backup options

### Library Improvements
- [ ] NTP integration in library
- [ ] Local data buffering when WiFi unavailable
- [ ] Multiple Google Sheets support
- [ ] CSV export functionality
- [ ] MQTT integration option

---

## Known Issues

### V2.0.0
None reported yet.

### V1.0.0
- No automatic retry on HTTP failure (fixed in V2)
- Limited error reporting (fixed in V2)
- Manual WiFi reconnection needed (fixed in V2)
- Verbose HTTP code (fixed in V2)

---

## Support

- **Issues**: [GitHub Issues](https://github.com/Tech500/Heating-System-Monitor-II/issues)
- **Discussions**: [GitHub Discussions](https://github.com/Tech500/Heating-System-Monitor-II/discussions)
- **Original Project**: [Heating-System-Monitor V1](https://github.com/Tech500/Heating-System-Monitor)

---

## Credits

### V2.0 Development
- **William Lucid (Tech500)** - System requirements, testing, domain expertise
- **Claude (Anthropic)** - HeatingSystemLogger library, V2 upgrade, documentation

### V1.0 Development
- **William Lucid (Tech500)** - Hardware design, system integration, project lead
- **Microsoft Copilot** - Code development assistance
- **OpenAI ChatGPT** - Algorithm development
- **Google Gemini** - Code optimization

---

## License

MIT License - See LICENSE file for details

---

**For detailed upgrade instructions, see [MIGRATION_GUIDE.md](MIGRATION_GUIDE.md)**
