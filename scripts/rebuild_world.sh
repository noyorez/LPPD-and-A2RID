#!/bin/bash
cd "$(dirname "$0")/.." || exit

echo -e "\n>>> [1/6] WIPING OLD FRAGMENTED ENVIRONMENT..."
rm -rf Environment/*
rm -f safe_telemetry_*.txt salt_*.txt telemetry_tmp_*.txt

echo ">>> [2/6] INITIALIZING AUTHORITY (Generating Master Keys)..."
mkdir -p Environment/Authority/param
cp a2rid/param/a.param Environment/Authority/param/a.param
g++ -std=c++17 -Wno-narrowing -I. a2rid/setup.cpp a2rid/auxiliary.cpp a2rid/sha1/*.cpp a2rid/base58/*.cpp -o Environment/Authority/setup -lpbc -lgmp
cd Environment/Authority && ./setup < param/a.param && cd ../../

echo ">>> [3/6] INITIALIZING MANUFACTURER (Registering Drones)..."
mkdir -p Environment/Manufacturer/param
mkdir -p Environment/Manufacturer/output_keys
cp a2rid/param/a.param Environment/Manufacturer/param/a.param
cp Environment/Authority/public_key.txt Environment/Manufacturer/
cp Environment/Authority/secret_issuing_key.txt Environment/Manufacturer/
g++ -std=c++17 -Wno-narrowing -I. a2rid/join.cpp a2rid/auxiliary.cpp a2rid/sha1/*.cpp a2rid/base58/*.cpp -o Environment/Manufacturer/join -lpbc -lgmp -ltins -lmavsdk

cd Environment/Manufacturer
./join < param/a.param
mv secret_signing_key_i.txt output_keys/secret_signing_key_105171.txt
./join < param/a.param
mv secret_signing_key_i.txt output_keys/secret_signing_key_2024.txt
./join < param/a.param
mv secret_signing_key_i.txt output_keys/secret_signing_key_impostor.txt
cd ../../

echo ">>> [4/6] DEPLOYING DRONE HARDWARE..."
for DRONE in 105171 2024 impostor; do
    DIR="Environment/Drones/drone_${DRONE}"
    mkdir -p ${DIR}/param
    cp a2rid/param/a.param ${DIR}/param/a.param
    cp Environment/Authority/public_key.txt ${DIR}/
    cp Environment/Manufacturer/output_keys/secret_signing_key_${DRONE}.txt ${DIR}/secret_signing_key_i.txt
done

echo ">>> [5/6] INITIALIZING POLICE RADAR..."
mkdir -p Environment/Police/param
mkdir -p Environment/Police/caught_packets
cp a2rid/param/a.param Environment/Police/param/a.param
cp Environment/Authority/public_key.txt Environment/Police/
cp Environment/Authority/opening_key.txt Environment/Police/
g++ -std=c++17 -Wno-narrowing -I. a2rid/verify.cpp a2rid/auxiliary.cpp a2rid/sha1/*.cpp a2rid/base58/*.cpp -o Environment/Police/verify -lpbc -lgmp -ltins

echo ">>> [6/6] COMPILING C++ BINARIES..."
g++ -std=c++17 -I. lppd/lppd_live_simulation.cpp -o lppd/live_engine -lcrypto
g++ -std=c++17 -Wno-narrowing -I. a2rid/sign.cpp a2rid/auxiliary.cpp a2rid/sha1/*.cpp a2rid/base58/*.cpp -o a2rid/sign_compiled -lpbc -lgmp -ltins -lmavsdk
g++ -std=c++17 -Wno-narrowing -I. a2rid/sign_impostor.cpp a2rid/auxiliary.cpp a2rid/sha1/*.cpp a2rid/base58/*.cpp -o a2rid/sign_impostor_compiled -lpbc -lgmp -ltins -lmavsdk

cp a2rid/sign_compiled Environment/Drones/drone_105171/sign
cp a2rid/sign_compiled Environment/Drones/drone_2024/sign
cp a2rid/sign_impostor_compiled Environment/Drones/drone_impostor/sign_impostor
chmod +x Environment/Drones/drone_105171/sign Environment/Drones/drone_2024/sign Environment/Drones/drone_impostor/sign_impostor

echo -e "\n[SUCCESS] Keys synchronized and environment completely rebuilt!"