#include "Esp32S3SignalDetector.h"
#include <driver/gpio.h>
#include <esp_now.h>

// Include the nRF24L01+ driver files
#include "nrf24.h"

#define NRF24_CS_PIN GPIO_NUM_15  // Chip Select pin for nRF24 module (SPI CS)
#define NRF24_MOSI_PIN GPIO_NUM_23 // MOSI data line
#define NRF24_MISO_PIN GPIO_NUM_19 // MISO data line
#define NRF24_CLK_PIN  GPIO_NUM_18  // SCK clock line

// Configuration for the nRF24L01+ on ESP32-S3
class Nrf24Esp32S3Config : public nRF24::Config {
public:
    Nrf24Esp32S3Config() : Config() {
        // Set up SPI settings for ESP32-S3
        spi_config_t spiConf = {
            .miso_io_num = NRF24_MISO_PIN,
            .mosi_io_num = NRF24_MOSI_PIN,
            .sclk_io_num = NRF24_CLK_PIN,
            .quadwp_io_num = -1,
            .quadhd_io_num = -1,
            .max_transfer_sz = 4096, // Adjust as needed
        };

        spiConf.mode = 0;             // SPI mode 0 (CPOL=0, CPHA=0)
        spiConf.clock_speed_hz = 2500000; // 2.5 MHz clock rate

        // Create SPI bus handle for nRF24
        esp_err_t err = spi_bus_initialize(NRF24_MISO_PIN, &spiConf);
        if (err != ESP_OK) {
            // Handle initialization error here
        }

        // Attach the chip select pin to the created bus
        gpio_set_direction(NRF24_CS_PIN, GPIO_MODE_OUTPUT);
    }
};

bool Esp32S3SignalDetector::begin() {
    nrf24Module_ = new nRF24<Nrf24Esp32S3Config>(NRF24_CS_PIN);

    if (!nrf24Module_->init()) {
        // Failed to initialize nRF24 module
        delete nrf24Module_;
        return false;
    }

    currentBand_ = FrequencyBand::ISM433MHz; // Default to 433 MHz

    return true;
}

void Esp32S3SignalDetector::scanForSignals() {
    switch (currentBand_) {
        case FrequencyBand::ISM2400MHz:
            scanISM2400MHz();
            break;
        case FrequencyBand::ISM433MHz:
            scanISM433MHz();
            break;
        default:
            // Handle unknown band
            lastRssi_ = ESP_NOW_RSSI_MIN; // Reset RSSI to minimum
    }
}

void Esp32S3SignalDetector::scanISM2400MHz() {
    // Implementation for 2.4 GHz scanning using built-in WiFi/BT modules
    // This would typically involve WiFi or BT scan APIs, but those are complex
    // For this simple detector, we can use a generic RSSI check via ESP-IDF WiFi driver
    
    esp_err_t err = esp_wifi_get_rssi(nullptr, &lastRssi_);
    
    if (err != ESP_OK || isnan(lastRssi_)) {
        lastRssi_ = ESP_NOW_RSSI_MIN; // Indicate no signal or error
    }
}

void Esp32S3SignalDetector::scanISM433MHz() {
    esp_err_t result;
    
    if (!nrf24Module_->isInit()) return;

    lastRssi_ = ESP_NOW_RSSI_MIN; // Reset RSSI before scan

    uint8_t rxBuf[32];           // Receive buffer for data
    uint8_t pipeNum = 0;         // Pipe number to read from (usually 0)
    
    // Power up and configure the nRF24 module for reception
    nrf24Module_->powerUpRx();
    delayMicroseconds(10);       // Short delay to stabilize

    result = nrf24Module_->openReadingPipe(pipeNum, NULL); // Open pipe 0
    
    if (result != 0) {
        // Failed to open read pipe
        lastRssi_ = ESP_NOW_RSSI_MIN; // Indicate error
        return;
    }

    result = nrf24Module_->startListening();
    
    if (result != 0) {
        lastRssi_ = ESP_NOW_RSSI_MIN; // Indicate error
        return;
    }

    uint8_t len = 0;
    bool receivedData = false;

    for (int i = 0; i < 10; ++i) { // Try for 10 attempts to get a reading
        if (nrf24Module_->available()) {
            len = nrf24Module_->getPayloadSize();
            
            if (len > sizeof(rxBuf)) len = sizeof(rxBuf); // Cap buffer size

            nrf24Module_->read(&rxBuf, len);
            receivedData = true;
            
            break; // Found data, exit loop early
        }
        delayMicroseconds(100);   // Short delay between checks
    }

    int8_t rssi = 0;

    if (receivedData) {
        rssi = nrf24Module_->getRSSI(); // Get received signal strength
        
        if (rssi == -127) { // Special ESP32 SDIO issue indicator
            rssi = 0;       // Map to zero for normal calculation
        }
    }

    lastRssi_ = rssi;

    nrf24Module_->stopListening();
    nrf24Module_->powerDown();   // Power down after scan to save power
}
