#include "offline_buffer.h"
#include "../globals.h"
#include "logger.h"
#include <SPIFFS.h>
#include <ArduinoJson.h>

static const char* BUF_PATH = "/offline.jsonl";

bool OfflineBuffer::store(const ProcessedTelemetry& t) {
    if (offlineCount >= Defaults::OFFLINE_BUFFER_MAX) return false;
    File f = SPIFFS.open(BUF_PATH, FILE_APPEND);
    if (!f) return false;

    StaticJsonDocument<384> doc;
    doc["ph"]=t.ph; doc["ec"]=t.ecMs; doc["sal"]=t.salinity;
    doc["sg"]=t.sgravity; doc["temp"]=t.temperature;
    doc["tds"]=t.tds; doc["seq"]=t.sequenceNum; doc["ts"]=t.timestamp;

    String line; serializeJson(doc, line);
    f.println(line); f.close();
    offlineCount++;
    LOG_SYS("Offline buffer: %u entries", offlineCount);
    return true;
}

String OfflineBuffer::flush() {
    if (!SPIFFS.exists(BUF_PATH)) return "[]";
    File f = SPIFFS.open(BUF_PATH, FILE_READ);
    if (!f) return "[]";

    String out = "["; bool first = true;
    while (f.available()) {
        String line = f.readStringUntil('\n'); line.trim();
        if (line.length() > 0) {
            if (!first) out += ",";
            out += line;
            first = false;
        }
    }
    out += "]"; f.close();
    SPIFFS.remove(BUF_PATH);
    offlineCount = 0;
    LOG_SYS("Offline buffer flushed");
    return out;
}
