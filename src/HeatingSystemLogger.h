/**
 * @file HeatingSystemLogger.h
 * @brief Arduino library for logging heating system data to Google Sheets
 * @author William Lucid (Tech500), Claude (Anthropic)
 * @version 1.0.0
 * @date 2026
 * @license MIT
 * 
 * This library simplifies the process of sending heating system monitoring
 * data to Google Sheets via Google Apps Script web app.
 * 
 * Created collaboratively by William Lucid and Claude (Anthropic) based on
 * the original Heating System Monitor project.
 */

#ifndef HEATING_SYSTEM_LOGGER_H
#define HEATING_SYSTEM_LOGGER_H

#include <Arduino.h>
#include <WiFi.h>
#include <HTTPClient.h>

// Library version
#define HEATING_LOGGER_VERSION "1.0.0"

// Default configuration values
#define DEFAULT_TIMEOUT 10000        // 10 seconds
#define DEFAULT_MAX_RETRIES 3
#define DEFAULT_RETRY_DELAY 2000     // 2 seconds

/**
 * @brief Status codes for logging operations
 */
enum LoggerStatus {
  LOGGER_SUCCESS = 0,
  LOGGER_WIFI_DISCONNECTED = 1,
  LOGGER_HTTP_ERROR = 2,
  LOGGER_TIMEOUT = 3,
  LOGGER_INVALID_URL = 4,
  LOGGER_NOT_INITIALIZED = 5
};

/**
 * @brief Structure to hold heating system data
 */
struct HeatingData {
  String lastUpdate;
  float outsideTemp;
  float insideTemp;
  float registerTemp;
  float thermostat;
  float elapsedMinutes;
  float dailyTotalMinutes;
};

/**
 * @brief Main class for logging heating system data to Google Sheets
 */
class HeatingSystemLogger {
public:
  /**
   * @brief Constructor
   */
  HeatingSystemLogger();

  /**
   * @brief Initialize the logger with WiFi credentials and Google Script URL
   * @param ssid WiFi network name
   * @param password WiFi password
   * @param scriptUrl Google Apps Script web app URL
   * @return true if initialization successful, false otherwise
   */
  bool begin(const char* ssid, const char* password, const char* scriptUrl);

  /**
   * @brief Set the Google Apps Script URL (if not set in begin())
   * @param scriptUrl Google Apps Script web app URL
   */
  void setScriptURL(const char* scriptUrl);

  /**
   * @brief Set HTTP timeout in milliseconds
   * @param timeout Timeout value in milliseconds (default: 10000)
   */
  void setTimeout(unsigned long timeout);

  /**
   * @brief Set maximum number of retry attempts
   * @param maxRetries Maximum retries (default: 3)
   */
  void setMaxRetries(int maxRetries);

  /**
   * @brief Set delay between retry attempts
   * @param retryDelay Delay in milliseconds (default: 2000)
   */
  void setRetryDelay(unsigned long retryDelay);

  /**
   * @brief Enable or disable debug output to Serial
   * @param enable true to enable debug output, false to disable
   */
  void setDebug(bool enable);

  /**
   * @brief Log heating data to Google Sheets
   * @param lastUpdate Timestamp string
   * @param outsideTemp Outside temperature
   * @param insideTemp Inside temperature
   * @param registerTemp Register temperature
   * @param thermostat Thermostat setting
   * @param elapsedMinutes Elapsed minutes for current heating event
   * @param dailyTotalMinutes Daily total minutes
   * @return LoggerStatus code indicating success or failure
   */
  LoggerStatus logData(const String& lastUpdate, float outsideTemp, float insideTemp,
                       float registerTemp, float thermostat, float elapsedMinutes,
                       float dailyTotalMinutes);

  /**
   * @brief Log heating data using HeatingData structure
   * @param data HeatingData structure containing all parameters
   * @return LoggerStatus code indicating success or failure
   */
  LoggerStatus logData(const HeatingData& data);

  /**
   * @brief Check if WiFi is connected
   * @return true if connected, false otherwise
   */
  bool isWiFiConnected();

  /**
   * @brief Ensure WiFi connection (reconnect if necessary)
   * @return true if connected, false if connection failed
   */
  bool ensureWiFiConnection();

  /**
   * @brief Get the last HTTP response code
   * @return HTTP response code from last request
   */
  int getLastHTTPCode();

  /**
   * @brief Get the last error message
   * @return Last error message as String
   */
  String getLastError();

  /**
   * @brief Get library version
   * @return Version string
   */
  String getVersion();

private:
  String _ssid;
  String _password;
  String _scriptUrl;
  unsigned long _timeout;
  int _maxRetries;
  unsigned long _retryDelay;
  bool _debug;
  bool _initialized;
  int _lastHTTPCode;
  String _lastError;

  /**
   * @brief Build the complete URL with query parameters
   * @param lastUpdate Timestamp string
   * @param outsideTemp Outside temperature
   * @param insideTemp Inside temperature
   * @param registerTemp Register temperature
   * @param thermostat Thermostat setting
   * @param elapsedMinutes Elapsed minutes
   * @param dailyTotalMinutes Daily total minutes
   * @return Complete URL with query parameters
   */
  String buildURL(const String& lastUpdate, float outsideTemp, float insideTemp,
                  float registerTemp, float thermostat, float elapsedMinutes,
                  float dailyTotalMinutes);

  /**
   * @brief Send HTTP GET request with retry logic
   * @param url Complete URL to send
   * @return LoggerStatus code
   */
  LoggerStatus sendHTTPRequest(const String& url);

  /**
   * @brief Print debug message if debug is enabled
   * @param message Message to print
   */
  void debugPrint(const String& message);

  /**
   * @brief URL encode a string
   * @param str String to encode
   * @return URL-encoded string
   */
  String urlEncode(const String& str);
};

#endif // HEATING_SYSTEM_LOGGER_H
