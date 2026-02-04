/**
 * @file HeatingSystemLogger.cpp
 * @brief Implementation of the HeatingSystemLogger library
 * @author William Lucid (Tech500), Claude (Anthropic)
 * 
 * Created collaboratively by William Lucid and Claude (Anthropic) based on
 * the original Heating System Monitor project.
 */

#include "HeatingSystemLogger.h"

/**
 * Constructor
 */
HeatingSystemLogger::HeatingSystemLogger() 
  : _timeout(DEFAULT_TIMEOUT),
    _maxRetries(DEFAULT_MAX_RETRIES),
    _retryDelay(DEFAULT_RETRY_DELAY),
    _debug(false),
    _initialized(false),
    _lastHTTPCode(0) {
}

/**
 * Initialize the logger
 */
bool HeatingSystemLogger::begin(const char* ssid, const char* password, const char* scriptUrl) {
  _ssid = String(ssid);
  _password = String(password);
  _scriptUrl = String(scriptUrl);

  // Validate script URL
  if (_scriptUrl.length() == 0 || !_scriptUrl.startsWith("http")) {
    _lastError = "Invalid script URL";
    debugPrint("ERROR: " + _lastError);
    return false;
  }

  // Connect to WiFi
  debugPrint("Connecting to WiFi: " + _ssid);
  WiFi.mode(WIFI_STA);
  WiFi.begin(_ssid.c_str(), _password.c_str());

  unsigned long startAttempt = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - startAttempt < _timeout) {
    delay(100);
  }

  if (WiFi.status() != WL_CONNECTED) {
    _lastError = "WiFi connection failed";
    debugPrint("ERROR: " + _lastError);
    return false;
  }

  debugPrint("WiFi connected! IP: " + WiFi.localIP().toString());
  _initialized = true;
  return true;
}

/**
 * Set the Google Apps Script URL
 */
void HeatingSystemLogger::setScriptURL(const char* scriptUrl) {
  _scriptUrl = String(scriptUrl);
}

/**
 * Set HTTP timeout
 */
void HeatingSystemLogger::setTimeout(unsigned long timeout) {
  _timeout = timeout;
}

/**
 * Set maximum retries
 */
void HeatingSystemLogger::setMaxRetries(int maxRetries) {
  _maxRetries = maxRetries;
}

/**
 * Set retry delay
 */
void HeatingSystemLogger::setRetryDelay(unsigned long retryDelay) {
  _retryDelay = retryDelay;
}

/**
 * Enable/disable debug output
 */
void HeatingSystemLogger::setDebug(bool enable) {
  _debug = enable;
}

/**
 * Log data to Google Sheets (individual parameters)
 */
LoggerStatus HeatingSystemLogger::logData(const String& lastUpdate, float outsideTemp,
                                         float insideTemp, float registerTemp, float thermostat,
                                         float elapsedMinutes, float dailyTotalMinutes) {
  if (!_initialized) {
    _lastError = "Logger not initialized. Call begin() first.";
    debugPrint("ERROR: " + _lastError);
    return LOGGER_NOT_INITIALIZED;
  }

  // Ensure WiFi is connected
  if (!ensureWiFiConnection()) {
    return LOGGER_WIFI_DISCONNECTED;
  }

  // Build the complete URL
  String url = buildURL(lastUpdate, outsideTemp, insideTemp, registerTemp, 
                       thermostat, elapsedMinutes, dailyTotalMinutes);

  debugPrint("Sending data to Google Sheets...");
  debugPrint("URL: " + url);

  // Send HTTP request with retry logic
  return sendHTTPRequest(url);
}

/**
 * Log data using HeatingData structure
 */
LoggerStatus HeatingSystemLogger::logData(const HeatingData& data) {
  return logData(data.lastUpdate, data.outsideTemp, data.insideTemp,
                data.registerTemp, data.thermostat, data.elapsedMinutes,
                data.dailyTotalMinutes);
}

/**
 * Check WiFi connection status
 */
bool HeatingSystemLogger::isWiFiConnected() {
  return WiFi.status() == WL_CONNECTED;
}

/**
 * Ensure WiFi connection (reconnect if necessary)
 */
