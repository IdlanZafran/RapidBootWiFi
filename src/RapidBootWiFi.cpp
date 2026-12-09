/**
 * Library: RapidBootWiFi (v2.0.0)
 * Implementation: Zero-dependency WiFi provisioning & rapid-boot reset engine
 * @author Idlan Zafran Mohd Zaidie
 * @license MIT
 */

#include "RapidBootWiFi.h"
#include "RapidBootPortalUI.h"

#include <algorithm>
#include <cstring>

static const char* NVS_NAMESPACE = "rbwifi";

RapidBootWiFi myWiFi;

// ============================================================================
// RapidBootParam
// ============================================================================

static char* allocCopy(const char* src, size_t minBufSize = 0) {
    size_t len = src ? strlen(src) : 0;
    size_t bufSize = (minBufSize > len + 1) ? minBufSize : (len + 1);
    char* dst = new char[bufSize];
    if (len > 0) {
        memcpy(dst, src, len);
    }
    dst[len] = '\0';
    return dst;
}

RapidBootParam::RapidBootParam(const char* _id, const char* _label, const char* _defaultVal, int _maxLen) {
    maxLength = (_maxLen > 0) ? _maxLen : 32;
    id = allocCopy(_id ? _id : "param");
    label = allocCopy((_label && strlen(_label) > 0) ? _label : id);
    value = new char[maxLength + 1];
    if (_defaultVal) {
        strncpy(value, _defaultVal, maxLength);
        value[maxLength] = '\0';
    } else {
        value[0] = '\0';
    }
}

RapidBootParam::~RapidBootParam() {
    delete[] id;
    delete[] label;
    delete[] value;
}

// ============================================================================
// RapidBootWiFi Constructor / Destructor
// ============================================================================

RapidBootWiFi::RapidBootWiFi(const char* apName, unsigned long timeoutMs, int wifiBoots, int factoryBoots)
    : _apName(apName),
      _apPassword(nullptr),
      _timeoutMs(timeoutMs),
      _portalTimeoutSec(180),
      _reconnectIntervalMs(10000),
      _wifiBoots(wifiBoots),
      _factoryBoots(factoryBoots),
      _initialized(false),
      _blockingBootWindow(false),
      _autoPortalOnNoCreds(false),
      _debug(true),
      _activeBootCount(0),
      _resetOccurred(false),
      _factoryResetOccurred(false),
      _bootWindowActive(false),
      _hasSavedCreds(false),
      _bootWindowStart(0),
      _lastWifiCheck(0) {}

RapidBootWiFi::~RapidBootWiFi() {
    for (RapidBootParam* p : _customParams) {
        delete p;
    }
    _customParams.clear();
}

// ============================================================================
// Public Lifecycle Methods
// ============================================================================

void RapidBootWiFi::begin() {
    _initStorage();
    _initialized = true;

    int count = _readBootCount();
    count++;
    _writeBootCount(count);
    _activeBootCount = count;
    _resetOccurred = false;
    _factoryResetOccurred = false;

    if (_activeBootCount >= _factoryBoots) {
        _clearWiFiCreds();
        _clearAllStorage();
        _activeBootCount = 0;
        _writeBootCount(0);
        _resetOccurred = true;
        _factoryResetOccurred = true;
        _log(">>> FACTORY RESET TRIGGERED <<<");
    } else if (_activeBootCount == _wifiBoots) {
        _clearWiFiCreds();
        _resetOccurred = true;
        _log(">>> WIFI RESET TRIGGERED <<<");
    }

    // Load persisted custom parameters immediately so getParameterValue() works on normal boots
    _loadCustomParams();
}

void RapidBootWiFi::connect() {
    if (!_initialized) {
        begin();
    }

    String ssid, pass;
    _hasSavedCreds = _loadWiFiCreds(ssid, pass);

    if (_resetOccurred) {
        _log(">>> Rapid Boot Reset Detected! Opening Captive Portal <<<");
        if (!_runPortal(_portalTimeoutSec)) {
            _log("Portal timeout. Clearing boot counter and rebooting to offline mode...");
            _writeBootCount(0);
            delay(500);
            ESP.restart();
        }
        return;
    }

    if (!_hasSavedCreds && _autoPortalOnNoCreds) {
        _log("No saved WiFi credentials. Opening Captive Portal...");
        if (!_runPortal(_portalTimeoutSec)) {
            _log("Portal timeout. Proceeding in offline mode.");
        }
        return;
    }

    if (_hasSavedCreds) {
        _log("Connecting to saved WiFi (non-blocking)...");
        WiFi.mode(WIFI_STA);
        WiFi.setAutoReconnect(true);
        WiFi.begin(ssid.c_str(), pass.c_str());
    } else {
        _log("No saved WiFi credentials. Proceeding directly in offline mode.");
    }

    // Start the rapid-boot detection window
    _bootWindowStart = millis();
    _bootWindowActive = true;

    if (_blockingBootWindow) {
        while (millis() - _bootWindowStart < _timeoutMs) {
            delay(10);
        }
        _writeBootCount(0);
        _bootWindowActive = false;
        _log("Boot window cleared (blocking).");
        if (_onBootWindowCleared) {
            _onBootWindowCleared();
        }
    }
}

