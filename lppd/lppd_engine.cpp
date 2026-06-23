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

/**
 * @file lppd_engine.cpp
 * @brief core flight coordination engine managing local proximity point detection
 *
 * This file handles space discretization into uniform 3D grid cells, generates
 * cryptographic localized hashes bound by a daily session salt, and checks for
 * path cross-intersections to predict spatial collision risks
 */

#include <openssl/evp.h>
#include <cmath>
#include <string>
#include <sstream>
#include <iomanip>
#include <iostream>
#include <deque>
#include <random>
#include <vector>

struct TrajectoryPoint {
    double x;   // X-axis coordinate
    double y;   // Y-axis coordinate
    double z;   // Z-axis coordinate
    long timestamp; // time, when drone will be in x y z
    std::string hash;   // hash of coordinates and timestamp combination
};

class LPPD_Engine {
    private:
        long id ;   // id of drone
        double grid_size = 1.0;	// defining size of grid cell in m
        std::string salt; // the secret salt provided by A2RID
        std::deque<TrajectoryPoint> path;  // future path of drone
        std::deque<std::string> broadcast_window;  // several future steps
    /**
     * @brief Generating salted hash with SHA-256
     * @param[in] input String combined from position and timestamp
     * @return String hash
     */
    std::string generate_hash(const std::string& input) {
        unsigned char hash[EVP_MAX_MD_SIZE];
        unsigned int hash_len = 0;
        std::string salted_input = salting(input);	// randomizing hash with salt
        std::stringstream strm;
        EVP_MD_CTX *mdctx = EVP_MD_CTX_new();
        EVP_DigestInit_ex(mdctx, EVP_sha256(), nullptr);
        EVP_DigestUpdate(mdctx, salted_input.c_str(), salted_input.size());
        EVP_DigestFinal_ex(mdctx, hash, &hash_len);
        EVP_MD_CTX_free(mdctx);
        for(unsigned int i = 0; i < hash_len; i++) {
            strm << std::hex << std::setw(2) << std::setfill('0') << (int)hash[i];
        }
        return strm.str();
    }

    /**
     * @brief Adding salt to input
     * @param[in] input String of postion with timestamp
     * @return String combined from position and timestamp + salt
     */
    std::string salting(const std::string& input) {
        return input + salt;
    } // Optionally can be upgraded with another salt before position and timestamp

    /**
     * @brief Automatic id generation during construction
     */
    void set_id() {
        std::random_device rd;
        std::mt19937 gen(rd());
        std::uniform_int_distribution<> distrib(0, 9999);
        this->id = distrib(gen);
    }

    public:
    // constructor
	LPPD_Engine(double size, std::string daily_salt) : grid_size(size), salt(daily_salt) {
        set_id();
    }

    /**
     * @brief Getting id of drone
     * @return Drone ID
    */
    long get_id() {
        return id;
    }

    /**
     * @brief   Rounding position values to create grid
     * @param[in] x X-axis, longitude
     * @param[in] y Y-axis, latitude
     * @param[in] z Z-axis, altitude
     * @return String in format "x.xx,y.yy,z.zz"
     */
    std::string get_cell_id(double x, double y, double z) {
        int cell_x = std::floor(x / grid_size);
        int cell_y = std::floor(y / grid_size);
        int cell_z = std::floor(z / grid_size);
        return std::to_string(cell_x) + "," + std::to_string(cell_y) + "," + std::to_string(cell_z);
    }

	/**
     * @brief Combination of position and timestamp
     * @param[in] x X-axis, longitude
     * @param[in] y Y-axis, latitude
     * @param[in] z Z-axis, altitude
     * @param[in] time Timestamp in format HHMMSS
     * @return Secure cryptographic proximity hash string covering this navigation node
     */
    std::string generate_proximity_token(double x, double y, double z, long time) {
        std::string cell_id = get_cell_id(x, y, z);
        std::string payload = cell_id + "_" + std::to_string(time);
        return generate_hash(payload);
    }

