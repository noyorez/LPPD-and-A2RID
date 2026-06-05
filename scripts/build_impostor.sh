#!/bin/bash
cd "$(dirname "$0")/.." || exit

DRONE_ID="888888"
echo -e " A2RID Simulation: Rogue Drone Initialization"

DRONE_DIR="Environment/Drones/drone_${DRONE_ID}"
mkdir -p ${DRONE_DIR}/param

echo -e "\t[1/3] Loading global airspace rules..."
cp a2rid/param/a.param ${DRONE_DIR}/param/a.param
cp Environment/Authority/public_key.txt ${DRONE_DIR}/

echo -e "\t[2/3] Stealing valid manufacturer keys for spoofing..."
# we use the valid 105171 key, but because the salt is wrong, it will still fail
cp Environment/Manufacturer/output_keys/secret_signing_key_105171.txt ${DRONE_DIR}/secret_signing_key_i.txt

echo -e "\t[3/3] Compiling rogue 'sign_impostor' broadcaster..."
g++ -std=c++17 -Wno-narrowing -I. a2rid/sign_impostor.cpp a2rid/auxiliary.cpp a2rid/sha1/*.cpp a2rid/base58/*.cpp -o ${DRONE_DIR}/sign_impostor -lpbc -lgmp -ltins -lmavsdk

echo ""
echo -e "\tSUCCESS! Rogue Drone is ready to attack."
chmod +x ${DRONE_DIR}/sign_impostor

