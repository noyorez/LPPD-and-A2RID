#!/bin/bash
cd "$(dirname "$0")/.." || exit

echo -e " A2RID Simulation: Police Receiver Initialization"

echo -e "\t[1/3] Creating Police directories..."
mkdir -p Environment/Police/param
mkdir -p Environment/Police/caught_packets

echo -e "\t[2/3] Loading Public Rules & Authority Opening Key..."
cp a2rid/param/a.param Environment/Police/param/a.param
cp Environment/Authority/public_key.txt Environment/Police/
# Police uniquely receive the Opening Key!
cp Environment/Authority/opening_key.txt Environment/Police/

echo -e "\t[3/3] Compiling 'verify' (Sniffer) and 'open' (Decryptor)..."
# verify needs libtins to sniff the airwaves
g++ -std=c++17 -Wno-narrowing -I. a2rid/verify.cpp a2rid/auxiliary.cpp a2rid/sha1/*.cpp a2rid/base58/*.cpp -o Environment/Police/verify -lpbc -lgmp -ltins
g++ -std=c++17 -Wno-narrowing -I. a2rid/open.cpp a2rid/auxiliary.cpp a2rid/sha1/*.cpp a2rid/base58/*.cpp -o Environment/Police/open -lpbc -lgmp -ltins

echo ""
echo -e "\tSUCCESS! Police Environment is ready."
echo -e "\tPolice Files Installed:"
ls -lh Environment/Police/ | sed 's/^/\t\t/'