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

PROJECT_ROOT=$(cd "$(dirname "$0")/.." && pwd)
cd "$PROJECT_ROOT/Environment/Drones/drone_105171" || exit

if [ "$EUID" -ne 0 ]; then
   echo -e "\n[!] ERROR: Please run with sudo: sudo ./scripts/stress_test.sh"
   exit 1
fi

ulimit -n 65535

echo "48.665553, 6.157109, 100.0" > "$PROJECT_ROOT/safe_telemetry_105171.txt"

echo "Starting 1,000 virtual drones for Stock Stress Test..."
trap 'echo -e "\n[!] Caught Ctrl+C! Aborting..."; killall sign; exit' INT

for i in {1..1000}
do
   ./sign lo 105171 < param/a.param > /dev/null 2>&1 &
done

echo ">>> AIRSPACE IS SATURATED. Press [ENTER] to kill swarm. <<<"
read
killall sign
echo "Airspace cleared."