#!/bin/bash

set -e # exit immediately if any of the sub-scripts fail

echo "STARTING FULL A2RID SIMULATION BUILD PROCESS"

echo -e "\n>>> PHASE 1: Initializing Authority..."
./build_authority.sh

echo -e "\n>>> PHASE 2: Initializing Manufacturer Factory..."
./build_manufacturer.sh

echo -e "\n>>> PHASE 3: Initializing Drone Hardware..."
./build_drone.sh

echo "ALL PHASES COMPLETED SUCCESSFULLY!"
echo "A2RID Actor Environment is fully deployed."