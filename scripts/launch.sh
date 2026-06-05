#!/bin/bash
cd "$(dirname "$0")/.." || exit

sudo echo "[1/2] Starting Live LPPD Privacy Engine..."
./lppd/live_engine &
ENGINE_PID=$!
trap "echo -e '\n[!] Caught Ctrl+C. Shutting down LPPD Engine...'; kill $ENGINE_PID; exit" SIGINT SIGTERM
echo "Waiting 1 second for engine to initialize..."
sleep 1

echo "[2/2] Starting A2RID Broadcaster for Drone 105171..."
cd Environment/Drones/drone_105171/
sudo ./sign lo < param/a.param
