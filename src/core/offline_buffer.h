#pragma once
/** offline_buffer.h — SPIFFS ring buffer for network outages */
#include "../types.h"

namespace OfflineBuffer {
    bool   store(const ProcessedTelemetry& t);
    String flush();
}
