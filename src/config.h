#pragma once
/**
 * config.h — Hardware & Default Configuration
 * Board: ESP32 D1 R32
 *
 * CRITICAL: ADC2 is disabled when WiFi is active.
 * Only ADC1 channels (A2-A5) are safe for analog reads.
 *
 * D1 R32 Pin Mapping:
 *   A0/GPIO2  = ADC2 x (onboard LED)    A1/GPIO4  = ADC2 x
 *   A2/GPIO35 = ADC1_CH7 -> EC probe    A3/GPIO34 = ADC1_CH6 -> pH probe
 *   A4/GPIO36 = ADC1_CH0 -> reserved    A5/GPIO39 = ADC1_CH3 -> reserved
 * Note: GPIO34,35,36,39 are INPUT ONLY (no pullup).
 */

#include <Arduino.h>

namespace Pin {
    // Analog sensors — ADC1 ONLY (WiFi-safe)
    constexpr gpio_num_t PH_SENSOR   = GPIO_NUM_34;   // A3 ADC1_CH6
    constexpr gpio_num_t EC_SENSOR   = GPIO_NUM_35;   // A2 ADC1_CH7
    constexpr gpio_num_t ORP_SENSOR  = GPIO_NUM_36;   // A4/SVP reserved
    constexpr gpio_num_t DO_SENSOR   = GPIO_NUM_39;   // A5/SVN reserved

    // Digital
    constexpr gpio_num_t DS18B20     = GPIO_NUM_26;   // D2 OneWire
    constexpr gpio_num_t LED_STATUS  = GPIO_NUM_2;    // A0 onboard
    constexpr gpio_num_t LED_ALARM   = GPIO_NUM_27;   // D6
    constexpr gpio_num_t BUZZER      = GPIO_NUM_14;   // D7

    // I2C — future OLED display
    constexpr gpio_num_t I2C_SCL     = GPIO_NUM_22;
    constexpr gpio_num_t I2C_SDA     = GPIO_NUM_21;
}

namespace Defaults {
    // Network
    constexpr const char* AP_SSID        = "OpenAqua-Setup";
    constexpr const char* AP_PASSWORD    = "aqua2025!";
    constexpr const char* MDNS_NAME      = "openaqua";
    constexpr const char* MQTT_TOPIC     = "openaqua/telemetry";
    constexpr const char* MQTT_CMD_TOPIC = "openaqua/commands";
    constexpr const char* BACKEND_URL    = "http://192.168.1.100:3000/api/v1/telemetry";

    // Timing (ms)
    constexpr uint32_t SENSOR_READ_INTERVAL = 2000;
    constexpr uint32_t TELEMETRY_INTERVAL   = 10000;
    constexpr uint32_t WIFI_CHECK_INTERVAL  = 5000;
    constexpr uint32_t WATCHDOG_INTERVAL    = 30000;
    constexpr uint32_t WDT_TIMEOUT_SEC      = 120;  // Increased to 2 minutes for safe boot

    // ADC
    constexpr int   ADC_SAMPLES    = 30;
    constexpr int   ADC_RESOLUTION = 12;
    constexpr float ADC_MAX        = 4095.0f;

    // pH calibration (2-point: pH 4.01 and pH 6.86 buffers)
    constexpr float PH_CAL_V4 = 3.05f;
    constexpr float PH_CAL_V7 = 2.50f;

    // EC calibration
    constexpr float EC_CAL_FACTOR = 1.0f;
    constexpr float EC_CAL_OFFSET = 0.0f;
    constexpr float EC_TEMP_COEFF = 0.02f;

    // Temperature calibration
    constexpr float TEMP_CAL_OFFSET = 0.0f;  // DS18B20 offset in °C

    // Marine aquarium thresholds
    constexpr float PH_OPTIMAL_LOW    = 7.8f,  PH_OPTIMAL_HIGH    = 8.5f;
    constexpr float PH_CRITICAL_LOW   = 7.4f,  PH_CRITICAL_HIGH   = 8.8f;
    constexpr float TEMP_OPTIMAL_LOW  = 24.0f, TEMP_OPTIMAL_HIGH  = 26.5f;
    constexpr float TEMP_CRITICAL_LOW = 22.0f, TEMP_CRITICAL_HIGH = 29.0f;
    constexpr float SAL_OPTIMAL_LOW   = 33.0f, SAL_OPTIMAL_HIGH   = 36.0f;
    constexpr float SAL_CRITICAL_LOW  = 30.0f, SAL_CRITICAL_HIGH  = 40.0f;

    // Offline buffer
    constexpr size_t OFFLINE_BUFFER_MAX = 200;
}

// RTOS event group bits
#define WIFI_STA_BIT  BIT0
#define WIFI_AP_BIT   BIT1
#define MQTT_BIT      BIT2
