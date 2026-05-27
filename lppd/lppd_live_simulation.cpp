#include <iostream>
#include <fstream>
#include <thread>
#include <chrono>
#include <cmath>
#include "lppd_engine.cpp"

int main() {
    std::string daily_salt = "somerandomsymbols";
    double grid_size = 2.0;
    LPPD_Engine live_drone = LPPD_Engine(grid_size, daily_salt);

    std::cout << "[LPPD ENGINE] Live Flight Engine Started. ID: " << live_drone.get_id() << std::endl;
    std::cout << "[LPPD ENGINE] Writing telemetry to safe_telemetry.txt..." << std::endl;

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