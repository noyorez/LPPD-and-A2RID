#!/bin/bash
cd "$(dirname "$0")/.." || exit

echo "Starting Police Airspace Monitor..."
cd Environment/Police/

# Run the verify sniffer on the wlp8s0 interface
sudo ./verify lo < param/a.param