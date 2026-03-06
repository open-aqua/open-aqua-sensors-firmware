#pragma once
/**
 * logger.h — Thread-safe logging macros
 */

#include "../globals.h"

#define LOG_TAG(tag, fmt, ...) do { \
    if (xSemaphoreTake(xSerialMutex, pdMS_TO_TICKS(100)) == pdTRUE) { \
        Serial.printf("[%8lu][%-5s] " fmt "\n", millis(), tag, ##__VA_ARGS__); \
        xSemaphoreGive(xSerialMutex); \
    } \
} while(0)

#define LOG_SENSOR(fmt, ...) LOG_TAG("SENS", fmt, ##__VA_ARGS__)
#define LOG_PROC(fmt, ...)   LOG_TAG("PROC", fmt, ##__VA_ARGS__)
#define LOG_NET(fmt, ...)    LOG_TAG("NET",  fmt, ##__VA_ARGS__)
#define LOG_MQTT(fmt, ...)   LOG_TAG("MQTT", fmt, ##__VA_ARGS__)
#define LOG_SYS(fmt, ...)    LOG_TAG("SYS",  fmt, ##__VA_ARGS__)
#define LOG_OTA(fmt, ...)    LOG_TAG("OTA",  fmt, ##__VA_ARGS__)
#define LOG_WEB(fmt, ...)    LOG_TAG("WEB",  fmt, ##__VA_ARGS__)
