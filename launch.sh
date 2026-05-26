#!/bin/bash

sudo echo "[1/2] Starting LPPD Privacy Engine..."
./lppd/lppd_engine > safe_telemetry.txt &

sleep 1 # waiting to 100% generating of safe_telemetry.txt

cp safe_telemetry.txt Environment/Drones/drone_105171/
cd Environment/Drones/drone_105171/

echo "[2/2] Starting A2RID Broadcaster for Drone 105171..."
sudo ./sign wlp8s0 < param/a.param
