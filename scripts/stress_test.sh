#!/bin/bash
cd "$(dirname "$0")/../a2rid" || exit

echo "Starting virtual drones..."

trap 'echo -e "\n[!] Caught Ctrl+C! Aborting and killing swarm..."; sudo killall sign; exit' INT

for i in {1..20}
do
   ./sign lo 105171 < param/a.param > /dev/null 2>&1 &
done

echo "Airspace is fully saturated. Press [ENTER] to kill all drones cleanly."
read
sudo killall sign
echo "Airspace cleared."