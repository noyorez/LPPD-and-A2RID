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

#include "lppd_engine.cpp"
#include <iostream>
#include <fstream>
#include <thread>
#include <chrono>
#include <cmath>
#include <cstdio>

int main(int argc, char* argv[]) {
    std::string drone_id = (argc > 1) ? argv[1] : "105171";
    std::string daily_salt = "";    // no salt from the box
    std::cout << "[DRONE " << drone_id << "] Booting up... waiting for Authority Authentication." << std::endl;

    bool authenticated = false; // drone considered not authenticated from the box
    std::string salt_filename = "salt_" + drone_id + ".txt";

    while (!authenticated) {
        std::ifstream salt_file(salt_filename);
        if (salt_file.is_open() && std::getline(salt_file, daily_salt) && !daily_salt.empty()) {
            std::cout << "[DRONE " << drone_id << "] ACCESS GRANTED! Received Daily Salt: " << daily_salt << std::endl;
            authenticated = true;
            salt_file.close();
        } else {
            std::this_thread::sleep_for(std::chrono::milliseconds(500));
        }
    }

    double grid_size = 2.0;
    LPPD_Engine live_drone = LPPD_Engine(grid_size, daily_salt);
    std::cout << "[LPPD ENGINE] Flight Engine Started." << std::endl;

    double base_lat = 48.665553;
    double base_lon = 6.157109;
    double alt = 100.0;
    double time_step = 0.0;

    while (true) { // infinite Live Flight Loop
        // flying in a slow circle
        double current_lat = base_lat + (sin(time_step) * 0.001);
        double current_lon = base_lon + (cos(time_step) * 0.001);
        long current_timestamp = std::time(nullptr); // Real world time
        std::string lppd_hash = live_drone.generate_proximity_token(current_lat, current_lon, alt, current_timestamp);

        std::string tmp_filename = "telemetry_tmp_" + drone_id + ".txt";
        std::string target_filename = "safe_telemetry_" + drone_id + ".txt";
        std::ofstream outfile(tmp_filename, std::ios::trunc);
        if (outfile.is_open()) {
            outfile << current_lat << "," << current_lon << "," << alt << "\n";
            outfile.close();
            if (std::rename(tmp_filename.c_str(), target_filename.c_str()) == 0) {
                std::cout << " -> Wrote Raw GPS: " << current_lat << ", " << current_lon << ", " << alt << std::endl;
                std::cout << " -> LPPD Grid Hash: " << lppd_hash.substr(0, 16) << "... [Secured]" << std::endl;
            }
        }
        time_step += 0.1;
        std::this_thread::sleep_for(std::chrono::seconds(1));
    }
    return 0;
}