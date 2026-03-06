/**
 * mqtt_task.cpp — MQTT publish/subscribe (Core 0, Priority 2)
 * Primary transport. Publishes telemetry to broker, subscribes for commands.
 */

#include "mqtt_task.h"
#include "../globals.h"
#include "../core/logger.h"
#include "../core/nvs_config.h"
#include <ArduinoJson.h>

static void mqttCallback(char* topic, byte* payload, unsigned int len) {
    String msg;
    for (unsigned int i = 0; i < len; i++) msg += (char)payload[i];
    LOG_MQTT("Rx [%s]: %s", topic, msg.c_str());

    StaticJsonDocument<256> doc;
    if (deserializeJson(doc, msg) != DeserializationError::Ok) return;

    const char* cmd = doc["command"];
    if (!cmd) return;

    if (strcmp(cmd, "restart") == 0)       ESP.restart();
    if (strcmp(cmd, "set_interval") == 0) {
        cfg.telemetryIntervalMs = doc["value"] | Defaults::TELEMETRY_INTERVAL;
        configSave();
    }
    if (strcmp(cmd, "buzzer") == 0) {
        cfg.buzzerEnabled = doc["value"] | false;
        configSave();
    }
    if (strcmp(cmd, "identify") == 0) {
        for (int i = 0; i < 10; i++) {
            digitalWrite(Pin::LED_STATUS, !digitalRead(Pin::LED_STATUS));
            vTaskDelay(pdMS_TO_TICKS(200));
        }
    }
}

void mqttTask(void* pvParams) {
    (void)pvParams;
    LOG_MQTT("Task started");

    if (!cfg.mqttEnabled || strlen(cfg.mqttHost) == 0) {
        LOG_MQTT("MQTT disabled — suspending");
        vTaskSuspend(nullptr);
    }

    mqttClient.setServer(cfg.mqttHost, cfg.mqttPort);
    mqttClient.setCallback(mqttCallback);
    mqttClient.setBufferSize(512);

    ProcessedTelemetry t;
    TickType_t lastSend = 0;

    for (;;) {
        xEventGroupWaitBits(xWifiEvents, WIFI_STA_BIT, pdFALSE, pdTRUE, pdMS_TO_TICKS(5000));

        if (!mqttClient.connected()) {
            xEventGroupClearBits(xWifiEvents, MQTT_BIT);
            String cid = "openaqua-" + String(cfg.deviceId);
            bool ok = strlen(cfg.mqttUser) > 0
                ? mqttClient.connect(cid.c_str(), cfg.mqttUser, cfg.mqttPass)
                : mqttClient.connect(cid.c_str());

            if (ok) {
                LOG_MQTT("Connected to %s:%u", cfg.mqttHost, cfg.mqttPort);
                xEventGroupSetBits(xWifiEvents, MQTT_BIT);
                mqttClient.subscribe(Defaults::MQTT_CMD_TOPIC);
            } else {
                LOG_MQTT("Connect failed (rc=%d)", mqttClient.state());
                vTaskDelay(pdMS_TO_TICKS(5000));
                continue;
            }
        }

        mqttClient.loop();

        TickType_t now = xTaskGetTickCount();
        if ((now - lastSend) >= pdMS_TO_TICKS(cfg.telemetryIntervalMs)) {
            if (xQueuePeek(xTelemetryQueue, &t, 0) == pdTRUE) {
                StaticJsonDocument<512> doc;
                doc["device_id"]    = cfg.deviceId;
                doc["device_name"]  = cfg.deviceName;
                doc["ph"]           = serialized(String(t.ph, 3));
                doc["ec_ms"]        = serialized(String(t.ecMs, 3));
                doc["salinity_ppt"] = serialized(String(t.salinity, 2));
                doc["sg"]           = serialized(String(t.sgravity, 4));
                doc["temperature"]  = serialized(String(t.temperature, 2));
                doc["tds_ppm"]      = serialized(String(t.tds, 1));
                doc["status"]       = (uint8_t)t.overallStatus;
                doc["seq"]          = t.sequenceNum;
                doc["heap"]         = t.freeHeap;
                doc["uptime"]       = t.uptime;

                String payload;
                serializeJson(doc, payload);
                mqttClient.publish(Defaults::MQTT_TOPIC, payload.c_str());
                lastSend = now;
            }
        }

        vTaskDelay(pdMS_TO_TICKS(100));
    }
}