void RapidBootWiFi::loop() {
    // 1. Non-blocking boot window check
    if (_bootWindowActive && (millis() - _bootWindowStart >= _timeoutMs)) {
        _bootWindowActive = false;
        _writeBootCount(0);
        _log("Boot window cleared (count reset to 0).");
        if (_onBootWindowCleared) {
            _onBootWindowCleared();
        }
    }

    // 2. Non-blocking WiFi auto-reconnect (zero NVS reads in offline mode)
    if (_hasSavedCreds && _reconnectIntervalMs > 0 && WiFi.status() != WL_CONNECTED) {
        unsigned long now = millis();
        if (now - _lastWifiCheck >= _reconnectIntervalMs) {
            _lastWifiCheck = now;
            String ssid, pass;
            if (_loadWiFiCreds(ssid, pass)) {
                _log("WiFi disconnected. Reconnecting...");
                WiFi.mode(WIFI_STA);
                WiFi.begin(ssid.c_str(), pass.c_str());
            } else {
                _hasSavedCreds = false;
            }
        }
    }
}

void RapidBootWiFi::openPortal() {
    if (!_initialized) {
        begin();
    }
    _log(">>> Manual Captive Portal Opened <<<");
    if (!_runPortal(_portalTimeoutSec)) {
        _log("Portal exited (timeout). Rebooting...");
    }
    _writeBootCount(0);
    delay(300);
    ESP.restart();
}

// ============================================================================
// Configuration Setters
// ============================================================================

void RapidBootWiFi::setAPName(const char* newAPName) {
    if (newAPName != nullptr && strlen(newAPName) > 0) {
        _apName = newAPName;
    }
}

void RapidBootWiFi::setAPPassword(const char* newAPPassword) {
    if (newAPPassword != nullptr && strlen(newAPPassword) >= 8) {
        _apPassword = newAPPassword;
    } else {
        _apPassword = nullptr;
    }
}

void RapidBootWiFi::setTimeout(unsigned long newTimeoutMs) {
    _timeoutMs = newTimeoutMs;
}

void RapidBootWiFi::setPortalTimeout(unsigned long timeoutSeconds) {
    _portalTimeoutSec = timeoutSeconds;
}

void RapidBootWiFi::setReconnectInterval(unsigned long intervalMs) {
    _reconnectIntervalMs = intervalMs;
}

void RapidBootWiFi::setBootThresholds(int wifiBoots, int factoryBoots) {
    if (wifiBoots > 0 && factoryBoots > wifiBoots) {
        _wifiBoots = wifiBoots;
        _factoryBoots = factoryBoots;
    }
}

void RapidBootWiFi::setBlockingBootWindow(bool blocking) {
    _blockingBootWindow = blocking;
}

void RapidBootWiFi::setAutoPortalOnNoCreds(bool enabled) {
    _autoPortalOnNoCreds = enabled;
}

void RapidBootWiFi::setDebug(bool enabled) {
    _debug = enabled;
}

// ============================================================================
// Custom Parameters
// ============================================================================

void RapidBootWiFi::addParameter(const char* id, const char* placeholder, const char* defaultValue, int length) {
    if (!id || strlen(id) == 0) return;

    // Prevent duplicate IDs
    for (RapidBootParam* p : _customParams) {
        if (strcmp(p->id, id) == 0) return;
    }

    RapidBootParam* param = new RapidBootParam(id, placeholder, defaultValue, length);
    _customParams.push_back(param);

    // If begin() was already called, load any persisted value immediately
    if (_initialized) {
        _loadSingleParam(param);
    }
}

