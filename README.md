# LPPD and A2RID
This project focuses on fusion of [**Lightweight Privacy-Preserving Proximity Discovery (LPPD)**](https://dl.acm.org/doi/abs/10.1145/3627106.3627174) for remotely-controlled drones with [**Anonymous Direct Authentication and Remote Identification (A2RID)**](https://ieeexplore.ieee.org/document/10029376).

In this architecture:
* **LPPD** acts as navigation and collision-avoidance protocol, using lightweight SHA-256 hashing to detect proximity without broadcasting raw coordinates.
* **A2RID** acts as gatekeeper for access authorization, mitigating spoofing and replay attacks. Furthermore, A2RID securely provisions UAVs with a dynamic, daily cryptographic `salt` and grid architecture parameters to completely neutralize Rainbow Table attacks.

## Requirements
To compile and run this project, you need a Linux environment with the following installed:
- `g++` (GCC compiler)
- `openssl` / `libcrypto`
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
1) Police Radar (verify.cpp): Actively sniffs the local interface (lo by default) for A2RID packets.
2) Authorized Drones (105171, 202428): Broadcast their initial A2RID handshake. The Police Radar verifies their group signatures, grants access, and distributes the daily salt. The drones then activate their LPPD engines, isolate their telemetry streams, and broadcast secured grid hashes.
3) Rogue Drone (888888): Attempts to bypass the Police handshake and inject telemetry using a fake salt. The Police Radar instantly detects the cryptographic mismatch via the Fiat-Shamir heuristic and actively rejects the drone from the airspace.

## Manual LPPD Testing
If you wish to test the underlying LPPD collision detection logic without the A2RID networking overhead, you can compile and run the standalone simulation:
```bash
g++ -std=c++17 lppd_simulation.cpp -o lppd_sim -lcrypto
./lppd_sim
```

## Performance Evaluation & Benchmarking

This document details the real-time performance evaluation of the fused A2RID + LPPD cryptographic framework. Testing was executed continuously over 10,000 cycles to evaluate protocol feasibility for Time-Sensitive Networks (TSN).

### Hardware Test Environment
* **OS:** Fedora Linux
* **Memory:** 16 GB RAM
* **CPU:** Intel Core i5 (10th Generation)
* **GPU:** NVIDIA GeForce GTX 1650ti (4GB VRAM)

### Phase 1: Cryptographic Latency Baseline (Unrestricted Network)

To measure the pure computational cost of the A2RID protocol without network congestion, an unrestricted baseline test was conducted (presentation.sh). The metrics below highlight the raw execution latency for both the asymmetric signature generation phase (Drone) and the pairing-based verification phase (Police Radar).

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

Conclusion: Verifying a Zero-Knowledge Proof takes an average of 8.5ms, proving the mathematics are exceptionally lightweight and viable for real-time edge computing.

### Phase 2: Swarm Scalability & Network Saturation Analysis
To evaluate system resilience under dense swarm conditions, Police Radar was subjected to a simulated DDoS-style load. Virtual UAVs were configured to broadcast telemetry at an industry-standard 10Hz rate. The swarm size was scaled from 1 to 1,000 simultaneous drones (up to 10,000 packets/sec).

| Drones (N) | Mean Latency | Std. Dev | P99 Latency | Max Throughput | Denial Rate | Packet Loss |
| :--- | :--- | :--- | :--- | :--- | :--- | :--- |
| **1** | 8.23 ms | 0.59 ms | 11.33 ms | ~121 pkts/sec | 0.00% | **0.00%** |
| **10** | 8.77 ms | 1.30 ms | 13.48 ms | ~114 pkts/sec | 0.23% | **0.00%** |
| **20** | 9.82 ms | 2.02 ms | 14.52 ms | ~102 pkts/sec | 0.17% | **49.07%** |
| **50** | 15.47 ms | 2.15 ms | 19.99 ms | ~64 pkts/sec | 0.57% | **87.06%** |
| **100** | 15.87 ms | 1.70 ms | 19.27 ms | ~63 pkts/sec | 0.67% | **93.70%** |
| **200** | 15.73 ms | 1.22 ms | 18.95 ms | ~63 pkts/sec | 0.72% | **96.82%** |
| **500** | 15.83 ms | 2.79 ms | 19.27 ms | ~63 pkts/sec | 0.90% | **98.73%** |
| **1000** | 15.83 ms | 2.52 ms | 19.82 ms | ~63 pkts/sec | 0.84% | **99.36%** |

