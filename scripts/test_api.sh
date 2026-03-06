#!/usr/bin/env bash
# Open Aqua Firmware — API Smoke Test
# Usage: ./scripts/test_api.sh [ip]
set -euo pipefail

HOST="${1:-http://192.168.4.1}"

echo "Open Aqua Firmware — API Test"
echo "Host: $HOST"
echo ""

echo "── Device Info ──"
curl -s "$HOST/api/v1/device" | python3 -m json.tool 2>/dev/null || curl -s "$HOST/api/v1/device"
echo ""

echo "── Live Status ──"
curl -s "$HOST/api/v1/status" | python3 -m json.tool 2>/dev/null || curl -s "$HOST/api/v1/status"
echo ""

echo "── Config ──"
curl -s "$HOST/api/v1/config" | python3 -m json.tool 2>/dev/null || curl -s "$HOST/api/v1/config"
echo ""

echo "Done"
