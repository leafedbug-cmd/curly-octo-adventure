#ifndef ESP32_S3_WIFI_JAMMER_H
#define ESP32_S3_WIFI_JAMMER_H

#include <Arduino.h>

// Configuration settings for jammer detection
class Esp32S3WiFiJammerConfig {
public:
    static constexpr int JAMMER_DETECTION_INTERVAL_MS = 100; // Check every 100ms
    
    static constexpr float WIFI_JAMMER_THRESHOLD_DB = -85.0f;
    static constexpr float BT_JAMMER_THRESHOLD_DB = -90.0f;
};

class Esp32S3WiFiJammer {
public:
    // Initialize the jammer detector
    bool begin();

    // Check for active jamming on WiFi and/or Bluetooth
    void checkForJamming();

    // Return current WiFi RSSI in dBm (signal strength)
    float getWifiRssi() const { return wifiRssi_; }

    // Return current Bluetooth RSSI in dBm
    float getBtRssi() const { return btRssi_; }

private:
    float wifiRssi_ = NAN;
    float btRssi_ = NAN;

    bool isWifiJammerDetected_;
    bool isBtJammerDetected_;

    uint32_t lastDetectionTimeMs_;
};

#endif // ESP32_S3_WIFI_JAMMER_H
