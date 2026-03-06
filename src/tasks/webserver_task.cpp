/**
 * webserver_task.cpp — JSON API config panel (Core 0, Priority 1)
 *
 * Endpoints:
 *   GET  /api/v1/status   — live readings + system status
 *   GET  /api/v1/config   — current configuration
 *   POST /api/v1/config   — update configuration (partial)
 *   GET  /api/v1/device   — hardware info + pinout
 *   POST /api/v1/restart  — reboot device
 */

#include "webserver_task.h"
#include "../globals.h"
#include "../core/logger.h"
#include "../core/nvs_config.h"
#include <ArduinoJson.h>

static void setupRoutes() {

    webServer.on("/", HTTP_GET, []() {
        webServer.send_P(200, "text/html", R"rawhtml(
<!DOCTYPE html>
<html lang="pl">
<head>
<meta charset="UTF-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>OpenAqua - Panel Sterowania</title>
<style>
*{margin:0;padding:0;box-sizing:border-box}
body{font-family:'Segoe UI',Tahoma,Geneva,Verdana,sans-serif;background:linear-gradient(135deg,#667eea 0%,#764ba2 100%);min-height:100vh;padding:20px}
.container{max-width:1200px;margin:0 auto}
.card{background:#fff;border-radius:12px;padding:24px;margin-bottom:20px;box-shadow:0 4px 6px rgba(0,0,0,0.1)}
h1{color:#fff;text-align:center;margin-bottom:30px;font-size:2.5em;text-shadow:2px 2px 4px rgba(0,0,0,0.2)}
h2{color:#333;margin-bottom:16px;border-bottom:2px solid #667eea;padding-bottom:8px}
.sensor-grid{display:grid;grid-template-columns:repeat(auto-fit,minmax(200px,1fr));gap:16px;margin-bottom:20px}
.sensor-box{background:linear-gradient(135deg,#667eea,#764ba2);color:#fff;padding:20px;border-radius:8px;text-align:center}
.sensor-box .value{font-size:2em;font-weight:bold;margin:10px 0}
.sensor-box .label{font-size:0.9em;opacity:0.9}
.sensor-box .unit{font-size:0.8em;opacity:0.8}
.status{display:inline-block;padding:4px 12px;border-radius:20px;font-size:0.85em;font-weight:bold}
.status.ok{background:#4caf50;color:#fff}
.status.warn{background:#ff9800;color:#fff}
.status.crit{background:#f44336;color:#fff}
.form-group{margin-bottom:16px}
label{display:block;margin-bottom:6px;color:#555;font-weight:500}
input,select{width:100%;padding:10px;border:1px solid #ddd;border-radius:6px;font-size:14px}
input:focus,select:focus{outline:none;border-color:#667eea}
button{background:linear-gradient(135deg,#667eea,#764ba2);color:#fff;border:none;padding:12px 24px;border-radius:6px;cursor:pointer;font-size:16px;font-weight:500;width:100%;transition:transform .2s}
button:hover{transform:translateY(-2px)}
button:active{transform:translateY(0)}
.info-grid{display:grid;grid-template-columns:1fr 1fr;gap:8px;font-size:0.9em}
.info-row{display:flex;justify-content:space-between;padding:8px;background:#f5f5f5;border-radius:4px}
.info-row span:first-child{font-weight:500;color:#555}
.loading{text-align:center;color:#666;padding:20px}
.success{background:#4caf50;color:#fff;padding:12px;border-radius:6px;margin-bottom:16px;display:none}
.error{background:#f44336;color:#fff;padding:12px;border-radius:6px;margin-bottom:16px;display:none}
@media(max-width:768px){h1{font-size:1.8em}.sensor-grid{grid-template-columns:1fr}.info-grid{grid-template-columns:1fr}}
</style>
</head>
<body>
<div class="container">
<h1>🐠 OpenAqua</h1>

<div class="card">
<h2>📊 Odczyty Czujników</h2>
<div id="sensors" class="loading">Ładowanie danych...</div>
</div>

<div class="card">
<h2>📡 Konfiguracja WiFi</h2>
<div id="wifiMsg"></div>
<button onclick="scanWifi()" style="margin-bottom:16px">🔍 Skanuj sieci WiFi</button>
<form id="wifiForm">
<div class="form-group">
<label>Wybierz sieć WiFi</label>
<select id="ssid" required>
<option value="">-- Wybierz lub wpisz poniżej --</option>
</select>
</div>
<div class="form-group">
<label>Lub wpisz ręcznie SSID</label>
<input type="text" id="manualSsid" placeholder="Nazwa sieci (opcjonalnie)">
</div>
<div class="form-group">
<label>Hasło WiFi</label>
<input type="password" id="pass" required placeholder="Hasło do sieci">
</div>
<button type="submit">💾 Zapisz i Połącz</button>
</form>
</div>

<div class="card">
<h2>ℹ️ Informacje o Urządzeniu</h2>
<div id="device" class="loading">Ładowanie...</div>
</div>
</div>

<script>
function scanWifi(){
const btn=event.target;
btn.disabled=true;btn.textContent='🔄 Skanowanie...';
fetch('/api/v1/wifi/scan').then(r=>r.json()).then(d=>{
const sel=document.getElementById('ssid');
sel.innerHTML='<option value="">-- Wybierz sieć --</option>';
d.networks.forEach(n=>{
const opt=document.createElement('option');
opt.value=n.ssid;
const bars=n.rssi>-60?'📶':n.rssi>-70?'📶📶':n.rssi>-80?'📶📶📶':'📶📶📶📶';
const lock=n.encryption==='secured'?'🔒':'🔓';
opt.textContent=`${n.ssid} ${bars} ${lock} (${n.rssi}dBm)`;
sel.appendChild(opt);
});
btn.disabled=false;btn.textContent='🔍 Skanuj sieci WiFi';
}).catch(()=>{btn.disabled=false;btn.textContent='❌ Błąd skanowania';});
}

function fetchData(){
fetch('/api/v1/status').then(r=>r.json()).then(d=>{
const st=(s)=>s==0?'ok':s==1?'warn':'crit';
const stl=(s)=>s==0?'OK':s==1?'UWAGA':'KRYTYCZNY';
document.getElementById('sensors').innerHTML=`
<div class="sensor-grid">
<div class="sensor-box">
<div class="label">pH</div>
<div class="value">${d.ph.toFixed(2)}</div>
<div class="unit"><span class="status ${st(d.ph_status)}">${stl(d.ph_status)}</span></div>
</div>
<div class="sensor-box">
<div class="label">Temperatura</div>
<div class="value">${d.temperature.toFixed(1)}</div>
<div class="unit">°C <span class="status ${st(d.temp_status)}">${stl(d.temp_status)}</span></div>
</div>
<div class="sensor-box">
<div class="label">Zasolenie</div>
<div class="value">${d.salinity_ppt.toFixed(1)}</div>
<div class="unit">ppt <span class="status ${st(d.sal_status)}">${stl(d.sal_status)}</span></div>
</div>
<div class="sensor-box">
<div class="label">EC</div>
<div class="value">${d.ec_ms.toFixed(2)}</div>
<div class="unit">mS/cm</div>
</div>
<div class="sensor-box">
<div class="label">Gęstość Właściwa</div>
<div class="value">${d.sg.toFixed(4)}</div>
<div class="unit">SG</div>
</div>
<div class="sensor-box">
<div class="label">TDS</div>
<div class="value">${d.tds_ppm.toFixed(0)}</div>
<div class="unit">ppm</div>
</div>
</div>
<div style="margin-top:20px;text-align:center">
<span class="status ${st(d.overall)}" style="font-size:1.1em;padding:8px 20px">Status: ${stl(d.overall)}</span>
<div style="margin-top:10px;color:#666;font-size:0.9em">
WiFi: ${d.wifi_sta?'✅ Połączono':'❌ Rozłączono'} |
Uptime: ${Math.floor(d.uptime_s/3600)}h ${Math.floor((d.uptime_s%3600)/60)}m
</div>
</div>
`;
}).catch(()=>{document.getElementById('sensors').innerHTML='<p style="color:red">Błąd ładowania danych</p>'});

fetch('/api/v1/device').then(r=>r.json()).then(d=>{
document.getElementById('device').innerHTML=`
<div class="info-grid">
<div class="info-row"><span>Nazwa:</span><span>${d.device_name}</span></div>
<div class="info-row"><span>Firmware:</span><span>${d.firmware}</span></div>
<div class="info-row"><span>Chip:</span><span>${d.chip}</span></div>
<div class="info-row"><span>CPU:</span><span>${d.cpu_freq} MHz</span></div>
<div class="info-row"><span>IP AP:</span><span>${d.ip_ap}</span></div>
<div class="info-row"><span>IP STA:</span><span>${d.ip_sta}</span></div>
<div class="info-row"><span>MAC:</span><span>${d.mac}</span></div>
<div class="info-row"><span>Pamięć RAM:</span><span>${(d.free_heap/1024).toFixed(1)} KB</span></div>
</div>
`;
}).catch(()=>{document.getElementById('device').innerHTML='<p style="color:red">Błąd ładowania</p>'});
}

document.getElementById('wifiForm').onsubmit=function(e){
e.preventDefault();
const msg=document.getElementById('wifiMsg');
const manual=document.getElementById('manualSsid').value;
const selected=document.getElementById('ssid').value;
const ssid=manual.trim()!==''?manual:selected;
if(!ssid){msg.className='error';msg.style.display='block';msg.textContent='❌ Wybierz lub wpisz SSID!';return false;}
const data={sta_ssid:ssid,sta_pass:document.getElementById('pass').value};
msg.className='loading';msg.textContent='Zapisywanie...';
fetch('/api/v1/config',{method:'POST',headers:{'Content-Type':'application/json'},body:JSON.stringify(data)})
.then(r=>r.json()).then(d=>{
msg.className='success';msg.style.display='block';
msg.textContent='✅ Zapisano! Urządzenie połączy się z siecią WiFi. Restart za 5s...';
setTimeout(()=>fetch('/api/v1/restart',{method:'POST'}),5000);
}).catch(()=>{msg.className='error';msg.style.display='block';msg.textContent='❌ Błąd zapisu!'});
return false;
};

fetchData();
setInterval(fetchData,30000);
</script>
</body>
</html>
)rawhtml");
    });

    webServer.on("/api/v1/status", HTTP_GET, []() {
        ProcessedTelemetry t;
        memcpy(&t, (void*)&lastTelemetry, sizeof(ProcessedTelemetry));
        StaticJsonDocument<640> doc;
        doc["ph"]=t.ph; doc["ec_ms"]=t.ecMs; doc["salinity_ppt"]=t.salinity;
        doc["sg"]=t.sgravity; doc["temperature"]=t.temperature; doc["tds_ppm"]=t.tds;
        doc["ph_voltage"]=t.phVoltage; doc["ec_voltage"]=t.ecVoltage;
        doc["ph_status"]=(uint8_t)t.phStatus;
        doc["temp_status"]=(uint8_t)t.tempStatus;
        doc["sal_status"]=(uint8_t)t.salinityStatus;
        doc["overall"]=(uint8_t)t.overallStatus;
        doc["seq"]=t.sequenceNum; doc["free_heap"]=t.freeHeap;
        doc["uptime_s"]=t.uptime;
        doc["device_id"]=cfg.deviceId; doc["device_name"]=cfg.deviceName;
        doc["board"]="ESP32 D1 R32";

        EventBits_t b = xEventGroupGetBits(xWifiEvents);
        doc["wifi_sta"]=(bool)(b & WIFI_STA_BIT);
        doc["mqtt"]=(bool)(b & MQTT_BIT);
        doc["offline_buf"]=offlineCount;
        doc["rssi"]=WiFi.RSSI();

        String json; serializeJson(doc, json);
        webServer.send(200, "application/json", json);
    });

    webServer.on("/api/v1/config", HTTP_GET, []() {
        StaticJsonDocument<768> doc;
        doc["sta_ssid"]=cfg.staSSID;
        doc["backend_url"]=cfg.backendUrl;
        doc["mqtt_host"]=cfg.mqttHost;
        doc["mqtt_port"]=cfg.mqttPort;
        doc["mqtt_enabled"]=cfg.mqttEnabled;
        doc["ph_cal_v4"]=cfg.phCalV4;
        doc["ph_cal_v7"]=cfg.phCalV7;
        doc["ec_cal_factor"]=cfg.ecCalFactor;
        doc["ec_cal_offset"]=cfg.ecCalOffset;
        doc["temp_cal_offset"]=cfg.tempCalOffset;
        doc["ph_alarm_low"]=cfg.phAlarmLow;
        doc["ph_alarm_high"]=cfg.phAlarmHigh;
        doc["temp_alarm_low"]=cfg.tempAlarmLow;
        doc["temp_alarm_high"]=cfg.tempAlarmHigh;
        doc["sal_alarm_low"]=cfg.salAlarmLow;
        doc["sal_alarm_high"]=cfg.salAlarmHigh;
        doc["sensor_interval"]=cfg.sensorIntervalMs;
        doc["telemetry_interval"]=cfg.telemetryIntervalMs;
        doc["device_name"]=cfg.deviceName;
        doc["buzzer_enabled"]=cfg.buzzerEnabled;

        String json; serializeJson(doc, json);
        webServer.send(200, "application/json", json);
    });

    webServer.on("/api/v1/config", HTTP_POST, []() {
        if (!webServer.hasArg("plain")) {
            webServer.send(400, "application/json", R"({"error":"empty body"})");
            return;
        }
        StaticJsonDocument<768> doc;
        if (deserializeJson(doc, webServer.arg("plain"))) {
            webServer.send(400, "application/json", R"({"error":"invalid JSON"})");
            return;
        }

        if (doc.containsKey("sta_ssid"))         strlcpy(cfg.staSSID, doc["sta_ssid"], sizeof(cfg.staSSID));
        if (doc.containsKey("sta_pass"))         strlcpy(cfg.staPassword, doc["sta_pass"], sizeof(cfg.staPassword));
        if (doc.containsKey("backend_url"))      strlcpy(cfg.backendUrl, doc["backend_url"], sizeof(cfg.backendUrl));
        if (doc.containsKey("api_key"))          strlcpy(cfg.apiKey, doc["api_key"], sizeof(cfg.apiKey));
        if (doc.containsKey("mqtt_host"))        strlcpy(cfg.mqttHost, doc["mqtt_host"], sizeof(cfg.mqttHost));
        if (doc.containsKey("mqtt_port"))        cfg.mqttPort = doc["mqtt_port"];
        if (doc.containsKey("mqtt_user"))        strlcpy(cfg.mqttUser, doc["mqtt_user"], sizeof(cfg.mqttUser));
        if (doc.containsKey("mqtt_pass"))        strlcpy(cfg.mqttPass, doc["mqtt_pass"], sizeof(cfg.mqttPass));
        if (doc.containsKey("mqtt_enabled"))     cfg.mqttEnabled = doc["mqtt_enabled"];
        if (doc.containsKey("ph_cal_v4"))        cfg.phCalV4 = doc["ph_cal_v4"];
        if (doc.containsKey("ph_cal_v7"))        cfg.phCalV7 = doc["ph_cal_v7"];
        if (doc.containsKey("ec_cal_factor"))    cfg.ecCalFactor = doc["ec_cal_factor"];
        if (doc.containsKey("ec_cal_offset"))    cfg.ecCalOffset = doc["ec_cal_offset"];
        if (doc.containsKey("temp_cal_offset"))  cfg.tempCalOffset = doc["temp_cal_offset"];
        if (doc.containsKey("ph_alarm_low"))     cfg.phAlarmLow = doc["ph_alarm_low"];
        if (doc.containsKey("ph_alarm_high"))    cfg.phAlarmHigh = doc["ph_alarm_high"];
        if (doc.containsKey("temp_alarm_low"))   cfg.tempAlarmLow = doc["temp_alarm_low"];
        if (doc.containsKey("temp_alarm_high"))  cfg.tempAlarmHigh = doc["temp_alarm_high"];
        if (doc.containsKey("sal_alarm_low"))    cfg.salAlarmLow = doc["sal_alarm_low"];
        if (doc.containsKey("sal_alarm_high"))   cfg.salAlarmHigh = doc["sal_alarm_high"];
        if (doc.containsKey("sensor_interval"))  cfg.sensorIntervalMs = doc["sensor_interval"];
        if (doc.containsKey("telemetry_interval")) cfg.telemetryIntervalMs = doc["telemetry_interval"];
        if (doc.containsKey("device_name"))      strlcpy(cfg.deviceName, doc["device_name"], sizeof(cfg.deviceName));
        if (doc.containsKey("buzzer_enabled"))   cfg.buzzerEnabled = doc["buzzer_enabled"];

        configSave();
        webServer.send(200, "application/json", R"({"status":"saved","restart_required":true})");
    });

    webServer.on("/api/v1/device", HTTP_GET, []() {
        StaticJsonDocument<512> doc;
        doc["device_id"]=cfg.deviceId; doc["device_name"]=cfg.deviceName;
        doc["board"]="ESP32 D1 R32"; doc["firmware"]=OPENAQUA_VERSION;
        doc["chip"]=ESP.getChipModel(); doc["cpu_freq"]=ESP.getCpuFreqMHz();
        doc["flash_size"]=ESP.getFlashChipSize();
        doc["free_heap"]=esp_get_free_heap_size();
        doc["min_heap"]=esp_get_minimum_free_heap_size();
        doc["uptime"]=millis()/1000;
        doc["ip_sta"]=WiFi.localIP().toString();
        doc["ip_ap"]=WiFi.softAPIP().toString();
        doc["rssi"]=WiFi.RSSI(); doc["mac"]=WiFi.macAddress();

        auto p = doc.createNestedObject("pinout");
        p["ph_adc"]="A3/GPIO34 (ADC1_CH6)";
        p["ec_adc"]="A2/GPIO35 (ADC1_CH7)";
        p["ds18b20"]="D2/GPIO26 (OneWire)";
        p["led_status"]="A0/GPIO2 (onboard)";
        p["led_alarm"]="D6/GPIO27";
        p["buzzer"]="D7/GPIO14";
        p["orp_reserved"]="A4/GPIO36 (ADC1_CH0)";
        p["do_reserved"]="A5/GPIO39 (ADC1_CH3)";
        p["i2c_scl"]="SCL/GPIO22";
        p["i2c_sda"]="SDA/GPIO21";

        String json; serializeJson(doc, json);
        webServer.send(200, "application/json", json);
    });

    webServer.on("/api/v1/restart", HTTP_POST, []() {
        webServer.send(200, "application/json", R"({"status":"restarting"})");
        vTaskDelay(pdMS_TO_TICKS(500));
        ESP.restart();
    });

    webServer.on("/api/v1/wifi/scan", HTTP_GET, []() {
        int n = WiFi.scanNetworks();
        StaticJsonDocument<2048> doc;
        JsonArray networks = doc.createNestedArray("networks");

        for (int i = 0; i < n && i < 20; i++) {
            JsonObject net = networks.createNestedObject();
            net["ssid"] = WiFi.SSID(i);
            net["rssi"] = WiFi.RSSI(i);
            net["encryption"] = (WiFi.encryptionType(i) == WIFI_AUTH_OPEN) ? "open" : "secured";
            net["channel"] = WiFi.channel(i);
        }

        WiFi.scanDelete();
        String json;
        serializeJson(doc, json);
        webServer.send(200, "application/json", json);
    });
}

void webserverTask(void* pvParams) {
    (void)pvParams;
    xEventGroupWaitBits(xWifiEvents, WIFI_AP_BIT, pdFALSE, pdTRUE, portMAX_DELAY);
    setupRoutes();
    webServer.begin();
    LOG_WEB("Config panel started on :80");

    for (;;) {
        if (!otaInProgress) webServer.handleClient();
        vTaskDelay(pdMS_TO_TICKS(5));
    }
}
