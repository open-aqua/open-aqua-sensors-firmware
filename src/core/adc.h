#pragma once
/**
 * adc.h — Hardware-calibrated ADC reading for ESP32
 *
 * Uses esp_adc_cal for accurate voltage conversion
 * (corrects ESP32 ADC non-linearity above ~2.6V at 11dB).
 * Median + trimmed mean filtering (30 samples).
 */

#include <driver/gpio.h>
#include <esp_adc_cal.h>

void initAdc();
float readAdcVoltageCal(gpio_num_t pin, esp_adc_cal_characteristics_t* chars);