Key Scalability Insights:
1) Asymptotic Throughput Limit: Once network saturation occurs, CPU throughput reaches a physical hardware limit of ~63 verifications per second.

2) Extreme Stability (O(1) Time Complexity): Despite multiplying the network load by 20x (from 50 to 1,000 drones), the mean latency remained perfectly stable at ~15.8ms. P99 latency never exceeded 20ms. The system does not suffer from compounding delays or memory leaks under extreme stress.

3) Graceful Degradation vs. Cryptographic Integrity: When flooded with 10,000 packets per second, the Linux kernel safely dropped excess traffic (99.3% packet loss) without crashing the verification node. Among successfully caught packets, the Cryptographic Denial Rate remained <1%, attributing only to localized Wi-Fi packet collisions.

4) Real-World Optimization: Based on the ~63 pkts/sec throughput limit, Authorities can optimize telemetry collection dynamically. By lowering the UAV broadcast rate to 1Hz, a single-core edge node can securely monitor a swarm of 60+ drones with 0% hardware packet loss.

### Phase 3: Dynamic LPPD Flight Workload (Peer-to-Mesh)
To benchmark the decentralized computational limits of the onboard LPPD collision-avoidance engine, a single UAV was tested against increasingly dense local mesh network environments. The simulation utilized an extended 10-step predictive flight window. For every predicted path point, the engine dynamically calculated boundary proximity and generated up to 27 adjacent spatial cell hashes to guarantee rigorous 3D collision detection against all neighboring drones.

| Swarm Density in Wi-Fi Range (N) | Processing Time per Cycle | Max Safe Broadcast Rate |
| :--- | :--- | :--- |
| **10** | 3.33 ms | 300 Hz |
| **100** | 36.69 ms | 27 Hz |
| **1,000** | 362.47 ms | 3 Hz |
| **10,000** | 3669.83 ms | 0 Hz |

Architectural Conclusion: In a dense, decentralized mesh swarm, physical RF constraints dictate that a single UAV will realistically only receive UDP telemetry from ~50 to 150 immediate neighbors at any given moment. The benchmark validates that the LPPD_Engine can successfully execute exhaustive 10-step, 3D boundary-risk analysis against 100 proximate drones in just ~36.7 milliseconds. Because standard multirotor telemetry operates between 1Hz and 10Hz, the onboard CPU is perfectly capable of maintaining real-time, zero-latency collision avoidance entirely locally, neutralizing the need for a centralized processing server.

### Phase 4: Bulk Trajectory Pre-Computation (Flight Planning)
To evaluate the engine's efficiency during the pre-flight planning phase, the path_hashing_and_saving() pipeline was benchmarked using a continuous trajectory of 100,000 navigation waypoints.

- Total Elapsed Time: 0.422 seconds

- Time per Hash: 4.22 microseconds

- Max Processing Rate: ~236,542 hashes/sec

Conclusion: The system achieves an accelerated hashing rate of 4.22 microseconds per point. This confirms that a UAV can cryptographically secure a massive, hours-long autonomous flight trajectory in under half a second before takeoff, ensuring zero processing delay during initial launch sequencing.

### Phase 5: Fixed 1% of Cryptographic Denial in overloaded Police radar.
After Out-of-Memory data leaks risk was fixed in verify.cpp and sign.cpp by moving initialization of variables out from for loop, the next results of swarm scalability were obtained :

