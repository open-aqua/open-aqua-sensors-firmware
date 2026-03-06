/**
 * ════════════════════════════════════════════════════════════
 *  Open Aqua — Marine Aquarium Computer
 *  ESP32 D1 R32 | Firmware v2.1.0
 *
 *  8 FreeRTOS tasks across 2 cores:
 *    Core 1: sensorTask(P4), processingTask(P3)
 *    Core 0: wifiTask(P3), mqttTask(P2), httpFallback(P1),
 *            webserver(P1), ota(P1), watchdog(P5)
 *
 *  https://github.com/your-org/open-aqua-firmware
 * ════════════════════════════════════════════════════════════
 */

#include <Arduino.h>
#include <SPIFFS.h>
#include "globals.h"
#include "core/nvs_config.h"

#include "tasks/sensor_task.h"
#include "tasks/processing_task.h"
#include "tasks/wifi_task.h"
#include "tasks/mqtt_task.h"
#include "tasks/http_fallback_task.h"
#include "tasks/webserver_task.h"
#include "tasks/ota_task.h"
#include "tasks/watchdog_task.h"

void setup() {
    // Reduce CPU frequency to save power (240MHz -> 160MHz)
    setCpuFrequencyMhz(160);

    Serial.begin(115200);
    delay(500);

    Serial.println();
    Serial.println("  Open Aqua — Marine Aquarium Computer v2.1.0");
    Serial.println("  Board: ESP32 D1 R32 (Power Optimized: 160MHz, WiFi 15dBm)");
    Serial.println("  pH->A3/GPIO34  EC->A2/GPIO35  Temp->D2/GPIO26");
    Serial.println();

    // GPIO - blink LED to show we're alive
    pinMode(Pin::LED_STATUS, OUTPUT);
    pinMode(Pin::LED_ALARM,  OUTPUT);
    pinMode(Pin::BUZZER,     OUTPUT);

    // Blink 3 times at startup to show boot is OK
    for(int i=0; i<3; i++) {
        digitalWrite(Pin::LED_STATUS, HIGH);
        delay(100);
        digitalWrite(Pin::LED_STATUS, LOW);
        delay(100);
    }

    digitalWrite(Pin::LED_ALARM,  LOW);
    digitalWrite(Pin::BUZZER,     LOW);

    // SPIFFS for offline buffer
    if (!SPIFFS.begin(true)) {
        Serial.println("[SYS] SPIFFS mount failed!");
    }

    // RTOS primitives
    xSensorQueue    = xQueueCreate(8, sizeof(RawSensorData));
    xTelemetryQueue = xQueueCreate(1, sizeof(ProcessedTelemetry));
    xAlarmQueue     = xQueueCreate(8, sizeof(Alarm));
    xWifiEvents     = xEventGroupCreate();
    xConfigMutex    = xSemaphoreCreateMutex();
    xSerialMutex    = xSemaphoreCreateMutex();

    configASSERT(xSensorQueue && xTelemetryQueue && xAlarmQueue);
    configASSERT(xWifiEvents && xConfigMutex && xSerialMutex);

    // Load persistent config
    configLoad();

    Serial.printf("[SYS] Device: %s (%s)\n", cfg.deviceName, cfg.deviceId);
    Serial.printf("[SYS] Free heap: %u bytes\n\n", esp_get_free_heap_size());

    // Launch tasks in stages to reduce power spikes
    // Stage 1: Critical system tasks
    xTaskCreatePinnedToCore(watchdogTask,      "watchdog",      2048, NULL, 5, NULL, 0);
    xTaskCreatePinnedToCore(wifiTask,          "wifi",          4096, NULL, 3, NULL, 0);
    delay(500); // Let WiFi initialize first

    // Stage 2: Network tasks (after WiFi is up)
    xTaskCreatePinnedToCore(webserverTask,     "webserver",     8192, NULL, 1, NULL, 0);
    xTaskCreatePinnedToCore(otaTask,           "ota",           4096, NULL, 1, NULL, 0);
    delay(1000); // Wait for webserver to be ready

    // Stage 3: Sensor tasks (delay to reduce boot current spike)
    xTaskCreatePinnedToCore(sensorTask,        "sensor",        4096, NULL, 4, NULL, 1);
    xTaskCreatePinnedToCore(processingTask,    "processing",    4096, NULL, 3, NULL, 1);
    delay(500);

    // Stage 4: Backend communication tasks
    xTaskCreatePinnedToCore(mqttTask,          "mqtt",          8192, NULL, 2, NULL, 0);
    xTaskCreatePinnedToCore(http_fallbackTask, "http_fb",       8192, NULL, 1, NULL, 0);

    Serial.println("[SYS] All 8 tasks launched — system running\n");
}

void loop() {
    vTaskDelay(pdMS_TO_TICKS(10000));
}
