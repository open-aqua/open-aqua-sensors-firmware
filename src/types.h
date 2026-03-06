#pragma once
/**
 * types.h — Data structures and enumerations
 */

#include <Arduino.h>

enum class SensorStatus : uint8_t {
    OK = 0, WARNING, CRITICAL, SENSOR_ERROR, NOT_CONNECTED
};

enum class AlarmType : uint8_t {
    NONE = 0, PH_LOW, PH_HIGH, TEMP_LOW, TEMP_HIGH,
    SAL_LOW, SAL_HIGH, SENSOR_FAIL, NET_DOWN
};

struct __attribute__((packed)) RawSensorData {
    float    phVoltage;
    float    ecVoltage;
    float    temperature;
    bool     tempSensorOk;
    uint32_t timestamp;
    uint32_t sequenceNum;
};

struct __attribute__((packed)) ProcessedTelemetry {
    float ph, ecMs, salinity, sgravity, temperature, tds;
    float phVoltage, ecVoltage;
    SensorStatus phStatus, tempStatus, salinityStatus, overallStatus;
    uint32_t timestamp, sequenceNum, freeHeap, uptime;
};

struct Alarm {
    AlarmType type;
    float     value;
    float     threshold;
    uint32_t  timestamp;
};

struct DeviceConfig {
    char     staSSID[64];
    char     staPassword[64];
    char     backendUrl[256];
    char     apiKey[128];
    char     mqttHost[128];
    char     mqttUser[64];
    char     mqttPass[64];
    uint16_t mqttPort;
    bool     mqttEnabled;
    float    phCalV4, phCalV7;
    float    ecCalFactor, ecCalOffset;
    float    tempCalOffset;  // Temperature calibration offset in °C
    float    phAlarmLow, phAlarmHigh;
    float    tempAlarmLow, tempAlarmHigh;
    float    salAlarmLow, salAlarmHigh;
    uint32_t sensorIntervalMs;
    uint32_t telemetryIntervalMs;
    char     deviceName[64];
    char     deviceId[24];
    bool     buzzerEnabled;
};
