#ifndef ESP32_S3_SIGNAL_DETECTOR_H
#define ESP32_S3_SIGNAL_DETECTOR_H

#include <Arduino.h>

// Forward declaration to avoid circular dependency
class nRF24;

enum class FrequencyBand {
    Unknown,
    ISM2400MHz,      // 2.4 GHz (WiFi/BT)
    ISM433MHz,       // 433 MHz (LoRa/RTL/SDR)
    ISM915MHz,       // 915 MHz (Some regions' LoRa)
    CELLULAR         // Cellular bands
};

class Esp32S3SignalDetector {
public:
    static bool begin();

    // Scan the connected RF module for activity
    void scanForSignals();

    // Get the current frequency band being scanned
    FrequencyBand getCurrentBand() const { return currentBand_; }

    // Get the last detected signal strength in dBm
    float getLastSignalStrengthDbm() const {
        return (lastRssi_ != ESP_NOW_RSSI_MIN) ? lastRssi_ : NAN;
    }

private:
    bool initNRF24Module();

    void scanISM2400MHz();
    void scanISM433MHz();

    float lastRssi_ = ESP_NOW_RSSI_MIN; // Initialize to minimum value
    FrequencyBand currentBand_ = FrequencyBand::Unknown;

    nRF24* nrf24Module_; // Pointer to nRF24L01+ module
};

#endif // ESP32_S3_SIGNAL_DETECTOR_H
