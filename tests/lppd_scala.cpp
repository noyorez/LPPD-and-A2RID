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
// g++ -std=c++17 lppd_scala.cpp -o lppd_scala -lcrypto

#include "lppd_engine.cpp"
#include <iostream>
#include <vector>
#include <deque>
#include <chrono>

int main() {
    std::cout << "Starting LPPD 10-Point Window Limit Test...\n\n";
    LPPD_Engine engine(2.0, "daily_salt_123");

    double lat = 48.665553, lon = 6.157109, alt = 100.0;
    long timestamp = 1700000000;
        std::deque<TrajectoryPoint> my_path;
    for(int i = 0; i < 10; ++i) {
        my_path.push_back({lat + (i * 0.0001), lon, alt, timestamp + i, ""});
    }
    engine.path_hashing_and_saving(my_path);

    // Starts with 100 drones to avoid cold start
    std::vector<int> swarm_sizes = {100, 1, 10, 100, 1000, 10000};

    bool is_warmup = true;

    std::cout << "Swarm Size (N)  | Time to Process 1 Cycle (ms) | Supported Hz (0% Loss)\n";

    for (int N : swarm_sizes) {
        std::deque<std::string> fake_neighbor_window = {"F1", "F2", "F3", "F4", "F5", "F6", "F7", "F8", "F9", "F10"};
        std::vector<std::deque<std::string>> incoming_bulletin(N > 0 ? N - 1 : 0, fake_neighbor_window);

        auto start = std::chrono::high_resolution_clock::now();

        int collisions_detected = 0;
        int no_collisions = 0;
                for (const std::deque<std::string>& neighbor_window : incoming_bulletin) {
            if (engine.listen_broadcast_and_analyze(neighbor_window)) {
                collisions_detected++;
            } else {
                no_collisions++;
            }
        }

        auto end = std::chrono::high_resolution_clock::now();
        std::chrono::duration<double, std::milli> elapsed_ms = end - start;
        double max_hz = 1000.0 / elapsed_ms.count();

        if (!is_warmup) {
            printf("%-15d | %-28.5f | %-20.0f\n", N, elapsed_ms.count(), max_hz);
        }
        is_warmup = false;
    }
    return 0;
}
