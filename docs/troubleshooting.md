# Troubleshooting

## pH reads 0 or 14 constantly
- Check wiring: Po -> A3/GPIO34
- Verify BNC connector is seated
- Probe must be in liquid

## EC reads 0
- Probe must be submerged
- Check wiring to A2/GPIO35
- Try increasing `ec_cal_factor`

## Temperature shows 25°C (fallback)
- DS18B20 not detected on D2/GPIO26
- Check 4.7kΩ pullup resistor (DATA -> 3.3V)
- Serial log: "DS18B20: 0 found"

## Cannot connect to config AP
- SSID: `OpenAqua-Setup`, Password: `aqua2025!`
- Max 4 clients
- Try power cycling

## MQTT not connecting
- Check `mqtt_host` and `mqtt_port`
- Verify broker authentication (user/pass)
- Serial log shows MQTT state codes

## Erratic ADC readings
- A0, A1 DO NOT WORK with WiFi — use A2-A5
- Check USB power stability
- Increase `ADC_SAMPLES` in config.h

## OTA update fails
- ESP32 must be on same network
- Password: `openaqua-ota`
- Needs ~1.5MB free flash

## HTTP POST returns 401
- Set `api_key` via config endpoint to match server's `API_KEYS`
```bash
curl -X POST http://192.168.4.1/api/v1/config \
  -H "Content-Type: application/json" \
  -d '{"api_key": "your-api-key-from-server"}'
```
