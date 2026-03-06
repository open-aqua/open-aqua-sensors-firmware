/**
 * watchdog_task.cpp — System health monitor (Core 0, Priority 5)
 *
 * Hardware WDT, heap monitoring, auto-restart on critical conditions.
 */

#include "watchdog_task.h"
#include "../globals.h"
#include "../core/logger.h"
#include <esp_task_wdt.h>

void watchdogTask(void* pvParams) {
    (void)pvParams;
    LOG_SYS("Watchdog started (timeout=%us)", Defaults::WDT_TIMEOUT_SEC);

    esp_task_wdt_init(Defaults::WDT_TIMEOUT_SEC, true);
    esp_task_wdt_add(nullptr);

    for (;;) {
        esp_task_wdt_reset();

        uint32_t freeHeap = esp_get_free_heap_size();
        uint32_t minHeap  = esp_get_minimum_free_heap_size();

        if (freeHeap < 10000) {
            LOG_SYS("LOW HEAP: %u bytes (min: %u)", freeHeap, minHeap);
        }
        if (freeHeap < 4000) {
            LOG_SYS("CRITICAL HEAP — forcing restart!");
            ESP.restart();
        }

        LOG_SYS("Heap: %u/%u  Up: %us  Offline: %u",
            freeHeap, minHeap, (uint32_t)(millis()/1000), offlineCount);

        vTaskDelay(pdMS_TO_TICKS(Defaults::WATCHDOG_INTERVAL));
    }
}
