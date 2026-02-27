#include "Esp32S3WiFiJammer.h"
#include "driver/gpio.h"
#include "esp_netif.h"
#include "nvs_flash.h"

// Define pin connections for status LEDs (optional)
#define WIFI_LED_PIN GPIO_NUM_4
#define BT_LED_PIN GPIO_NUM_5

// Initialize static instance of the jammer detector
Esp32S3WiFiJammer esp32S3WifiJammer;

bool Esp32S3WiFiJammer::begin() {
    // Initialize LED pins for visual indication (optional)
    pinMode(WIFI_LED_PIN, OUTPUT);
    pinMode(BT_LED_PIN, OUTPUT);

    // Initialize NVS (Non-Volatile Storage) for WiFi credentials
    esp_err_t err = nvs_flash_init();
    if (err == ESP_ERR_NVS_NO_FREE_PAGES || err == ESP_ERR_NVS_NEW_VERSION_FOUND) {
        // NVS partition not initialized or version doesn't match
        // Handle initialization here
    }

    // Create default WiFi access point for configuration
    esp_netif_create_default_wifi_sta();

    // Initialize WiFi driver and set event handler
    tcpip_adapter_init();
    
    // Set up event handler for WiFi scan results (not directly needed for RSSI)
    // For advanced functionality, uncomment if you want WiFi scan events
    ESP_ERROR_CHECK(esp_event_handler_register(WIFI_EVENT, 
                                             WIFI_EVENT_STA_DISCONNECTED, 
                                             &onWifiDisconnected, NULL));

    ESP_ERROR_CHECK(esp_event_handler_register(WIFI_EVENT, 
                                             WIFI_EVENT_STA_BSS_RSSI_LOW, 
                                             &onRssiLow, NULL));

    // Reset WiFi state variables
    isWifiJammerDetected_ = false;
    isBtJammerDetected_ = false;

    lastDetectionTimeMs_ = millis();

    return true; // Return success (you can add error checking)
}

void Esp32S3WiFiJammer::checkForJamming() {
    static const int JAMMER_DETECTION_INTERVAL_MS = 100;
    
    if (millis() - lastDetectionTimeMs_ < JAMMER_DETECTION_INTERVAL_MS) return;

    lastDetectionTimeMs_ = millis();

    // Get current WiFi RSSI (Received Signal Strength Indication)
    esp_err_t err = esp_wifi_get_rssi(nullptr, &wifiRssi_);
    
    if (err != ESP_OK || isnan(wifiRssi_)) {
        // Error or invalid data, mark as NaN for safety
        wifiRssi_ = NAN;
    }

    // Get current Bluetooth RSSI
    esp_bd_addr_t addr;
    err = esp_bt_gap_get_address(&addr);
    
    if (err != ESP_OK) {
        btRssi_ = NAN; // Indicate error or no connection
        isBtJammerDetected_ = false;
        digitalWrite(BT_LED_PIN, LOW); // Turn off BT LED if enabled
    } else {
        err = esp_bt_gap_get_rssi(addr, &btRssi_);
        
        if (err != ESP_OK || isnan(btRssi_)) {
            btRssi_ = NAN;
            isBtJammerDetected_ = false;
            digitalWrite(BT_LED_PIN, LOW);
        }
    }

    // Check for jammer conditions based on configured thresholds
    if (!isnan(wifiRssi_) && wifiRssi_ > Esp32S3WiFiJammerConfig::WIFI_JAMMER_THRESHOLD_DB) {
        isWifiJammerDetected_ = true;
        
        // If LEDs are enabled, turn WIFI LED ON to indicate jammer
        digitalWrite(WIFI_LED_PIN, HIGH);
    } else {
        isWifiJammerDetected_ = false;
        digitalWrite(WIFI_LED_PIN, LOW); // Turn off WIFI LED if enabled
    }

    if (!isnan(btRssi_) && btRssi_ > Esp32S3WiFiJammerConfig::BT_JAMMER_THRESHOLD_DB) {
        isBtJammerDetected_ = true;
        
        digitalWrite(BT_LED_PIN, HIGH); // Turn on BT LED if enabled to indicate jammer
    } else {
        isBtJammerDetected_ = false;
        digitalWrite(BT_LED_PIN, LOW);
    }
}

// Optional event handlers for WiFi events (not strictly needed for RSSI monitoring)