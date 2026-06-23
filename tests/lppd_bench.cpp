/*
 * Copyright (C) 2026 Ivan Osadtsiv
 *
 * This file is part of the A2RID + LPPD Fusion Project.
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, version 3 of the License.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program. If not, see <https://www.gnu.org/licenses/>.
 */

// move to lppd folder
// g++ -std=c++17 lppd_bench.cpp -o lppd_bench -lcrypto

#include "lppd_engine.cpp"
#include <iostream>
#include <chrono>
#include <deque>

int main() {
    std::cout << "Starting LPPD Bulk Path Hashing Benchmark..." << std::endl;
    double grid_size = 2.0;
    std::string daily_salt = "benchmark_salt_123456789";
    LPPD_Engine benchmark_drone(grid_size, daily_salt);

    int iterations = 100000;
    double current_lat = 48.665553;
    double current_lon = 6.157109;
    double alt = 100.0;
    long current_timestamp = 1700000000;

    std::deque<TrajectoryPoint> massive_path;

    std::cout << "Building a flight path of " << iterations << " points..." << std::endl;
    for(int i = 0; i < iterations; ++i) {
        current_lat += 0.000001;
        current_timestamp += 1;
        massive_path.push_back({current_lat, current_lon, alt, current_timestamp, ""});
    }

    std::cout << "Executing Engine path_hashing_and_saving()..." << std::endl;

    auto start_time = std::chrono::high_resolution_clock::now();
    benchmark_drone.path_hashing_and_saving(massive_path);

    auto end_time = std::chrono::high_resolution_clock::now();
    std::chrono::duration<double> elapsed = end_time - start_time;

    double elapsed_seconds = elapsed.count();
    double time_per_hash_ms = (elapsed_seconds * 1000.0) / iterations;
    double time_per_hash_us = time_per_hash_ms * 1000.0;
    double hashes_per_second = iterations / elapsed_seconds;

    std::cout << "\nLPPD SCALABILITY RESULTS : " << std::endl;
    std::cout << "\tTotal Iterations     : " << iterations << std::endl;
    std::cout << "\tTotal Elapsed Time   : " << elapsed_seconds << " seconds" << std::endl;
    std::cout << "\tTime per Hash (ms)   : " << time_per_hash_ms << " ms" << std::endl;
    std::cout << "\tTime per Hash (us)   : " << time_per_hash_us << " microseconds" << std::endl;
    std::cout << "\tMax Hashes per sec   : " << (long)hashes_per_second << " hashes/sec" << std::endl;

    return 0;
}