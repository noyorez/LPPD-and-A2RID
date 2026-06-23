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
g++ -std=c++17 -Wno-narrowing -I. a2rid/sign_impostor.cpp a2rid/auxiliary.cpp a2rid/sha1/*.cpp a2rid/base58/*.cpp -o ${DRONE_DIR}/sign_impostor -lpbc -lgmp -ltins

echo ""
echo -e "\tSUCCESS! Rogue Drone is ready to attack."
chmod +x ${DRONE_DIR}/sign_impostor

