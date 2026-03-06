/**
 * globals.cpp — Definitions of shared objects
 */

#include "globals.h"

QueueHandle_t       xSensorQueue    = nullptr;
QueueHandle_t       xTelemetryQueue = nullptr;
QueueHandle_t       xAlarmQueue     = nullptr;
EventGroupHandle_t  xWifiEvents     = nullptr;
SemaphoreHandle_t   xConfigMutex    = nullptr;
SemaphoreHandle_t   xSerialMutex    = nullptr;

OneWire             oneWire(Pin::DS18B20);
DallasTemperature   tempSensors(&oneWire);
WiFiClient          wifiClient;
PubSubClient        mqttClient(wifiClient);
WebServer           webServer(80);
Preferences         prefs;

esp_adc_cal_characteristics_t adcCharsPh;
esp_adc_cal_characteristics_t adcCharsEc;

DeviceConfig             cfg;
volatile ProcessedTelemetry lastTelemetry;
volatile uint32_t        seqCounter    = 0;
volatile uint32_t        offlineCount  = 0;
volatile bool            otaInProgress = false;