const char* RapidBootWiFi::getParameterValue(const char* id) {
    if (!id) return "";
    for (RapidBootParam* p : _customParams) {
        if (strcmp(p->id, id) == 0) {
            return p->value;
        }
    }
    return "";
}

bool RapidBootWiFi::setParameterValue(const char* id, const char* value) {
    if (!id || !value) return false;
    for (RapidBootParam* p : _customParams) {
        if (strcmp(p->id, id) == 0) {
            strncpy(p->value, value, p->maxLength);
            p->value[p->maxLength] = '\0';
            if (_initialized) {
                _saveCustomParams();
            }
            return true;
        }
    }
    return false;
}

// ============================================================================
// Status & Manual Reset Controls
// ============================================================================

int RapidBootWiFi::getCurrentBootCount() const { return _activeBootCount; }
bool RapidBootWiFi::wasWiFiReset() const { return _resetOccurred; }
bool RapidBootWiFi::wasFactoryReset() const { return _factoryResetOccurred; }
bool RapidBootWiFi::isConnected() const { return WiFi.status() == WL_CONNECTED; }
bool RapidBootWiFi::isBootWindowActive() const { return _bootWindowActive; }

String RapidBootWiFi::getSavedSSID() {
    String ssid, pass;
    _loadWiFiCreds(ssid, pass);
    return ssid;
}

void RapidBootWiFi::resetWiFi() {
    _clearWiFiCreds();
    _log("WiFi credentials cleared.");
}

void RapidBootWiFi::factoryReset() {
    _clearWiFiCreds();
    _clearAllStorage();
    _writeBootCount(0);
    _log("Factory reset complete.");
}

void RapidBootWiFi::setOnBootWindowCleared(std::function<void()> callback) {
    _onBootWindowCleared = callback;
}

void RapidBootWiFi::setOnPortalStart(std::function<void()> callback) {
    _onPortalStart = callback;
}

void RapidBootWiFi::setOnConfigSaved(std::function<void()> callback) {
    _onConfigSaved = callback;
}

// ============================================================================
// Storage Backend: ESP32 NVS (Preferences) vs ESP8266 LittleFS
// ============================================================================

void RapidBootWiFi::_makeNvsKey(const char* id, char* outKey, size_t outSize) {
    // NVS keys are max 15 chars (+ null terminator = 16 bytes)
    snprintf(outKey, outSize, "p_%.13s", id ? id : "");
}

#ifdef ESP32

bool RapidBootWiFi::_initStorage() {
    // Preferences opens NVS lazily per operation; verify namespace is writable once.
    Preferences prefs;
    bool ok = prefs.begin(NVS_NAMESPACE, false);
    if (ok) prefs.end();
    else _log("NVS init failed!");
    return ok;
}

int RapidBootWiFi::_readBootCount() {
    Preferences prefs;
    if (!prefs.begin(NVS_NAMESPACE, true)) return 0;
    int count = prefs.getInt("boot_cnt", 0);
    prefs.end();
    return count;
}

void RapidBootWiFi::_writeBootCount(int count) {
    Preferences prefs;
    if (!prefs.begin(NVS_NAMESPACE, false)) return;
    prefs.putInt("boot_cnt", count);
    prefs.end();
}

bool RapidBootWiFi::_loadWiFiCreds(String& ssid, String& pass) {
    Preferences prefs;
    if (!prefs.begin(NVS_NAMESPACE, true)) return false;
    ssid = prefs.getString("ssid", "");
    pass = prefs.getString("pass", "");
    prefs.end();
    return ssid.length() > 0;
}

void RapidBootWiFi::_saveWiFiCreds(const String& ssid, const String& pass) {
    Preferences prefs;
    if (!prefs.begin(NVS_NAMESPACE, false)) return;
    prefs.putString("ssid", ssid);
    prefs.putString("pass", pass);
    prefs.end();
}

void RapidBootWiFi::_clearWiFiCreds() {
    _hasSavedCreds = false;
    Preferences prefs;
    if (prefs.begin(NVS_NAMESPACE, false)) {
        prefs.remove("ssid");
        prefs.remove("pass");
        prefs.end();
    }
    WiFi.mode(WIFI_STA);
    WiFi.disconnect(true, true);
}

void RapidBootWiFi::_clearAllStorage() {
    Preferences prefs;
    if (prefs.begin(NVS_NAMESPACE, false)) {
        prefs.clear();
        prefs.end();
    }
}

