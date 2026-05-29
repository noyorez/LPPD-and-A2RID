# LPPD and A2RID
This project focuses on fusion of [**Lightweight Privacy-Preserving Proximity Discovery (LPPD)**](https://dl.acm.org/doi/abs/10.1145/3627106.3627174) for remotely-controlled drones with [**Anonymous Direct Authentication and Remote Identification (A2RID)**](https://ieeexplore.ieee.org/document/10029376).

In this architecture:
* **LPPD** acts as navigation and collision-avoidance protocol, using lightweight SHA-256 hashing to detect proximity without broadcasting raw coordinates.
* **A2RID** acts as gatekeeper for access authorization, mitigating spoofing and replay attacks. Furthermore, A2RID securely provisions UAVs with a dynamic, daily cryptographic `salt` and grid architecture parameters to completely neutralize Rainbow Table attacks.

## Requirements
To compile and run this project, you need a Linux environment with the following installed:
- `g++` (GCC compiler)
- `openssl` / `libcrypto`
- `[MAVSDK C++ Library]`(https://mavsdk.mavlink.io/main/en/cpp/)
- `[PBC Cryptography Library]`(https://crypto.stanford.edu/pbc/times.html)
- `[libtins]`(https://libtins.github.io/)
- `[gps-sdr-sim]`(https://github.com/osqzss/gps-sdr-sim)
- `gmp` (GNU Multiple Precision Arithmetic Library)

## Building the Environment
The simulation uses shell scripts to create a structured environment representing the different actors in the airspace: the Authority, the Manufacturer, the Drones, and the Police Radar.

To generate the cryptographic keys, register the drones, and compile all necessary C++ binaries from scratch, run the master rebuild script:

```bash
chmod +x rebuild_world.sh
./rebuild_world.sh
```
(Note: You can also build components individually using build_authority.sh, build_manufacturer.sh, build_drone.sh, and build_police.sh).

## Running the Simulation
This project includes a live presentation mode that simulates a Zero-Trust Airspace. It boots a Police Radar, two authorized drones, and one rogue (impostor) drone.

To run the live demonstration:
```bash
chmod +x presentation.sh
sudo ./presentation.sh
```
(Sudo is required because the libtins sniffer must bind to the network interface).

### Expected Behavior in Presentation Mode:
1) Police Radar (verify.cpp): Actively sniffs the local interface (lo by default) for A2RID packets.
2) Authorized Drones (105171, 202428): Broadcast their initial A2RID handshake. The Police Radar verifies their group signatures, grants access, and distributes the daily salt. The drones then activate their LPPD engines, isolate their telemetry streams, and broadcast secured grid hashes.
3) Rogue Drone (888888): Attempts to bypass the Police handshake and inject telemetry using a fake salt. The Police Radar instantly detects the cryptographic mismatch via the Fiat-Shamir heuristic and actively rejects the drone from the airspace.

## Manual LPPD Testing
If you wish to test the underlying LPPD collision detection logic without the A2RID networking overhead, you can compile and run the standalone simulation:
```bash
g++ -std=c++17 lppd_simulation.cpp -o lppd_sim -lcrypto
./lppd_sim
```