| Drones (N) | Mean Latency | Std. Dev | P99 Latency | Max Throughput | Denial Rate | Packet Loss |
|:---:|:---:|:---:|:---:|:---:|:---:|:---:|
| **1** | 8.40 ms | 0.63 ms | 12.18 ms | ~119 pkts/sec | **0.00%** | **0.00%** |
| **10** | 8.80 ms | 1.34 ms | 13.49 ms | ~113 pkts/sec | **0.00%** | **0.00%** |
| **20** | 9.98 ms | 2.20 ms | 14.84 ms | ~100 pkts/sec | **0.00%** | **49.90%** |
| **50** | 15.23 ms | 1.77 ms | 19.27 ms | ~65 pkts/sec | **0.00%** | **86.86%** |
| **100** | 15.49 ms | 1.17 ms | 18.65 ms | ~64 pkts/sec | **0.00%** | **93.54%** |
| **200** | 15.75 ms | 1.26 ms | 18.84 ms | ~63 pkts/sec | **0.00%** | **96.83%** |
| **500** | 15.43 ms | 1.32 ms | 18.62 ms | ~64 pkts/sec | **0.00%** | **98.70%** |
| **1,000** | 15.61 ms | 3.00 ms | 19.14 ms | ~64 pkts/sec | **0.00%** | **99.36%** |
| **10,000** | 15.40 ms | 1.06 ms | 18.49 ms | ~64 pkts/sec | **0.00%** | **99.94%** |

**Conclusion:** In result, we have pretty the same performance, however we got stable **0.00% Cryptographic Denial Rate** among processed packets, successfully preventing system crashes or OOM panics even during extreme 10,000-drone floods. In previous cases 0.9% denial were detected in heavy loaded cases.

## License and Credits

This project is a fusion of two open-source protocols. Because it incorporates GPLv3-licensed code, this combined repository is distributed under the **GNU General Public License v3.0**.

* **LPPD components** are originally licensed under the GNU General Public License v3.0.
* **A2RID components** are originally licensed under the Apache License 2.0.

### Disclaimer

Any actions and/or activities related to the material contained within this GitHub repository are solely your responsibility. The misuse of the information in this repository can result in criminal charges brought against the persons in question. The author(s) of this repository and the original protocols will not be held responsible in the event any criminal charges are brought against any individuals misusing the information in this repository to break the law.

### How to Cite

If you use this combined architecture or the underlying protocols in your research, please cite the original authors:

**For the A2RID Protocol:**
```bibtex
@article{wisse20232rid,
  title={{$A^2RID$-Anonymous Direct Authentication and Remote Identification of Commercial Drones}},
  author={Wisse, Eva and Tedeschi, Pietro and Sciancalepore, Savio and Di Pietro, Roberto},
  journal={{IEEE Internet of Things Journal}},
  year={2023},
  publisher={IEEE}
}
```

**For the LPPD Protocol:**
``` bibtex
@INPROCEEDINGS{tedeschi_acsac_2023,
  author={Tedeschi, Pietro and Sciancalepore, Savio and Pietro, Roberto Di},
  publisher = {Association for Computing Machinery},
  address = {New York, NY, USA},
  booktitle= {Proceedings of the 39th Annual Computer Security Applications Conference}, 
  title= {{Lightweight Privacy-Preserving Proximity Discovery for Remotely-Controlled Drones}}, 
  year={2023},
  month ={December},
  location = {Austin, TX, USA}
}
```

## Author & Acknowledgments

**Ivan Osadtsiv** - *Integration Architecture, C++ LPPD Engine Development, and A2RID Optimization.*

This project was developed during a research internship at the **LORIA** laboratory (SIMBIOT team), University of Lorraine, Nancy, France, under the supervision of Benjamin Phan and Matthieu Amet.

This repository builds upon the foundational cryptographic research and original source code provided by Pietro Tedeschi, Eva Wisse, Savio Sciancalepore, and Roberto Di Pietro.