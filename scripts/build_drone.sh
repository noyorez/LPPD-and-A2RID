#!/bin/bash
cd "$(dirname "$0")/.." || exit

DRONE_ID="105171"

# DRONE_ID=$1
# if [ -z "$DRONE_ID" ]; then
#     echo -e "\tERROR: You must provide a Drone ID!"
#     echo -e "\tUsage: ./build_drone.sh <DRONE_ID>"
#     exit 1
# fi

echo -e " A2RID Simulation: Drone Initialization"

DRONE_DIR="Environment/Drones/drone_${DRONE_ID}"

echo -e "\t[1/4] Creating Drone onboard storage..."
mkdir -p ${DRONE_DIR}/param

echo -e "\t[2/4] Loading global airspace rules (Public Key & Params)..."
cp a2rid/param/a.param ${DRONE_DIR}/param/a.param
cp Environment/Authority/public_key.txt ${DRONE_DIR}/

echo -e "\t[3/4] Flashing Secret Flying Key to hardware..."
cp Environment/Manufacturer/output_keys/secret_signing_key_${DRONE_ID}.txt ${DRONE_DIR}/secret_signing_key_i.txt

echo -e "\t[4/4] Compiling onboard 'sign' broadcaster..."
g++ -std=c++17 -Wno-narrowing -I. -I/usr/local/include/mavsdk a2rid/sign.cpp a2rid/auxiliary.cpp a2rid/sha1/*.cpp a2rid/base58/*.cpp -o ${DRONE_DIR}/sign -lpbc -lgmp -ltins -lmavsdk

echo ""
echo -e "\tSUCCESS! Drone ${DRONE_ID} is ready for flight."

echo -e "\tOnboard Files Installed:"
ls -lh ${DRONE_DIR}/ | sed 's/^/\t\t/'