    /**
     * @brief In case of proximity to neighbor cell, hashes of it's position and expected time will be generated
     * @param[in] x X-axis, longitude
     * @param[in] y Y-axis, latitude
     * @param[in] z Z-axis, altitude
     * @param[in] time Timestamp in format HHMMSS
     * @return Vector of string with tokens, as there can be several proximate cells
     */
    std::vector<std::string> generate_neighborhood_tokens(double x, double y, double z, long time) {
        std::vector<std::string> tokens;    // list of current cell and close cell hashes
        double r_min = 1;   // minimal distance not considered critical

        // finding center of actual cell
        int center_x = std::floor(x / grid_size);
        int center_y = std::floor(y / grid_size);
        int center_z = std::floor(z / grid_size);

        // local position in cell
        double local_x = x - (center_x * grid_size);
        double local_y = y - (center_y * grid_size);
        double local_z = z - (center_z * grid_size);

        // markers of border proximity
        int dx_min = 0;
        int dx_max = 0;
        int dy_min = 0;
        int dy_max = 0;
        int dz_min = 0;
        int dz_max = 0;

        // detecting X-axis border proximity
        if(local_x < r_min) {
            dx_min = -1;
        }
        if(local_x > grid_size - r_min) {
            dx_max = 1;
        }

        // detecting Y-axis border proximity
        if(local_y < r_min) {
            dy_min = -1;
        }
        if(local_y > grid_size - r_min) {
            dy_max = 1;
        }

        // detecting Z-axis border proximity
        if(local_z < r_min) {
            dz_min = -1;
        }
        if(local_z > grid_size - r_min) {
            dz_max = 1;
        }

        // cycle of position verification and close cell's hash generating
        for(int dx = dx_min; dx <= dx_max; dx++) {
            for(int dy = dy_min; dy <= dy_max; dy++) {
                for(int dz = dz_min; dz <= dz_max; dz++) {
                    std::string neighbor_cell_id = std::to_string(center_x + dx) + "," + std::to_string(center_y + dy) + "," + std::to_string(center_z + dz);
                    std::string payload = neighbor_cell_id + "_" + std::to_string(time);
                    tokens.push_back(generate_hash(payload));
                }
            }
        }
        return tokens;
    }

    /**
     * @brief Comparaison of own hash with other's hash, point on collision
     * @param[in] my_hash Hashed path point of current drone
     * @param[in] drone_id ID of other drone
     * @param[in] drone_hash Hashed path point of other drone
     */
    void compare(std::string my_hash, long drone_id, std::string drone_hash) {
        if (my_hash == drone_hash) {
            std::cout << id << " : Collision with " << drone_id << " in " << my_hash <<  std::endl;
        } else {
            std::cout << id << " : No collision with " << drone_id << std::endl;
        }
    }

    /**
     * @brief Generating hash of path point and storing
     * @param[in] raw_path Pointer of double-ended queue of future path
     */
    void path_hashing_and_saving(const std::deque<TrajectoryPoint> & raw_path) {
        this->path = raw_path; // storing to class variable
        for (auto& point : this->path) { // adding hashed combination of defined path points
            point.hash = this->generate_proximity_token(point.x, point.y, point.z, point.timestamp);
        }
    }

    /**
     * @return Full path of drone
     */
    std::deque<TrajectoryPoint> get_path() {
        return path;
    }

    /**
     * @brief Creating broadcast window to share only 10 next seconds of flight
     * @return Double-ended queue of 10 next seconds of flight
     */
    std::deque<std::string> broadcast_path() {
        this->broadcast_window.clear();
        long unsigned int window_size = 10;
        for (long unsigned int i = 0; i < window_size && i < path.size(); i++) {
            this->broadcast_window.push_back(path[i].hash);
        }
        return this->broadcast_window;
    }

    /**
     * @brief Comparaison of drone's broadcast window and neighbor's window
     * @param[in] received_broadcast_window Broadcast window of other drone
     * @return Bool of proximity in proposed time window
     */
    bool listen_broadcast_and_analyze(const std::deque<std::string> & received_broadcast_window) {
        long unsigned int window_size = 10;
        for (long unsigned int i = 0; i < window_size && i < path.size(); i++) {
            std::vector<std::string> my_neighborhood = generate_neighborhood_tokens(path[i].x, path[i].y, path[i].z, path[i].timestamp);
            for (const auto& my_hash : my_neighborhood) {
                for (const auto& neighbor_hash : received_broadcast_window) {
                    if (my_hash == neighbor_hash) {
                        std::cout << id << " : Collision risk detected at " << path[i].x << " " << path[i].y << " " << path[i].z << " " << path[i].timestamp << std::endl;
                        return true;
                    }
                }
            }
        }
        return false;
    }

    /**
     * @brief Moving broadcast window
     */
    void next_step() {
        if (!path.empty()) {
            path.pop_front();
        }
    }
};
