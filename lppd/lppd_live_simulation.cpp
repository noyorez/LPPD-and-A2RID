#include "lppd_engine.cpp"
#include <iostream>
#include <fstream>
#include <thread>
#include <chrono>
#include <cmath>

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

        // std::string safe_hash = live_drone.generate_proximity_token(current_lat, current_lon, alt, current_timestamp);

        // write exact coordinates to the text file for A2RID to read
        std::ofstream outfile("safe_telemetry.txt", std::ios::trunc); // trunc overwrites the file cleanly
        if (outfile.is_open()) {
            outfile << current_lat << "," << current_lon << "," << alt << "\n";
            outfile.close();
            std::cout << " -> Wrote: " << current_lat << ", " << current_lon << ", " << alt << std::endl;
        } else {
            std::cerr << "Error: Could not open safe_telemetry.txt" << std::endl;
        }

        time_step += 0.1;
        std::this_thread::sleep_for(std::chrono::seconds(1));
    }
    return 0;
}