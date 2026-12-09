/**
 * Example: RapidBootWiFi v2.0.0 with LED Feedback & Non-Blocking Boot Window
 * Author: Idlan Zafran Mohd Zaidie
 * Date: 2026
 *
 * Flow:
 * 1. Configure AP name, thresholds, callbacks, and custom parameters.
 * 2. myWiFi.begin()   -> Increments boot count in NVS (ESP32) / LittleFS (ESP8266)
 *                        and checks WiFi/Factory reset thresholds immediately.
 * 3. LED Logic        -> Displays current boot count instantly.
 * 4. myWiFi.connect() -> Starts non-blocking WiFi connection (or opens the modern
 *                        Captive Portal if a reset occurred) and starts the 3s window.
 * 5. myWiFi.loop()    -> Clears boot counter after 3s (firing onBootWindowCleared)
 *                        and maintains background WiFi auto-reconnection.
 */

#include <Arduino.h>
#include <RapidBootWiFi.h>

// Pin definitions for LED feedback
const int LED_BOOT_1 = 14;
const int LED_BOOT_2 = 12;
const int LED_BOOT_3 = 13;
const int BUTTON_PIN = 0; // BOOT/Flash button on most ESP boards

void updateBootLeds(int count) {
  digitalWrite(LED_BOOT_1, (count >= 1) ? HIGH : LOW);
  digitalWrite(LED_BOOT_2, (count >= 2) ? HIGH : LOW);
  digitalWrite(LED_BOOT_3, (count >= 3) ? HIGH : LOW);
}

void setup() {
  Serial.begin(115200);
  delay(100);
  Serial.println("\n--- Starting RapidBootWiFi v2.0.0 Device ---");

  // 1. Hardware Setup
  pinMode(LED_BOOT_1, OUTPUT);
  pinMode(LED_BOOT_2, OUTPUT);
  pinMode(LED_BOOT_3, OUTPUT);
  pinMode(BUTTON_PIN, INPUT_PULLUP);

  // 2. Configuration (set thresholds BEFORE begin())
  myWiFi.setAPName("Smart_Device_Setup");
  myWiFi.setTimeout(3000);           // 3s window to clear rapid-boot counter
  myWiFi.setBootThresholds(3, 5);    // 3 boots = WiFi reset, 5 boots = Factory reset
  myWiFi.setPortalTimeout(180);      // 3 minutes portal timeout
  myWiFi.setBlockingBootWindow(false); // Instant boot! Counter clears in loop()
  myWiFi.addParameter("uID", "User ID", "00953", 15);

  // Turn off boot LEDs automatically once the 3s rapid-boot window expires
  myWiFi.setOnBootWindowCleared([]() {
    updateBootLeds(0);
    Serial.println("Boot window expired -> Boot LEDs turned off.");
  });

  // 3. STAGE 1: Increment Boot Counter & Check Reset Thresholds
  myWiFi.begin();

  // 4. STAGE 2: Instant Visual Feedback
  int currentCount = myWiFi.getCurrentBootCount();
  Serial.printf("Boot Session: %d\n", currentCount);
  Serial.printf("Loaded User ID: %s\n", myWiFi.getParameterValue("uID"));
  updateBootLeds(currentCount);

  // 5. STAGE 3: Connect or Open Manual Portal
  if (digitalRead(BUTTON_PIN) == LOW) {
    Serial.println(">>> Manual Setup Triggered! Opening Portal...");
    myWiFi.openPortal();
  } else {
    myWiFi.connect();
  }

  // 6. POST-BOOT RESET FEEDBACK
  if (myWiFi.wasFactoryReset()) {
    Serial.println(">>> ALERT: Full Factory Reset occurred!");
  } else if (myWiFi.wasWiFiReset()) {
    Serial.println(">>> ALERT: WiFi credentials were reset this boot!");
    for (int i = 0; i < 5; i++) {
      updateBootLeds(3); delay(100);
      updateBootLeds(0); delay(100);
    }
  }

  Serial.println("System Ready (instant boot!).");
}

void loop() {
  // Handles non-blocking boot window clear + background WiFi reconnect
  myWiFi.loop();
}
