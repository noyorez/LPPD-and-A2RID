# LPPD and A²RID
This project focuses on fusion of [**Lightweight Privacy-Preserving Proximity Discovery (LPPD)**](https://dl.acm.org/doi/abs/10.1145/3627106.3627174) for remotely-controlled drones with [**Anonymous Direct Authentication and Remote Identification (A²RID)**](https://ieeexplore.ieee.org/document/10029376).

In this architecture:
* **LPPD** acts as navigation and collision-avoidance protocol, using lightweight SHA-256 hashing to detect proximity without broadcasting raw coordinates.
* **A²RID** acts as gatekeeper for access authorization, mitigating spoofing and replay attacks. Furthermore, A²RID securely provisions UAVs with a dynamic, daily cryptographic `salt` and grid architecture parameters to completely neutralize Rainbow Table attacks.

## Requirements
To compile and run this project, you need a Linux environment with the following installed:
- `g++` (GCC compiler)
- `openssl` / `libcrypto`
- [`MAVSDK C++ Library`](https://mavsdk.mavlink.io/main/en/cpp/)
- [`PBC Cryptography Library`](https://crypto.stanford.edu/pbc/times.html)
- [`libtins`](https://libtins.github.io/)
- [`gps-sdr-sim`](https://github.com/osqzss/gps-sdr-sim)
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
1) Police Radar (verify.cpp): Actively sniffs the local interface (lo by default) for A²RID packets.
2) Authorized Drones (105171, 202428): Broadcast their initial A²RID handshake. The Police Radar verifies their group signatures, grants access, and distributes the daily salt. The drones then activate their LPPD engines, isolate their telemetry streams, and broadcast secured grid hashes.
3) Rogue Drone (888888): Attempts to bypass the Police handshake and inject telemetry using a fake salt. The Police Radar instantly detects the cryptographic mismatch via the Fiat-Shamir heuristic and actively rejects the drone from the airspace.

## Manual LPPD Testing
If you wish to test the underlying LPPD collision detection logic without the A²RID networking overhead, you can compile and run the standalone simulation:
```bash
g++ -std=c++17 lppd_simulation.cpp -o lppd_sim -lcrypto
./lppd_sim
```

## Performance Evaluation & Benchmarking

This document details the real-time performance evaluation of the fused AFRID + LPPD cryptographic framework. Testing was executed continuously over 10,000 cycles to evaluate protocol feasibility for Time-Sensitive Networks (TSN).

### Hardware Test Environment
* **OS:** Fedora Linux
* **Memory:** 16 GB RAM
* **CPU:** Intel Core i5 (10th Generation)
* **GPU:** NVIDIA GeForce GTX 1650ti (4GB VRAM)

### Statistical Execution Summary

The metrics below highlight the execution latency (in milliseconds) for both the asymmetric signature generation phase (Drone side) and the pairing-based verification phase (Enforcement Node side).

| Statistical Metric | Signature Generation (`sign.cpp`) | Signature Verification (`verify.cpp`) |
| :--- | :---: | :---: |
| **Observations** | 10,000 | 10,000 |
| **Min (Best-Case)** | 5.75 ms | 5.87 ms |
| **Median (Typical)** | 6.57 ms | 8.52 ms |
| **Mean (Average)** | 7.26 ms | 8.54 ms |
| **Standard Deviation** | 2.15 ms | 2.07 ms |
| **95th Percentile** | 11.10 ms | 12.60 ms |
| **99th Percentile** | 11.80 ms | 14.40 ms |
| **99.9th Percentile** | 36.50 ms | 17.10 ms |
| **Max (Worst-Case)** | 59.60 ms | 30.80 ms |
