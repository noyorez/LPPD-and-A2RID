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