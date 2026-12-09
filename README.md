# RapidBootWiFi ⚡

**By [Idlan Zafran Mohd Zaidie](https://github.com/IdlanZafran)**

[![Follow](https://img.shields.io/github/followers/IdlanZafran?label=Follow%20Me&style=social)](https://github.com/IdlanZafran)
[![Version](https://img.shields.io/badge/version-2.0.0-blue.svg)](https://github.com/IdlanZafran/RapidBootWiFi)
[![License: MIT](https://img.shields.io/badge/License-MIT-yellow.svg)](https://opensource.org/licenses/MIT)
[![Dependencies: Zero](https://img.shields.io/badge/dependencies-ZERO-brightgreen.svg)](https://github.com/IdlanZafran/RapidBootWiFi)

_If you like this project, don’t forget to:_

- _⭐ Star this repository_
- _👤 Follow my GitHub for future updates_

---

# Overview

**RapidBootWiFi v2.0.0** is a **zero-dependency**, ultra-low-RAM WiFi provisioning and physical **Dual-Stage Rapid-Boot Reset** library for **ESP32** and **ESP8266**.

Completely rebuilt from the ground up with **no `WiFiManager` or external library dependencies**, it features a modern dark-themed Captive Portal stored in Flash (`PROGMEM`), native ESP32 NVS (`Preferences`) storage, lazy-allocated server resources, and a non-blocking boot window for instant device startup.

---

# What's New in v2.0.0

- 🚀 **Zero External Dependencies** — Built directly on native `WebServer` / `ESP8266WebServer` and `DNSServer`. No `WiFiManager`, no `ArduinoJson`.
- 🎨 **Modern Captive Portal UI ("by Idlan Zafran")** — Mobile-first dark glassmorphic UI with live WiFi scanning, SVG signal-strength bars, password visibility toggle, dynamic custom parameter fields, device diagnostics, and a collapsible Danger Zone.
- 🧠 **Ultra-Low RAM Footprint**
   - Entire UI is stored in `PROGMEM` (**0 bytes** static RAM).
   - `WebServer` & `DNSServer` are **lazy-allocated** only while the portal is open and freed immediately afterward.
   - **ESP32 uses native NVS (`Preferences.h`)** instead of mounting `LittleFS`, saving 4–16 KB of RAM and providing built-in flash wear-leveling. (ESP8266 automatically falls back to `LittleFS`.)
   - `WiFi.scanDelete()` frees scan buffers immediately after each scan.
- ⚡ **Non-Blocking Boot Window** — `setup()` completes in milliseconds so time-critical hardware (smart doors, relays, sensors) works instantly while `loop()` clears the boot counter after 3 seconds. Optional blocking mode (`setBlockingBootWindow(true)`) is still available.
- 🔔 **Event Callbacks** — Hook into `onBootWindowCleared`, `onPortalStart`, and `onConfigSaved`.

---

# Quick Start

```cpp
#include <Arduino.h>
#include <RapidBootWiFi.h>

void setup() {
  Serial.begin(115200);

  // 1. Configure before begin()
  myWiFi.setAPName("Smart_Device_Setup");
  myWiFi.setTimeout(3000);
  myWiFi.setBootThresholds(3, 5);
  myWiFi.addParameter("api_key", "Cloud API Key", "DEFAULT_KEY", 32);

  myWiFi.setOnBootWindowCleared([]() {
    digitalWrite(14, LOW); digitalWrite(12, LOW); digitalWrite(13, LOW);
  });

  // 2. Stage 1: Increment boot count & check reset thresholds
  myWiFi.begin();

  // 3. Instant LED feedback
  int count = myWiFi.getCurrentBootCount();
  if (count >= 1) digitalWrite(14, HIGH);
  if (count >= 2) digitalWrite(12, HIGH);
  if (count >= 3) digitalWrite(13, HIGH);

  // 4. Stage 2: Connect (non-blocking) or open portal if reset occurred
  myWiFi.connect();
}

void loop() {
  myWiFi.loop();
}
```

---

# API Reference

### Core Lifecycle

| Method         | Description                                                                                                                                                                                 |
| :------------- | :------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------ |
| `begin()`      | Initializes NVS/LittleFS, increments boot counter, checks reset thresholds, and loads saved custom parameters.                                                                              |
| `connect()`    | Opens the Captive Portal if a reset occurred (or if `setAutoPortalOnNoCreds(true)` and no credentials exist); otherwise starts non-blocking STA WiFi connection and begins the boot window. |
| `loop()`       | Clears the boot counter once the timeout window elapses and handles non-blocking WiFi auto-reconnect.                                                                                       |
| `openPortal()` | Force-opens the Captive Portal on demand (ideal for a physical setup button).                                                                                                               |

### Configuration

| Method                         | Description                                                            | Default                |
| :----------------------------- | :--------------------------------------------------------------------- | :--------------------- |
| `setAPName(str)`               | Name of the Setup WiFi Hotspot                                         | `"Smart_Device_Setup"` |
| `setAPPassword(str)`           | Optional WPA2 password (min 8 chars; `nullptr` = open)                 | `nullptr`              |
| `setTimeout(ms)`               | Rapid-boot detection window duration                                   | `3000`                 |
| `setPortalTimeout(sec)`        | Captive portal inactivity timeout (0 = never)                          | `180`                  |
| `setReconnectInterval(ms)`     | Background WiFi reconnect interval (0 = disabled)                      | `10000`                |
| `setBootThresholds(w, f)`      | Boot counts for WiFi reset and Factory reset                           | `3, 5`                 |
| `setBlockingBootWindow(bool)`  | Wait inside `connect()` (`true`) or non-blocking in `loop()` (`false`) | `false`                |
| `setAutoPortalOnNoCreds(bool)` | Auto-open portal when no WiFi credentials are saved                    | `false`                |
| `setDebug(bool)`               | Enable/disable Serial debug logs                                       | `true`                 |

### Parameters, Status & Callbacks

- `addParameter(id, label, defaultValue, maxLength)` — Register a custom parameter (auto-persisted to NVS/LittleFS).
- `getParameterValue(id)` — Retrieve the persisted parameter value.
- `setParameterValue(id, value)` — Programmatically update and persist a parameter.
- `getCurrentBootCount()`, `wasWiFiReset()`, `wasFactoryReset()`, `isConnected()`, `isBootWindowActive()`, `getSavedSSID()`
- `resetWiFi()`, `factoryReset()`
- `setOnBootWindowCleared(cb)`, `setOnPortalStart(cb)`, `setOnConfigSaved(cb)`

---

# Installation

### Arduino IDE

**Library Manager:** Search for `RapidBootWiFi` by Idlan Zafran Mohd Zaidie.

### PlatformIO

```ini
lib_deps =
    https://github.com/IdlanZafran/RapidBootWiFi.git
```
