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

sudo echo "[1/2] Starting Live LPPD Privacy Engine..."
./lppd/live_engine &
ENGINE_PID=$!
trap "echo -e '\n[!] Caught Ctrl+C. Shutting down LPPD Engine...'; kill $ENGINE_PID; exit" SIGINT SIGTERM
echo "Waiting 1 second for engine to initialize..."
sleep 1

echo "[2/2] Starting A2RID Broadcaster for Drone 105171..."
cd Environment/Drones/drone_105171/
sudo ./sign lo < param/a.param
