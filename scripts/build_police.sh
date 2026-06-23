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