void RapidBootWiFi::_loadSingleParam(RapidBootParam* param) {
    if (!param) return;
    Preferences prefs;
    if (!prefs.begin(NVS_NAMESPACE, true)) return;
    char key[16];
    _makeNvsKey(param->id, key, sizeof(key));
    if (prefs.isKey(key)) {
        String val = prefs.getString(key, param->value);
        strncpy(param->value, val.c_str(), param->maxLength);
        param->value[param->maxLength] = '\0';
    }
    prefs.end();
}

void RapidBootWiFi::_loadCustomParams() {
    if (_customParams.empty()) return;
    Preferences prefs;
    if (!prefs.begin(NVS_NAMESPACE, true)) return;
    char key[16];
    for (RapidBootParam* p : _customParams) {
        _makeNvsKey(p->id, key, sizeof(key));
        if (prefs.isKey(key)) {
            String val = prefs.getString(key, p->value);
            strncpy(p->value, val.c_str(), p->maxLength);
            p->value[p->maxLength] = '\0';
        }
    }
    prefs.end();
}

void RapidBootWiFi::_saveCustomParams() {
    if (_customParams.empty()) return;
    Preferences prefs;
    if (!prefs.begin(NVS_NAMESPACE, false)) return;
    char key[16];
    for (RapidBootParam* p : _customParams) {
        _makeNvsKey(p->id, key, sizeof(key));
        prefs.putString(key, p->value);
    }
    prefs.end();
}

#elif defined(ESP8266)

bool RapidBootWiFi::_initStorage() {
    if (!LittleFS.begin()) {
        LittleFS.format();
        return LittleFS.begin();
    }
    return true;
}

int RapidBootWiFi::_readBootCount() {
    File f = LittleFS.open("/rb_boot.txt", "r");
    if (!f) return 0;
    int c = f.readString().toInt();
    f.close();
    return c;
}

void RapidBootWiFi::_writeBootCount(int count) {
    File f = LittleFS.open("/rb_boot.txt", "w");
    if (f) {
        f.print(count);
        f.close();
    }
}

bool RapidBootWiFi::_loadWiFiCreds(String& ssid, String& pass) {
    File f = LittleFS.open("/rb_wifi.txt", "r");
    if (!f) return false;
    ssid = f.readStringUntil('\n');
    pass = f.readStringUntil('\n');
    f.close();
    ssid.trim();
    pass.trim();
    return ssid.length() > 0;
}

void RapidBootWiFi::_saveWiFiCreds(const String& ssid, const String& pass) {
    File f = LittleFS.open("/rb_wifi.txt", "w");
    if (f) {
        f.println(ssid);
        f.println(pass);
        f.close();
    }
}

void RapidBootWiFi::_clearWiFiCreds() {
    _hasSavedCreds = false;
    LittleFS.remove("/rb_wifi.txt");
    WiFi.disconnect(true);
}

void RapidBootWiFi::_clearAllStorage() {
    LittleFS.format();
    LittleFS.begin();
}

void RapidBootWiFi::_loadSingleParam(RapidBootParam* param) {
    if (!param) return;
    String path = String("/rb_p_") + param->id + ".txt";
    File f = LittleFS.open(path, "r");
    if (f) {
        String val = f.readString();
        f.close();
        strncpy(param->value, val.c_str(), param->maxLength);
        param->value[param->maxLength] = '\0';
    }
}

void RapidBootWiFi::_loadCustomParams() {
    for (RapidBootParam* p : _customParams) {
        _loadSingleParam(p);
    }
}

void RapidBootWiFi::_saveCustomParams() {
    for (RapidBootParam* p : _customParams) {
        String path = String("/rb_p_") + p->id + ".txt";
        File f = LittleFS.open(path, "w");
        if (f) {
            f.print(p->value);
            f.close();
        }
    }
}

#endif

// ============================================================================
// Captive Portal Engine (Zero Static RAM; Allocated Only While Portal Is Open)
// ============================================================================

enum PortalAction {
    PORTAL_RUNNING = 0,
    PORTAL_SAVED,
    PORTAL_FACTORY_RESET,
    PORTAL_REBOOT
};

