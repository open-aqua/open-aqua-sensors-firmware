# Calibration Guide

## pH Probe — 2-Point Calibration

### Materials
- pH 4.01 buffer solution
- pH 6.86 (or 7.01) buffer solution
- Distilled water for rinsing

### Procedure

1. Connect to WiFi AP: `OpenAqua-Setup` (password: `aqua2025!`)
2. Open `http://192.168.4.1/api/v1/status` in browser
3. Note the `ph_voltage` field

**Buffer pH 4.01:**
- Rinse probe, immerse in pH 4.01 buffer, wait 2 min
- Record `ph_voltage` (e.g. 3.05V)

**Buffer pH 6.86:**
- Rinse probe, immerse in pH 6.86 buffer, wait 2 min
- Record `ph_voltage` (e.g. 2.50V)

**Save:**
```bash
curl -X POST http://192.168.4.1/api/v1/config \
  -H "Content-Type: application/json" \
  -d '{"ph_cal_v4": 3.05, "ph_cal_v7": 2.50}'
```

## EC Probe

Use known EC calibration solution (1413 uS/cm or 12.88 mS/cm).
Adjust `ec_cal_factor` via `/api/v1/config` until displayed EC matches.

## Temperature

DS18B20 is factory-calibrated to ±0.5°C. Verify against reference thermometer.
