#!/bin/bash

PROJECT_ROOT=$(cd "$(dirname "$0")/.." && pwd)
cd "$PROJECT_ROOT/Environment/Drones/drone_105171" || exit

if [ "$EUID" -ne 0 ]; then
   echo -e "\n[!] ERROR: Please run with sudo: sudo ./scripts/stress_test.sh"
   exit 1
fi

ulimit -n 65535

echo "48.665553, 6.157109, 100.0" > "$PROJECT_ROOT/safe_telemetry_105171.txt"

echo "Starting 1,000 virtual drones for Stock Stress Test..."
trap 'echo -e "\n[!] Caught Ctrl+C! Aborting..."; killall sign; exit' INT

for i in {1..1000}
do
   ./sign lo 105171 < param/a.param > /dev/null 2>&1 &
done

echo ">>> AIRSPACE IS SATURATED. Press [ENTER] to kill swarm. <<<"
read
killall sign
echo "Airspace cleared."