/**
 * Library: RapidBootWiFi (v2.0.0)
 * Description: Zero-dependency, ultra-low-RAM WiFi provisioning and dual-stage
 *              rapid-boot reset library for ESP32 and ESP8266.
 *              Uses native ESP32 NVS (Preferences) or ESP8266 LittleFS,
 *              a lazy-allocated WebServer + DNSServer captive portal, and a
 *              modern PROGMEM UI (0 bytes static RAM).
 * @author Idlan Zafran Mohd Zaidie
 * Date: 2026
 * Note: You are free to use this code, but please leave this header intact.
 * @license MIT
 */

#ifndef RAPID_BOOT_WIFI_H
#define RAPID_BOOT_WIFI_H

#include <Arduino.h>
#include <DNSServer.h>
#include <functional>
#include <vector>

#ifdef ESP32
  #include <WiFi.h>
  #include <WebServer.h>
  #include <Preferences.h>
  #include <esp_wifi.h>
  using RapidBootWebServer = WebServer;
#elif defined(ESP8266)
  #include <ESP8266WiFi.h>
  #include <ESP8266WebServer.h>
  #include <LittleFS.h>
  using RapidBootWebServer = ESP8266WebServer;
#else
  #error "RapidBootWiFi only supports ESP32 and ESP8266 platforms."
#endif

struct RapidBootParam {
    char* id;
    char* label;
    char* value;
    int maxLength;

    RapidBootParam(const char* _id, const char* _label, const char* _defaultVal, int _maxLen);
    ~RapidBootParam();
    RapidBootParam(const RapidBootParam&) = delete;
    RapidBootParam& operator=(const RapidBootParam&) = delete;
};

class RapidBootWiFi {
  public:
    RapidBootWiFi(const char* apName = "Smart_Device_Setup",
                  unsigned long timeoutMs = 3000,
                  int wifiBoots = 3,
                  int factoryBoots = 5);
    ~RapidBootWiFi();

    // --- Core Lifecycle ---
    // Stage 1: Mount storage, increment boot count, check reset thresholds, load params.
    void begin();

    // Stage 2: Start captive portal if reset occurred (or auto-portal enabled with no creds),
    // otherwise initiate STA WiFi connection and begin the boot detection window.
    void connect();

    // Stage 3: Call in Arduino loop(). Clears boot count after timeout window (non-blocking)
    // and maintains WiFi auto-reconnection.
    void loop();

    // Force-open the modern captive portal on demand (e.g., via physical setup button).
    void openPortal();

    // --- Configuration (call before begin() for thresholds, anytime before portal for AP) ---
    void setAPName(const char* newAPName);
    void setAPPassword(const char* newAPPassword);
    void setTimeout(unsigned long newTimeoutMs);
    void setPortalTimeout(unsigned long timeoutSeconds);
    void setReconnectInterval(unsigned long intervalMs);
    void setBootThresholds(int wifiBoots, int factoryBoots);
    void setBlockingBootWindow(bool blocking);
    void setAutoPortalOnNoCreds(bool enabled);
    void setDebug(bool enabled);

    // --- Custom Parameters (stored in NVS on ESP32, LittleFS on ESP8266) ---
    void addParameter(const char* id, const char* placeholder, const char* defaultValue, int length);
    const char* getParameterValue(const char* id);
    bool setParameterValue(const char* id, const char* value);

    // --- Status & Reset Controls ---
    int getCurrentBootCount() const;
    bool wasWiFiReset() const;
    bool wasFactoryReset() const;
    bool isConnected() const;
    bool isBootWindowActive() const;
    String getSavedSSID();

    void resetWiFi();
    void factoryReset();

    // --- Event Callbacks ---
    void setOnBootWindowCleared(std::function<void()> callback);
    void setOnPortalStart(std::function<void()> callback);
    void setOnConfigSaved(std::function<void()> callback);

  private:
    const char* _apName;
    const char* _apPassword;
    unsigned long _timeoutMs;
    unsigned long _portalTimeoutSec;
    unsigned long _reconnectIntervalMs;
    int _wifiBoots;
    int _factoryBoots;

    bool _initialized;
    bool _blockingBootWindow;
    bool _autoPortalOnNoCreds;
    bool _debug;

    int _activeBootCount;
    bool _resetOccurred;
    bool _factoryResetOccurred;

    bool _bootWindowActive;
    bool _hasSavedCreds;
    unsigned long _bootWindowStart;
    unsigned long _lastWifiCheck;

    std::vector<RapidBootParam*> _customParams;

    std::function<void()> _onBootWindowCleared;
    std::function<void()> _onPortalStart;
    std::function<void()> _onConfigSaved;

    // --- Storage Abstraction (NVS on ESP32, LittleFS on ESP8266) ---
    bool _initStorage();
    int _readBootCount();
    void _writeBootCount(int count);
    bool _loadWiFiCreds(String& ssid, String& pass);
    void _saveWiFiCreds(const String& ssid, const String& pass);
    void _clearWiFiCreds();
    void _clearAllStorage();
    void _loadSingleParam(RapidBootParam* param);
    void _loadCustomParams();
    void _saveCustomParams();

    // --- Captive Portal Engine (lazy-allocated only while portal is running) ---
    bool _runPortal(unsigned long timeoutSec);

    // --- Helpers ---
    static void _makeNvsKey(const char* id, char* outKey, size_t outSize);
    static void _appendJsonEscaped(String& out, const char* str);
    void _log(const char* msg) const;
};

extern RapidBootWiFi myWiFi;

#endif
