# Wiring Guide — ESP32 D1 R32

## Connections

| Sensor | Board Pin | GPIO | ADC Channel | Notes |
|--------|-----------|------|-------------|-------|
| pH Probe (PH-4502C) | A3 | GPIO34 | ADC1_CH6 | Analog output (Po) |
| EC/TDS Probe | A2 | GPIO35 | ADC1_CH7 | Analog output |
| DS18B20 Temperature | D2 | GPIO26 | — | OneWire, needs 4.7kΩ pullup to 3.3V |
| Status LED | A0 | GPIO2 | — | Onboard (heartbeat) |
| Alarm LED | D6 | GPIO27 | — | External red LED + 220Ω |
| Buzzer | D7 | GPIO14 | — | Piezo (optional) |

## Wiring Diagram

```
D1 R32                   Sensors
────────                 ────────
3.3V ────────┬────────── PH-4502C VCC
             ├────────── EC Module VCC
             └───[4.7kΩ]─── DS18B20 DATA (pullup)

GND  ────────┬────────── PH-4502C GND
             ├────────── EC Module GND
             └────────── DS18B20 GND

A3 / GPIO34 ──────────── PH-4502C Po (analog out)
A2 / GPIO35 ──────────── EC/TDS Module analog out
D2 / GPIO26 ──────────── DS18B20 DATA

D6 / GPIO27 ──[220Ω]──── LED (+) ── GND
D7 / GPIO14 ──────────── Buzzer (+) ── GND
```

## ADC2 Warning

**DO NOT connect analog sensors to A0 (GPIO2) or A1 (GPIO4).**

These pins use ADC2, which is disabled when WiFi is active on ESP32.
Readings will return random values. Always use A2-A5 (ADC1).
