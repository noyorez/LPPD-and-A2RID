# LPPD and A2RID
This project focuses on fusion of [**Lightweight Privacy-Preserving Proximity Discovery (LPPD)**](https://dl.acm.org/doi/abs/10.1145/3627106.3627174) for remotely-controlled drones with [**Anonymous Direct Authentication and Remote Identification (A2RID)**](https://ieeexplore.ieee.org/document/10029376).

In this architecture:
* **LPPD** acts as navigation and collision-avoidance protocol, using lightweight SHA-256 hashing to detect proximity without broadcasting raw coordinates.
* **A2RID** acts as gatekeeper for access authorization, mitigating spoofing and replay attacks. Furthermore, A2RID securely provisions UAVs with a dynamic, daily cryptographic `salt` and grid architecture parameters to completely neutralize Rainbow Table attacks.

## Requirements
To compile and run this project, you need a Linux environment with the following installed:
- `g++` (GCC compiler)
- `openssl`
- `[MAVSDK C++ Library]`(https://mavsdk.mavlink.io/main/en/cpp/)
- `[PBC Cryptography Library]`(https://crypto.stanford.edu/pbc/times.html)
- `[libtins]`(https://libtins.github.io/)
- `[gps-sdr-sim]`(https://github.com/osqzss/gps-sdr-sim)

## Building and Running
**1. Compile the LPPD Engine and Simulation:**
``` bash
g++ lppd_simulation.cpp -Wall -o lppd_sim -lcrypto
```
Compile LPPD Engine:
```bash
g++ -std=c++17 -c lppd_engine.cpp -o lppd_engine.o
```
**2. Execute Simulation :**
``` bash
./lppd_sim
```
Bash files for execution:
- build_authority.sh (creating Trusted Registration Authority)
- build_manufacturer.sh (creating manufacturer, to initiate new drones)
- build_drone.sh (initiation of drone)
- build.sh (creating authority, manufacturer and one drone)

``` bash
chmod +x build.sh
./build
```