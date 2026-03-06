/**
 * processing_task.cpp — Calibration, conversion, alarm detection
 * Core 1, Priority 3
 */

#include "processing_task.h"
#include "../globals.h"
#include "../core/logger.h"
#include "../core/calc.h"

void processingTask(void* pvParams) {
    (void)pvParams;
    LOG_PROC("Started on core %d", xPortGetCoreID());

    constexpr int W = 5;
    float phW[W]={}, ecW[W]={}, tW[W]={};
    int wi = 0; bool wf = false;
    RawSensorData raw;

    for (;;) {
        if (xQueueReceive(xSensorQueue, &raw, pdMS_TO_TICKS(10000)) != pdTRUE)
            continue;

        phW[wi] = raw.phVoltage;
        ecW[wi] = raw.ecVoltage;
        tW[wi]  = raw.temperature;
        wi = (wi + 1) % W;
        if (wi == 0) wf = true;
        int c = wf ? W : wi;

        float aP=0, aE=0, aT=0;
        for (int i=0; i<c; i++) { aP+=phW[i]; aE+=ecW[i]; aT+=tW[i]; }
        aP/=c; aE/=c; aT/=c;

        float ph  = constrain(Calc::voltageToPh(aP), 0.0f, 14.0f);
        float ec  = Calc::voltageToEc(aE, aT);
        float sal = Calc::ecToSalinity(ec, aT);
        float sg  = Calc::salinityToSG(sal, aT);
        float tds = Calc::ecToTds(ec);

        auto pS = Calc::checkRange(ph, Defaults::PH_OPTIMAL_LOW,
            Defaults::PH_OPTIMAL_HIGH, cfg.phAlarmLow, cfg.phAlarmHigh);
        auto tS = raw.tempSensorOk
            ? Calc::checkRange(aT, Defaults::TEMP_OPTIMAL_LOW,
                Defaults::TEMP_OPTIMAL_HIGH, cfg.tempAlarmLow, cfg.tempAlarmHigh)
            : SensorStatus::SENSOR_ERROR;
        auto sS = Calc::checkRange(sal, Defaults::SAL_OPTIMAL_LOW,
            Defaults::SAL_OPTIMAL_HIGH, cfg.salAlarmLow, cfg.salAlarmHigh);

        auto ov = SensorStatus::OK;
        if (pS > ov) ov = pS;
        if (tS > ov) ov = tS;
        if (sS > ov) ov = sS;

        ProcessedTelemetry t = {
            .ph=ph, .ecMs=ec, .salinity=sal, .sgravity=sg,
            .temperature=aT, .tds=tds, .phVoltage=aP, .ecVoltage=aE,
            .phStatus=pS, .tempStatus=tS, .salinityStatus=sS, .overallStatus=ov,
            .timestamp=raw.timestamp, .sequenceNum=raw.sequenceNum,
            .freeHeap=esp_get_free_heap_size(), .uptime=(uint32_t)(millis()/1000)
        };

        memcpy((void*)&lastTelemetry, &t, sizeof(ProcessedTelemetry));
        xQueueOverwrite(xTelemetryQueue, &t);

        if (ov == SensorStatus::CRITICAL) {
            Alarm a = { AlarmType::NONE, 0, 0, raw.timestamp };
            if (pS == SensorStatus::CRITICAL) {
                a.type = ph < cfg.phAlarmLow ? AlarmType::PH_LOW : AlarmType::PH_HIGH;
                a.value = ph;
                a.threshold = ph < cfg.phAlarmLow ? cfg.phAlarmLow : cfg.phAlarmHigh;
            }
            xQueueSend(xAlarmQueue, &a, 0);
            digitalWrite(Pin::LED_ALARM, HIGH);
            if (cfg.buzzerEnabled) tone(Pin::BUZZER, 2000, 200);
        } else {
            digitalWrite(Pin::LED_ALARM, LOW);
        }

        LOG_PROC("pH=%.2f EC=%.2f Sal=%.1f SG=%.4f T=%.1fC [%s]",
            ph, ec, sal, sg, aT,
            ov==SensorStatus::OK ? "OK" : ov==SensorStatus::WARNING ? "WARN" : "CRIT");
    }
}
