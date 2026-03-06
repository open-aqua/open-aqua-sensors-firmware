#include "nvs_config.h"
#include "../globals.h"
#include "logger.h"

void configLoad() {
    xSemaphoreTake(xConfigMutex, portMAX_DELAY);
    prefs.begin("openaqua", true);

    strlcpy(cfg.staSSID,     prefs.getString("sta_ssid","").c_str(), sizeof(cfg.staSSID));
    strlcpy(cfg.staPassword, prefs.getString("sta_pass","").c_str(), sizeof(cfg.staPassword));
    strlcpy(cfg.backendUrl,  prefs.getString("backend",Defaults::BACKEND_URL).c_str(), sizeof(cfg.backendUrl));
    strlcpy(cfg.apiKey,      prefs.getString("api_key","").c_str(), sizeof(cfg.apiKey));
    strlcpy(cfg.mqttHost,    prefs.getString("mqtt_host","").c_str(), sizeof(cfg.mqttHost));
    cfg.mqttPort = prefs.getUShort("mqtt_port", 1883);
    strlcpy(cfg.mqttUser,    prefs.getString("mqtt_user","").c_str(), sizeof(cfg.mqttUser));
    strlcpy(cfg.mqttPass,    prefs.getString("mqtt_pass","").c_str(), sizeof(cfg.mqttPass));
    cfg.mqttEnabled   = prefs.getBool("mqtt_on", false);
    cfg.phCalV4       = prefs.getFloat("ph_v4", Defaults::PH_CAL_V4);
    cfg.phCalV7       = prefs.getFloat("ph_v7", Defaults::PH_CAL_V7);
    cfg.ecCalFactor   = prefs.getFloat("ec_factor", Defaults::EC_CAL_FACTOR);
    cfg.ecCalOffset   = prefs.getFloat("ec_offset", Defaults::EC_CAL_OFFSET);
    cfg.tempCalOffset = prefs.getFloat("temp_offset", Defaults::TEMP_CAL_OFFSET);
    cfg.phAlarmLow    = prefs.getFloat("ph_lo", Defaults::PH_CRITICAL_LOW);
    cfg.phAlarmHigh   = prefs.getFloat("ph_hi", Defaults::PH_CRITICAL_HIGH);
    cfg.tempAlarmLow  = prefs.getFloat("temp_lo", Defaults::TEMP_CRITICAL_LOW);
    cfg.tempAlarmHigh = prefs.getFloat("temp_hi", Defaults::TEMP_CRITICAL_HIGH);
    cfg.salAlarmLow   = prefs.getFloat("sal_lo", Defaults::SAL_CRITICAL_LOW);
    cfg.salAlarmHigh  = prefs.getFloat("sal_hi", Defaults::SAL_CRITICAL_HIGH);
    cfg.sensorIntervalMs    = prefs.getUInt("sens_int", Defaults::SENSOR_READ_INTERVAL);
    cfg.telemetryIntervalMs = prefs.getUInt("telem_int", Defaults::TELEMETRY_INTERVAL);
    strlcpy(cfg.deviceName,  prefs.getString("dev_name","OpenAqua-1").c_str(), sizeof(cfg.deviceName));
    cfg.buzzerEnabled = prefs.getBool("buzzer", false);

    String mac = WiFi.macAddress(); mac.replace(":","");
    strlcpy(cfg.deviceId, mac.c_str(), sizeof(cfg.deviceId));

    prefs.end();
    xSemaphoreGive(xConfigMutex);
    LOG_SYS("Config loaded: device=%s id=%s", cfg.deviceName, cfg.deviceId);
}

void configSave() {
    xSemaphoreTake(xConfigMutex, portMAX_DELAY);
    prefs.begin("openaqua", false);

    prefs.putString("sta_ssid", cfg.staSSID);
    prefs.putString("sta_pass", cfg.staPassword);
    prefs.putString("backend",  cfg.backendUrl);
    prefs.putString("api_key",  cfg.apiKey);
    prefs.putString("mqtt_host",cfg.mqttHost);
    prefs.putUShort("mqtt_port",cfg.mqttPort);
    prefs.putString("mqtt_user",cfg.mqttUser);
    prefs.putString("mqtt_pass",cfg.mqttPass);
    prefs.putBool("mqtt_on",    cfg.mqttEnabled);
    prefs.putFloat("ph_v4",     cfg.phCalV4);
    prefs.putFloat("ph_v7",     cfg.phCalV7);
    prefs.putFloat("ec_factor", cfg.ecCalFactor);
    prefs.putFloat("ec_offset", cfg.ecCalOffset);
    prefs.putFloat("temp_offset", cfg.tempCalOffset);
    prefs.putFloat("ph_lo",     cfg.phAlarmLow);
    prefs.putFloat("ph_hi",     cfg.phAlarmHigh);
    prefs.putFloat("temp_lo",   cfg.tempAlarmLow);
    prefs.putFloat("temp_hi",   cfg.tempAlarmHigh);
    prefs.putFloat("sal_lo",    cfg.salAlarmLow);
    prefs.putFloat("sal_hi",    cfg.salAlarmHigh);
    prefs.putUInt("sens_int",   cfg.sensorIntervalMs);
    prefs.putUInt("telem_int",  cfg.telemetryIntervalMs);
    prefs.putString("dev_name", cfg.deviceName);
    prefs.putBool("buzzer",     cfg.buzzerEnabled);

    prefs.end();
    xSemaphoreGive(xConfigMutex);
    LOG_SYS("Config saved to NVS");
}
