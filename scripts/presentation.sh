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

sudo -v # ask for sudo before execution
while true; do sudo -n true; sleep 60; kill -0 "$$" || exit; done 2>/dev/null &

trap 'echo -e "\n[!] Presentation Terminated. Shutting down airspace..."; kill 0' EXIT

NC='\033[0m'
BLUE='\033[1;34m'
GREEN='\033[1;32m'
CYAN='\033[1;36m'
RED='\033[1;31m'
YELLOW='\033[1;33m'

clear
echo -e "${BLUE}================================================================${NC}"
echo -e "${BLUE}   A2RID + LPPD: ZERO-TRUST AIRSPACE NAVIGATION DEMONSTRATION   ${NC}"
echo -e "${BLUE}================================================================${NC}\n"

echo -e "${YELLOW}>>> Compiling fresh binaries...${NC}"
g++ -std=c++17 -I. lppd/lppd_live_simulation.cpp -o lppd/live_engine -lcrypto
g++ -std=c++17 -Wno-narrowing -I. a2rid/sign.cpp a2rid/auxiliary.cpp a2rid/sha1/*.cpp a2rid/base58/*.cpp -o a2rid/sign_compiled -lpbc -lgmp -ltins
g++ -std=c++17 -Wno-narrowing -I. a2rid/sign_impostor.cpp a2rid/auxiliary.cpp a2rid/sha1/*.cpp a2rid/base58/*.cpp -o a2rid/sign_impostor_compiled -lpbc -lgmp -ltins

# distribute fresh binaries to all drones
cp a2rid/sign_compiled Environment/Drones/drone_105171/sign
cp a2rid/sign_compiled Environment/Drones/drone_2024/sign
cp a2rid/sign_impostor_compiled Environment/Drones/drone_impostor/sign_impostor
chmod +x Environment/Drones/drone_105171/sign Environment/Drones/drone_2024/sign Environment/Drones/drone_impostor/sign_impostor

# cleanup old simulation text files
rm -f safe_telemetry_*.txt salt_*.txt telemetry_tmp_*.txt

echo -e "${GREEN}>>> Compilation Complete! Starting Simulation...${NC}\n"
sleep 1

echo -e "${YELLOW}>>> Activating Police Radar...${NC}"
cd Environment/Police/
sudo ./verify lo < param/a.param 2>&1 | awk -v prefix="${BLUE}[POLICE]${NC}" '{print prefix " " $0}' &
cd ../../
sleep 2

echo -e "${YELLOW}>>> Booting Drone A (ID: 105171)...${NC}"
./lppd/live_engine 105171 2>&1 | awk -v prefix="${GREEN}[LPPD-A]${NC}" '{print prefix " " $0}' &
cd Environment/Drones/drone_105171/
sudo ./sign lo 105171 < param/a.param 2>&1 | awk -v prefix="${GREEN}[A2RID-A]${NC}" '{print prefix " " $0}' &
cd ../../../
sleep 2

echo -e "${YELLOW}>>> Booting Drone B (ID: 202428)...${NC}"
./lppd/live_engine 202428 2>&1 | awk -v prefix="${CYAN}[LPPD-B]${NC}" '{print prefix " " $0}' &
cd Environment/Drones/drone_2024/
sudo ./sign lo 202428 < param/a.param 2>&1 | awk -v prefix="${CYAN}[A2RID-B]${NC}" '{print prefix " " $0}' &
cd ../../../
sleep 2

echo -e "${YELLOW}>>> Booting Rogue Drone (ID: 888888)...${NC}"
echo "F4K3-5417-0F-F4K3-DR0N3" > salt_888888.txt
# echo "SuperSecretSalt228" > salt_888888.txt # uncomment to test case, when malicious drone got actual salt for SHA-256
echo "NoValidSingingKey" > Environment/Drones/drone_impostor/secret_signing_key_i.txt

./lppd/live_engine 888888 2>&1 | awk -v prefix="${RED}[LPPD-FAKE]${NC}" '{print prefix " " $0}' &
cd Environment/Drones/drone_impostor/
sudo ./sign_impostor lo 888888 < param/a.param 2>&1 | awk -v prefix="${RED}[A2RID-FAKE]${NC}" '{print prefix " " $0}' &
cd ../../../

echo -e "\n${YELLOW}>>> AIRSPACE IS LIVE. Press [Ctrl+C] to stop the presentation. <<<${NC}\n"
wait