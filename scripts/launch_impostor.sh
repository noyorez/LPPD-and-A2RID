#!/bin/bash
cd "$(dirname "$0")/.." || exit

echo "[!] Starting Rogue A2RID Broadcaster for Impostor Drone..."
cd Environment/Drones/drone_888888/

sudo ./sign_impostor lo < param/a.param