bool RapidBootWiFi::_runPortal(unsigned long timeoutSec) {
    if (_onPortalStart) {
        _onPortalStart();
    }

    WiFi.mode(WIFI_AP_STA);
    delay(100);

    if (_apPassword != nullptr && strlen(_apPassword) >= 8) {
        WiFi.softAP(_apName, _apPassword);
    } else {
        WiFi.softAP(_apName);
    }
    delay(100);

    IPAddress apIP(192, 168, 4, 1);
    IPAddress netMsk(255, 255, 255, 0);
    WiFi.softAPConfig(apIP, apIP, netMsk);

    if (_debug) {
        Serial.print(F("[RapidBootWiFi] Portal AP: "));
        Serial.print(_apName);
        Serial.print(F(" | IP: "));
        Serial.println(WiFi.softAPIP());
    }

    DNSServer dnsServer;
    dnsServer.setErrorReplyCode(DNSReplyCode::NoError);
    dnsServer.start(53, "*", apIP);

    RapidBootWebServer server(80);
    PortalAction action = PORTAL_RUNNING;

    auto redirectToRoot = [&server]() {
        server.sendHeader("Location", "http://192.168.4.1/", true);
        server.send(302, "text/plain", "");
    };

    // Serve static PROGMEM UI (0 bytes heap allocation for HTML)
    server.on("/", HTTP_GET, [&server]() {
        server.sendHeader("Cache-Control", "no-cache, no-store, must-revalidate");
        server.send_P(200, "text/html", RAPIDBOOT_PORTAL_HTML);
    });

    // OS Captive Portal Detection Endpoints (Android, iOS, macOS, Windows)
    server.on("/generate_204", HTTP_GET, redirectToRoot);
    server.on("/fwlink", HTTP_GET, redirectToRoot);
    server.on("/hotspot-detect.html", HTTP_GET, redirectToRoot);
    server.on("/connecttest.txt", HTTP_GET, redirectToRoot);
    server.on("/ncsi.txt", HTTP_GET, redirectToRoot);
    server.on("/canonical.html", HTTP_GET, redirectToRoot);
    server.onNotFound(redirectToRoot);

    // GET /api/info -> device metadata + saved custom parameters
    server.on("/api/info", HTTP_GET, [this, &server]() {
        String json;
        json.reserve(256 + _customParams.size() * 80);

        json += F("{\"ap\":\"");
        _appendJsonEscaped(json, _apName);

        json += F("\",\"chip\":\"");
        #ifdef ESP32
            _appendJsonEscaped(json, ESP.getChipModel());
        #else
            json += F("ESP8266");
        #endif

        json += F("\",\"heap\":");
        json += String(ESP.getFreeHeap());

        json += F(",\"boot\":");
        json += String(_activeBootCount);

        json += F(",\"wBoot\":");
        json += String(_wifiBoots);

        json += F(",\"fBoot\":");
        json += String(_factoryBoots);

        String savedSsid, savedPass;
        _loadWiFiCreds(savedSsid, savedPass);
        json += F(",\"ssid\":\"");
        _appendJsonEscaped(json, savedSsid.c_str());

        json += F("\",\"params\":[");
        for (size_t i = 0; i < _customParams.size(); i++) {
            RapidBootParam* p = _customParams[i];
            if (i > 0) json += ',';
            json += F("{\"id\":\"");
            _appendJsonEscaped(json, p->id);
            json += F("\",\"label\":\"");
            _appendJsonEscaped(json, p->label);
            json += F("\",\"val\":\"");
            _appendJsonEscaped(json, p->value);
            json += F("\",\"len\":");
            json += String(p->maxLength);
            json += '}';
        }
        json += F("]}");

        server.send(200, "application/json", json);
    });

    // GET /api/scan -> scan, deduplicate, sort by RSSI, immediately free scan RAM
    server.on("/api/scan", HTTP_GET, [&server]() {
        int n = WiFi.scanNetworks(false, false);
        String json;
        json.reserve(512);
        json += '[';

        if (n > 0) {
            // Collect indices and sort by strongest RSSI first
            std::vector<int> idx;
            idx.reserve(n);
            for (int i = 0; i < n; i++) {
                if (WiFi.SSID(i).length() > 0) {
                    idx.push_back(i);
                }
            }
            std::sort(idx.begin(), idx.end(), [](int a, int b) {
                return WiFi.RSSI(a) > WiFi.RSSI(b);
            });

            // Deduplicate SSIDs (keeping strongest signal) and cap at 20 results
            std::vector<String> seen;
            seen.reserve(20);
            int emitted = 0;

            for (int i : idx) {
                if (emitted >= 20) break;
                String s = WiFi.SSID(i);
                bool dup = false;
                for (const String& prev : seen) {
                    if (prev == s) { dup = true; break; }
                }
                if (dup) continue;
                seen.push_back(s);

                #ifdef ESP32
                    int enc = (WiFi.encryptionType(i) == WIFI_AUTH_OPEN) ? 0 : 1;
                #else
                    int enc = (WiFi.encryptionType(i) == ENC_TYPE_NONE) ? 0 : 1;
                #endif

                if (emitted > 0) json += ',';
                json += F("{\"ssid\":\"");
                _appendJsonEscaped(json, s.c_str());
                json += F("\",\"rssi\":");
                json += String(WiFi.RSSI(i));
                json += F(",\"enc\":");
                json += String(enc);
                json += '}';
                emitted++;
            }
        }

        WiFi.scanDelete();
        json += ']';
        server.send(200, "application/json", json);
    });

    // POST /api/save -> persist WiFi credentials + custom parameters
    server.on("/api/save", HTTP_POST, [this, &server, &action]() {
        String ssid = server.arg("ssid");
        String pass = server.arg("pass");
        ssid.trim();

        if (ssid.length() == 0) {
            server.send(400, "application/json", "{\"ok\":false,\"err\":\"SSID cannot be empty\"}");
            return;
        }

        _saveWiFiCreds(ssid, pass);

        for (RapidBootParam* p : _customParams) {
            String fieldName = String("p_") + p->id;
            if (server.hasArg(fieldName)) {
                String val = server.arg(fieldName);
                strncpy(p->value, val.c_str(), p->maxLength);
                p->value[p->maxLength] = '\0';
            }
        }
        _saveCustomParams();

        server.send(200, "application/json", "{\"ok\":true}");
        action = PORTAL_SAVED;
    });

    // POST /api/factory-reset -> Danger Zone wipe
    server.on("/api/factory-reset", HTTP_POST, [&server, &action]() {
        String confirm = server.arg("confirm");
        confirm.trim();
        if (confirm != "YES") {
            server.send(400, "application/json", "{\"ok\":false,\"err\":\"Type YES to confirm\"}");
            return;
        }
        server.send(200, "application/json", "{\"ok\":true}");
        action = PORTAL_FACTORY_RESET;
    });

    // POST /api/reboot -> clean restart
    server.on("/api/reboot", HTTP_POST, [&server, &action]() {
        server.send(200, "application/json", "{\"ok\":true}");
        action = PORTAL_REBOOT;
    });

    server.begin();

    unsigned long startMs = millis();
    unsigned long timeoutMs = timeoutSec * 1000UL;

    while (action == PORTAL_RUNNING) {
        dnsServer.processNextRequest();
        server.handleClient();
        delay(2);

        if (timeoutSec > 0 && (millis() - startMs >= timeoutMs)) {
            break;
        }
    }

    // Allow final HTTP response to flush cleanly to the client browser
    unsigned long flushStart = millis();
    while (millis() - flushStart < 350) {
        server.handleClient();
        delay(5);
    }

    server.stop();
    dnsServer.stop();
    WiFi.softAPdisconnect(true);

    if (action == PORTAL_FACTORY_RESET) {
        _log(">>> Portal Factory Reset Confirmed <<<");
        factoryReset();
        delay(250);
        ESP.restart();
        return true;
    }

    if (action == PORTAL_SAVED) {
        _log(">>> Configuration Saved! Rebooting... <<<");
        _writeBootCount(0);
        if (_onConfigSaved) {
            _onConfigSaved();
        }
        delay(250);
        ESP.restart();
        return true;
    }

    if (action == PORTAL_REBOOT) {
        _log(">>> Portal Reboot Requested <<<");
        _writeBootCount(0);
        delay(250);
        ESP.restart();
        return true;
    }

    return false;
}

// ============================================================================
// Internal Helpers
// ============================================================================

void RapidBootWiFi::_appendJsonEscaped(String& out, const char* str) {
    if (!str) return;
    while (*str) {
        char c = *str++;
        switch (c) {
            case '\"': out += F("\\\""); break;
            case '\\': out += F("\\\\"); break;
            case '\b': out += F("\\b");  break;
            case '\f': out += F("\\f");  break;
            case '\n': out += F("\\n");  break;
            case '\r': out += F("\\r");  break;
            case '\t': out += F("\\t");  break;
            default:
                if (static_cast<unsigned char>(c) >= 0x20) {
                    out += c;
                }
                break;
        }
    }
}

void RapidBootWiFi::_log(const char* msg) const {
    if (_debug && msg) {
        Serial.print(F("[RapidBootWiFi] "));
        Serial.println(msg);
    }
}
