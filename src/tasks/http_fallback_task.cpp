/**
 * http_fallback_task.cpp — HTTP POST when MQTT unavailable (Core 0, Priority 1)
 *
 * Sends X-API-Key header for authentication with open-aqua-server.
 * Stores to SPIFFS offline buffer when network is down.
 * Flushes buffer on reconnection.
 */

#include "http_fallback_task.h"
#include "../globals.h"
#include "../core/logger.h"
#include "../core/offline_buffer.h"
#include <HTTPClient.h>
#include <ArduinoJson.h>

void http_fallbackTask(void* pvParams) {
    (void)pvParams;
    LOG_NET("HTTP fallback task started");

    ProcessedTelemetry t;

    for (;;) {
        vTaskDelay(pdMS_TO_TICKS(cfg.telemetryIntervalMs));

        EventBits_t bits = xEventGroupGetBits(xWifiEvents);

        // Skip if MQTT is handling transport
        if (bits & MQTT_BIT) continue;

        // No network — store offline
        if (!(bits & WIFI_STA_BIT)) {
            if (xQueuePeek(xTelemetryQueue, &t, 0) == pdTRUE)
                OfflineBuffer::store(t);
            continue;
        }

        if (xQueuePeek(xTelemetryQueue, &t, 0) != pdTRUE) continue;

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

        HTTPClient http;
        http.begin(cfg.backendUrl);
        http.addHeader("Content-Type", "application/json");
        if (strlen(cfg.apiKey) > 0)
            http.addHeader("X-API-Key", cfg.apiKey);
        http.setTimeout(5000);

        int code = http.POST(payload);

        if (code == 200 || code == 201) {
            LOG_NET("HTTP OK (%d) seq#%u", code, t.sequenceNum);

            // Flush offline buffer on reconnection
            if (offlineCount > 0) {
                String buffered = OfflineBuffer::flush();
                http.begin(String(cfg.backendUrl) + "/batch");
                http.addHeader("Content-Type", "application/json");
                if (strlen(cfg.apiKey) > 0)
                    http.addHeader("X-API-Key", cfg.apiKey);
                http.POST(buffered);
                http.end();
                LOG_NET("Flushed %u offline entries", offlineCount);
            }
        } else {
            LOG_NET("HTTP failed: %d", code);
            OfflineBuffer::store(t);
        }
        http.end();
    }
}
