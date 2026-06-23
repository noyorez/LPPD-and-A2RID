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

set -e # exit immediately if any of the sub-scripts fail

echo "STARTING FULL A2RID SIMULATION BUILD PROCESS"

echo -e "\n>>> PHASE 1: Initializing Authority..."
./scripts/build_authority.sh

echo -e "\n>>> PHASE 2: Initializing Manufacturer Factory..."
./scripts/build_manufacturer.sh

echo -e "\n>>> PHASE 3: Initializing Drone Hardware..."
./scripts/build_drone.sh

echo "ALL PHASES COMPLETED SUCCESSFULLY!"
echo "A2RID Actor Environment is fully deployed."