bool HeatingSystemLogger::ensureWiFiConnection() {
  if (isWiFiConnected()) {
    return true;
  }

  debugPrint("WiFi disconnected. Attempting to reconnect...");
  WiFi.disconnect();
  WiFi.begin(_ssid.c_str(), _password.c_str());

  unsigned long startAttempt = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - startAttempt < _timeout) {
    delay(100);
  }

  if (WiFi.status() == WL_CONNECTED) {
    debugPrint("WiFi reconnected! IP: " + WiFi.localIP().toString());
    return true;
  } else {
    _lastError = "WiFi reconnection failed";
    debugPrint("ERROR: " + _lastError);
    return false;
  }
}

/**
 * Get last HTTP response code
 */
int HeatingSystemLogger::getLastHTTPCode() {
  return _lastHTTPCode;
}

/**
 * Get last error message
 */
String HeatingSystemLogger::getLastError() {
  return _lastError;
}

/**
 * Get library version
 */
String HeatingSystemLogger::getVersion() {
  return String(HEATING_LOGGER_VERSION);
}

/**
 * Build URL with query parameters
 */
String HeatingSystemLogger::buildURL(const String& lastUpdate, float outsideTemp,
                                    float insideTemp, float registerTemp, float thermostat,
                                    float elapsedMinutes, float dailyTotalMinutes) {
  String url = _scriptUrl;
  url += "?lastUpdate=" + urlEncode(lastUpdate);
  url += "&outsideTemp=" + String(outsideTemp, 2);
  url += "&insideTemp=" + String(insideTemp, 2);
  url += "&registerTemp=" + String(registerTemp, 2);
  url += "&thermostat=" + String(thermostat, 2);
  url += "&elapsedMinutes=" + String(elapsedMinutes, 2);
  url += "&dailyTotalMinutes=" + String(dailyTotalMinutes, 2);
  
  return url;
}

/**
 * Send HTTP GET request with retry logic
 */
LoggerStatus HeatingSystemLogger::sendHTTPRequest(const String& url) {
  HTTPClient http;
  LoggerStatus status = LOGGER_HTTP_ERROR;

  for (int attempt = 1; attempt <= _maxRetries; attempt++) {
    if (attempt > 1) {
      debugPrint("Retry attempt " + String(attempt) + " of " + String(_maxRetries));
      delay(_retryDelay);
    }

    // Set redirects to follow
    http.begin(url);
    http.setTimeout(_timeout);
    http.setFollowRedirects(HTTPC_STRICT_FOLLOW_REDIRECTS);

    _lastHTTPCode = http.GET();

    if (_lastHTTPCode == 200 || _lastHTTPCode == 302) {
      String response = http.getString();
      debugPrint("Success! HTTP Code: " + String(_lastHTTPCode));
      debugPrint("Response: " + response);
      http.end();
      return LOGGER_SUCCESS;
    } else if (_lastHTTPCode > 0) {
      _lastError = "HTTP error code: " + String(_lastHTTPCode);
      debugPrint("ERROR: " + _lastError);
    } else {
      _lastError = "Connection failed: " + http.errorToString(_lastHTTPCode);
      debugPrint("ERROR: " + _lastError);
    }

    http.end();
  }

  // All retries failed
  _lastError = "Failed after " + String(_maxRetries) + " attempts. Last HTTP code: " + String(_lastHTTPCode);
  debugPrint("ERROR: " + _lastError);
  return LOGGER_HTTP_ERROR;
}

/**
 * Print debug message
 */
void HeatingSystemLogger::debugPrint(const String& message) {
  if (_debug) {
    Serial.println("[HeatingLogger] " + message);
  }
}

/**
 * URL encode a string
 */
String HeatingSystemLogger::urlEncode(const String& str) {
  String encoded = "";
  char c;
  char code0;
  char code1;
  
  for (unsigned int i = 0; i < str.length(); i++) {
    c = str.charAt(i);
    if (c == ' ') {
      encoded += '+';
    } else if (isalnum(c)) {
      encoded += c;
    } else {
      code1 = (c & 0xf) + '0';
      if ((c & 0xf) > 9) {
        code1 = (c & 0xf) - 10 + 'A';
      }
      c = (c >> 4) & 0xf;
      code0 = c + '0';
      if (c > 9) {
        code0 = c - 10 + 'A';
      }
      encoded += '%';
      encoded += code0;
      encoded += code1;
    }
  }
  return encoded;
}
