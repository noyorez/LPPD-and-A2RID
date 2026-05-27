#!/bin/bash

echo "Starting Police Airspace Monitor..."
cd Environment/Police/

# Run the verify sniffer on the wlp8s0 interface
sudo ./verify wlp8s0 < param/a.param