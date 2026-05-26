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

	// generating hash with SHA-256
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

	// adding salt to input
    std::string salting(const std::string& input) {
        return input + salt;
    }

    // automatic id generation during construction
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

    // getting id of cell, id is long from 0 to 9999, should be adapted in 4-digit for output
    long get_id() {
        return id;
    }

    // getting id of cell
    std::string get_cell_id(double x, double y, double z) {
        int cell_x = std::floor(x / grid_size);
        int cell_y = std::floor(y / grid_size);
        int cell_z = std::floor(z / grid_size);
        return std::to_string(cell_x) + "," + std::to_string(cell_y) + "," + std::to_string(cell_z);
    }

	// generating hashed position with expected time
    std::string generate_proximity_token(double x, double y, double z, long time) {
        std::string cell_id = get_cell_id(x, y, z);
        std::string payload = cell_id + "_" + std::to_string(time);
        return generate_hash(payload);
    }

	// generating hashed position with expected time, in case of being close to neighbor cells, hash of those cells would be generated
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

    // compare own hash with other's hash, point on collision
    void compare(std::string my_hash, long drone_id, std::string drone_hash) {
        if (my_hash == drone_hash) {
            std::cout << id << " : Collision with " << drone_id << " in " << my_hash <<  std::endl;
        } else {
            std::cout << id << " : No collision with " << drone_id << std::endl;
        }
    }

    // generating hash of path point and storing
    void path_hashing_and_saving(const std::deque<TrajectoryPoint> & raw_path) {
        this->path = raw_path; // storing to class variable
        for (auto& point : this->path) { // adding hashed combination of defined path points
            point.hash = this->generate_proximity_token(point.x, point.y, point.z, point.timestamp);
        }
    }

    // returns full path
    std::deque<TrajectoryPoint> get_path() {
        return path;
    }

    // returns only 3 seconds of future path's hash
    std::deque<std::string> broadcast_path() {
        this->broadcast_window.clear();
        long unsigned int window_size = 3;
        for (long unsigned int i = 0; i < window_size && i < path.size(); i++) { // TODO : d
            this->broadcast_window.push_back(path[i].hash);
        }
        return this->broadcast_window;
    }

    // compare drone's broadcast window with neighbor's window
    bool listen_broadcast_and_analyze(const std::deque<std::string> & received_broadcast_window) {
        long unsigned int window_size = 3;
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

    // moving broadcast window
    void next_step() {
        if (!path.empty()) {
            path.pop_front();
        }
    }
};
