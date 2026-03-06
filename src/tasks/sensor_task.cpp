/**
 * sensor_task.cpp — Raw sensor reading (Core 1, Priority 4)
 *
 * Reads pH (ADC1_CH6), EC (ADC1_CH7), and DS18B20 temperature.
 * Sends RawSensorData to xSensorQueue every cfg.sensorIntervalMs.
 */

#include "sensor_task.h"
#include "../globals.h"
#include "../core/logger.h"
#include "../core/adc.h"

void sensorTask(void* pvParams) {
    (void)pvParams;
    LOG_SENSOR("Started on core %d", xPortGetCoreID());

    initAdc();

    // Initialize DS18B20 with timeout protection
    bool tempSensorAvailable = false;
    LOG_SENSOR("Initializing DS18B20 on D2/GPIO%d...", Pin::DS18B20);

    tempSensors.begin();
    vTaskDelay(pdMS_TO_TICKS(100)); // Give sensor time to initialize

    int deviceCount = tempSensors.getDeviceCount();
    if (deviceCount > 0) {
        tempSensors.setResolution(12);
        tempSensors.setWaitForConversion(false);
        tempSensorAvailable = true;
        LOG_SENSOR("DS18B20: %d device(s) found - OK", deviceCount);
    } else {
        LOG_SENSOR("DS18B20: No devices found! Check wiring & 4.7k pull-up resistor");
        LOG_SENSOR("DS18B20: Continuing with fallback temperature (25C)");
    }

    LOG_SENSOR("pH  -> A3/GPIO%d (ADC1_CH6)", Pin::PH_SENSOR);
    LOG_SENSOR("EC  -> A2/GPIO%d (ADC1_CH7)", Pin::EC_SENSOR);

    for (;;) {
        // Read ADC sensors (always work)
        float phV = readAdcVoltageCal(Pin::PH_SENSOR, &adcCharsPh);
        float ecV = readAdcVoltageCal(Pin::EC_SENSOR, &adcCharsEc);

        // Read temperature sensor with timeout protection
        float temp = 25.0f; // Default fallback
        bool tempOk = false;

        if (tempSensorAvailable) {
            tempSensors.requestTemperatures();
            vTaskDelay(pdMS_TO_TICKS(100)); // Wait for conversion with timeout

            temp = tempSensors.getTempCByIndex(0);
            tempOk = (temp > -50.0f && temp < 85.0f);

            if (tempOk) {
                // Apply calibration offset
                temp += cfg.tempCalOffset;
            } else {
                temp = 25.0f;
                LOG_SENSOR("DS18B20 read error — using fallback 25C");
            }
        }

        RawSensorData raw = {
            .phVoltage    = phV,
            .ecVoltage    = ecV,
            .temperature  = temp,
            .tempSensorOk = tempOk,
            .timestamp    = (uint32_t)millis(),
            .sequenceNum  = ++seqCounter
        };

        if (xQueueSend(xSensorQueue, &raw, pdMS_TO_TICKS(100)) != pdTRUE) {
            LOG_SENSOR("Queue full — dropped #%u", raw.sequenceNum);
        }

        digitalWrite(Pin::LED_STATUS, HIGH);
        vTaskDelay(pdMS_TO_TICKS(30));
        digitalWrite(Pin::LED_STATUS, LOW);

        vTaskDelay(pdMS_TO_TICKS(cfg.sensorIntervalMs));
    }
}
