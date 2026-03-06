#pragma once
/**
 * globals.h — Shared RTOS primitives and hardware objects
 */

#include <freertos/FreeRTOS.h>
#include <freertos/queue.h>
#include <freertos/event_groups.h>
#include <freertos/semphr.h>
#include <OneWire.h>
#include <DallasTemperature.h>
#include <PubSubClient.h>
#include <WebServer.h>
#include <Preferences.h>
#include <WiFi.h>
#include <esp_adc_cal.h>

#include "config.h"
#include "types.h"

// RTOS queues & synchronization
extern QueueHandle_t       xSensorQueue;
extern QueueHandle_t       xTelemetryQueue;
extern QueueHandle_t       xAlarmQueue;
extern EventGroupHandle_t  xWifiEvents;
extern SemaphoreHandle_t   xConfigMutex;
extern SemaphoreHandle_t   xSerialMutex;

// Hardware
extern OneWire             oneWire;
extern DallasTemperature   tempSensors;
extern WiFiClient          wifiClient;
extern PubSubClient        mqttClient;
extern WebServer           webServer;
extern Preferences         prefs;

// ADC calibration (hardware eFuse)
extern esp_adc_cal_characteristics_t adcCharsPh;
extern esp_adc_cal_characteristics_t adcCharsEc;

// Shared state
extern DeviceConfig             cfg;
extern volatile ProcessedTelemetry lastTelemetry;
extern volatile uint32_t        seqCounter;
extern volatile uint32_t        offlineCount;
extern volatile bool            otaInProgress;
