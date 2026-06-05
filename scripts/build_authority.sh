#!/bin/bash
cd "$(dirname "$0")/.." || exit

set -e
echo -e "A2RID Simulation: Authority Initialization "

echo -e "\t[1/4] Creating Authority directories..."
mkdir -p Environment/Authority/param

echo -e "\t[2/4] Copying master curve parameters..."
cp a2rid/param/a.param Environment/Authority/param/a.param

echo -e "\t[3/4] Compiling Authority 'setup' engine..."
g++ -std=c++17 -I. a2rid/setup.cpp a2rid/auxiliary.cpp a2rid/sha1/*.cpp a2rid/base58/*.cpp -o Environment/Authority/setup -lpbc -lgmp

echo -e "\t[4/4] Executing Key Generation..."
cd Environment/Authority

./setup < param/a.param

echo -e "\tSUCCESS! Authority Environment is live."
echo -e "\tKeys Generated:"
ls -lh *.txt | sed 's/^/\t\t/'