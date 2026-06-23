#!/bin/bash
#
# Copyright (C) 2026 Ivan Osadtsiv
#
# This file is part of the A2RID + LPPD Fusion Project.
#
# This program is free software: you can redistribute it and/or modify
# it under the terms of the GNU General Public License as published by
# the Free Software Foundation, version 3 of the License.
#
# This program is distributed in the hope that it will be useful,
# but WITHOUT ANY WARRANTY; without even the implied warranty of
# MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
# GNU General Public License for more details.
#
# You should have received a copy of the GNU General Public License
# along with this program. If not, see <https://www.gnu.org/licenses/>.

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
g++ -std=c++17 -Wno-narrowing -I. a2rid/sign.cpp a2rid/auxiliary.cpp a2rid/sha1/*.cpp a2rid/base58/*.cpp -o ${DRONE_DIR}/sign -lpbc -lgmp -ltins

echo ""
echo -e "\tSUCCESS! Drone ${DRONE_ID} is ready for flight."

echo -e "\tOnboard Files Installed:"
ls -lh ${DRONE_DIR}/ | sed 's/^/\t\t/'