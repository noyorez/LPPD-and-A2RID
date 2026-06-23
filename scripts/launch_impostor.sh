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

echo "[!] Starting Rogue A2RID Broadcaster for Impostor Drone..."
cd Environment/Drones/drone_888888/

sudo ./sign_impostor lo < param/a.param