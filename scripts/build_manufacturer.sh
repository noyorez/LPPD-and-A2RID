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

# specific Drone ID we want to register (you can change this number)
DRONE_ID="105171"

echo -e " A2RID Simulation: Manufacturer Factory"

echo -e "\t[1/4] Creating Manufacturer directories..."
mkdir -p Environment/Manufacturer/param
mkdir -p Environment/Manufacturer/output_keys

echo -e "\t[2/4] Importing Authority Keys & Parameters..."
cp a2rid/param/a.param Environment/Manufacturer/param/a.param
cp Environment/Authority/public_key.txt Environment/Manufacturer/
cp Environment/Authority/secret_issuing_key.txt Environment/Manufacturer/

echo -e "\t[3/4] Compiling Manufacturer 'join' engine..."
g++ -std=c++17 -I. a2rid/join.cpp a2rid/auxiliary.cpp a2rid/sha1/*.cpp a2rid/base58/*.cpp -o Environment/Manufacturer/join -lpbc -lgmp -ltins

echo -e "\t[4/4] Registering Drone ID: ${DRONE_ID}..."
cd Environment/Manufacturer

./join ${DRONE_ID} < param/a.param

mv secret_signing_key_i.txt output_keys/secret_signing_key_${DRONE_ID}.txt

echo -e "\tSUCCESS! Drone ${DRONE_ID} is Registered."
echo -e "\tKeys Generated for Drone:"
ls -lh output_keys/ | sed 's/^/\t\t/'