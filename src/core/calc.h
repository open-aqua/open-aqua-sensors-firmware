#pragma once
/**
 * calc.h — Scientific calculations for marine aquarium
 *
 * pH:       2-point linear calibration (voltage -> pH)
 * EC:       DFRobot TDS polynomial with temperature compensation
 * Salinity: PSS-78 (UNESCO Practical Salinity Scale)
 * SG:       Millero & Poisson (1981) density formula
 * TDS:      EC * 650 conversion factor for seawater
 */

#include "../globals.h"
#include <math.h>

namespace Calc {

    /** Voltage -> pH via 2-point linear interpolation */
    inline float voltageToPh(float v) {
        float slope = 3.0f / (cfg.phCalV7 - cfg.phCalV4);
        return 4.0f + slope * (v - cfg.phCalV4);
    }

    /** Voltage -> EC (mS/cm) with temperature compensation to 25C */
    inline float voltageToEc(float v, float tempC) {
        float tc = 1.0f + Defaults::EC_TEMP_COEFF * (tempC - 25.0f);
        float cv = v / tc;
        float ec = 133.42f*cv*cv*cv - 255.86f*cv*cv + 857.39f*cv;
        return max(0.0f, (ec * cfg.ecCalFactor + cfg.ecCalOffset) / 1000.0f);
    }

    /** EC (mS/cm) -> Salinity (ppt) via PSS-78 */
    inline float ecToSalinity(float ecMs, float tempC) {
        float R   = ecMs / 42.914f;
        float rT  = 0.6766097f + 0.0200564f*tempC
                   + 1.104259e-4f*tempC*tempC
                   - 6.9698e-7f*tempC*tempC*tempC;
        float rRt = R / rT;
        float sr  = sqrtf(max(0.0f, rRt));
        return max(0.0f,
            0.008f - 0.1692f*sr + 25.3851f*rRt
            + 14.0941f*powf(rRt,1.5f)
            - 7.0261f*rRt*rRt + 2.7081f*powf(rRt,2.5f));
    }

    /** Salinity (ppt) + Temp -> Specific Gravity (Millero & Poisson 1981) */
    inline float salinityToSG(float sal, float tempC) {
        float rw  = 999.842594f + 6.793952e-2f*tempC
                   - 9.09529e-3f*tempC*tempC
                   + 1.001685e-4f*tempC*tempC*tempC;
        float rsw = rw + (0.824493f - 4.0899e-3f*tempC)*sal
                       + (-5.72466e-3f + 1.0227e-4f*tempC)*powf(sal,1.5f);
        return rsw / 999.975f;
    }

    /** EC (mS/cm) -> TDS (mg/L) */
    inline float ecToTds(float ecMs) { return ecMs * 650.0f; }

    /** Range check helper */
    inline SensorStatus checkRange(float v, float oL, float oH, float cL, float cH) {
        if (v >= oL && v <= oH) return SensorStatus::OK;
        if (v >= cL && v <= cH) return SensorStatus::WARNING;
        return SensorStatus::CRITICAL;
    }
}
