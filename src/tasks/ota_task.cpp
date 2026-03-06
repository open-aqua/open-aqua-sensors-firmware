/**
 * ota_task.cpp — Over-The-Air firmware updates (Core 0, Priority 1)
 */

#include "ota_task.h"
#include "../globals.h"
#include "../core/logger.h"
#include <ArduinoOTA.h>

void otaTask(void* pvParams) {
    (void)pvParams;
    xEventGroupWaitBits(xWifiEvents, WIFI_STA_BIT, pdFALSE, pdTRUE, portMAX_DELAY);

    ArduinoOTA.setHostname(Defaults::MDNS_NAME);
    ArduinoOTA.setPassword("openaqua-ota");

    ArduinoOTA.onStart([]() { otaInProgress = true;  LOG_OTA("Update started"); });
    ArduinoOTA.onEnd([]()   { otaInProgress = false; LOG_OTA("Complete — rebooting"); });
    ArduinoOTA.onError([](ota_error_t e) { otaInProgress = false; LOG_OTA("Error[%u]", e); });
    ArduinoOTA.onProgress([](unsigned int prog, unsigned int total) {
        static int last = -1;
        int pct = prog * 100 / total;
        if (pct != last && pct % 25 == 0) { LOG_OTA("%u%%", pct); last = pct; }
    });

    ArduinoOTA.begin();
    LOG_OTA("OTA ready (password: openaqua-ota)");

    for (;;) {
        ArduinoOTA.handle();
        vTaskDelay(pdMS_TO_TICKS(50));
    }
}
