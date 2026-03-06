/**
 * wifi_task.cpp — WiFi AP + STA management (Core 0, Priority 3)
 */

#include "wifi_task.h"
#include "../globals.h"
#include "../core/logger.h"
#include <ESPmDNS.h>

void wifiTask(void* pvParams) {
    (void)pvParams;
    LOG_NET("WiFi task started");

    // Disable Bluetooth to save power
    btStop();

    // Wait 2 seconds for voltage to stabilize after boot
    vTaskDelay(pdMS_TO_TICKS(2000));

    WiFi.mode(WIFI_AP_STA);
    WiFi.setAutoReconnect(true);
    WiFi.persistent(false);

    // Reduce WiFi TX power to save current (default is 20dBm/100mA, reducing to 15dBm/70mA)
    WiFi.setTxPower(WIFI_POWER_15dBm);
    LOG_NET("WiFi power reduced to 15dBm for stability");

    WiFi.softAP(Defaults::AP_SSID, Defaults::AP_PASSWORD, 1, 0, 4);
    LOG_NET("AP: %s -> %s", Defaults::AP_SSID, WiFi.softAPIP().toString().c_str());
    xEventGroupSetBits(xWifiEvents, WIFI_AP_BIT);

    if (MDNS.begin(Defaults::MDNS_NAME)) {
        MDNS.addService("http", "tcp", 80);
        LOG_NET("mDNS: http://%s.local", Defaults::MDNS_NAME);
    }

    if (strlen(cfg.staSSID) > 0) {
        LOG_NET("STA connecting to: %s", cfg.staSSID);
        WiFi.begin(cfg.staSSID, cfg.staPassword);
    }

    uint8_t failCount = 0;

    for (;;) {
        if (strlen(cfg.staSSID) > 0) {
            if (WiFi.status() == WL_CONNECTED) {
                xEventGroupSetBits(xWifiEvents, WIFI_STA_BIT);
                failCount = 0;
            } else {
                xEventGroupClearBits(xWifiEvents, WIFI_STA_BIT);
                if (++failCount >= 3) {
                    LOG_NET("STA reconnecting (attempt %u)...", failCount);
                    WiFi.disconnect();
                    vTaskDelay(pdMS_TO_TICKS(1000));
                    WiFi.begin(cfg.staSSID, cfg.staPassword);
                    failCount = 0;
                }
            }
        }
        vTaskDelay(pdMS_TO_TICKS(Defaults::WIFI_CHECK_INTERVAL));
    }
}
