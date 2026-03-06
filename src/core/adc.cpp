#include "adc.h"
#include "../globals.h"
#include "logger.h"

void initAdc() {
    analogReadResolution(Defaults::ADC_RESOLUTION);
    analogSetAttenuation(ADC_11db);

    auto t1 = esp_adc_cal_characterize(
        ADC_UNIT_1, ADC_ATTEN_DB_12, ADC_WIDTH_BIT_12, 1100, &adcCharsPh);
    LOG_SENSOR("ADC pH  (GPIO%d) cal: %s", Pin::PH_SENSOR,
        t1==ESP_ADC_CAL_VAL_EFUSE_TP ? "eFuse TP" :
        t1==ESP_ADC_CAL_VAL_EFUSE_VREF ? "eFuse Vref" : "Default");

    auto t2 = esp_adc_cal_characterize(
        ADC_UNIT_1, ADC_ATTEN_DB_12, ADC_WIDTH_BIT_12, 1100, &adcCharsEc);
    LOG_SENSOR("ADC EC  (GPIO%d) cal: %s", Pin::EC_SENSOR,
        t2==ESP_ADC_CAL_VAL_EFUSE_TP ? "eFuse TP" :
        t2==ESP_ADC_CAL_VAL_EFUSE_VREF ? "eFuse Vref" : "Default");
}

float readAdcVoltageCal(gpio_num_t pin, esp_adc_cal_characteristics_t* chars) {
    constexpr int N = Defaults::ADC_SAMPLES;
    uint32_t samples[N];

    for (int i = 0; i < N; i++) {
        samples[i] = analogRead(pin);
        delayMicroseconds(500);
    }

    // Sort for median-based trimming
    for (int i = 0; i < N-1; i++)
        for (int j = i+1; j < N; j++)
            if (samples[j] < samples[i]) {
                uint32_t t = samples[i];
                samples[i] = samples[j];
                samples[j] = t;
            }

    // Trimmed mean: discard top/bottom 20%, average middle 60%
    int s = N / 5, e = N - s;
    uint32_t sum = 0;
    for (int i = s; i < e; i++) sum += samples[i];
    uint32_t avg = sum / (e - s);

    // Use esp_adc_cal for linearized millivolt conversion
    return esp_adc_cal_raw_to_voltage(avg, chars) / 1000.0f;
}
