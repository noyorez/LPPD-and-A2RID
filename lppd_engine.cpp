#include <openssl/evp.h>
#include <cmath>
#include <string>
#include <sstream>
#include <iomanip>
#include <iostream>
#include <deque>
#include <random>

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

	// generating of hashed position with expected time
    std::string generate_proximity_token(double x, double y, double z, long time) {
        std::string cell_id = get_cell_id(x, y, z);
        std::string payload = cell_id + "_" + std::to_string(time);
        return generate_hash(payload);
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
        bool collision_detected = false;
        for (const auto& my_hash : broadcast_window) {
            for (const auto& neighbor_hash : received_broadcast_window) {
                if (my_hash == neighbor_hash) {
                    collision_detected = true;
                    std::cout << get_id() << " : collision in hash : " << my_hash << std::endl;
                    break;
                }
            }
        }
        return collision_detected;
    }

    // moving broadcast window
    void next_step() {
        if (!path.empty()) {
            path.pop_front();
        }
    }
};

int main() {
    std::string daily_salt = "somerandomsymbols";
    long timestamp = 162000; // equal to 16h 20m 0s, e.g. 4h 20m 0s = 042000
    double grid_size = 2.0;

    // creation of drones
    LPPD_Engine drone1 = LPPD_Engine(grid_size, daily_salt);
    LPPD_Engine drone2 = LPPD_Engine(grid_size, daily_salt);
    LPPD_Engine drone3 = LPPD_Engine(grid_size, daily_salt);
    LPPD_Engine drone4 = LPPD_Engine(grid_size, daily_salt);
    LPPD_Engine drone5 = LPPD_Engine(grid_size, daily_salt);
    LPPD_Engine drone6 = LPPD_Engine(grid_size, daily_salt);
    LPPD_Engine drone7 = LPPD_Engine(grid_size, daily_salt);

    // agents exchange one hashed path point to test collision detection (drone1 and drone2 should collide)
    std::cout << "##### Simple example :" << std::endl;
    std::cout << std::endl;

    // defining one occupied cell for each drone
    std::string hash1 = drone1.generate_proximity_token(30.12, 15.2, 13.37, timestamp);
    std::string hash2 = drone1.generate_proximity_token(30.5, 15.70, 13.2, timestamp);
    std::string hash3 = drone3.generate_proximity_token(14.12, 15.2, 13.37, timestamp);

    // output of id and hash
    std::cout << "drone 1 ("<< drone1.get_id() << ") broadcasts: " << hash1 << std::endl;
    std::cout << "drone 2 ("<< drone2.get_id() << ") broadcasts: " << hash2 << std::endl;
    std::cout << "drone 3 ("<< drone3.get_id() << ") broadcasts: " << hash3 << std::endl;
    std::cout << "drone 4 ("<< drone4.get_id() << ")" << std::endl;
    std::cout << "drone 5 ("<< drone5.get_id() << ")" << std::endl;
    std::cout << "drone 6 ("<< drone6.get_id() << ")" << std::endl;
    std::cout << "drone 7 ("<< drone7.get_id() << ")" << std::endl;
    std::cout << std::endl;

    // each drone checks occupation of same cell    TODO : create drone list and replace with for-for search
    drone1.compare(hash1, drone2.get_id(), hash2);
    drone1.compare(hash1, drone3.get_id(), hash3);
    std::cout << std::endl;

    drone2.compare(hash2, drone1.get_id(), hash1);
    drone2.compare(hash2, drone3.get_id(), hash3);
    std::cout << std::endl;

    drone3.compare(hash3, drone1.get_id(), hash1);
    drone3.compare(hash3, drone2.get_id(), hash2);
    std::cout << std::endl;

    std::cout << "##### Example with static broadcast window :" << std::endl; // agents share several future path points
    std::cout << std::endl;

    std::deque<TrajectoryPoint> path_drone4;    // defining path and timings for drone4
    path_drone4.push_back({30.5, 15.2, 13.37, 162000, ""});
    path_drone4.push_back({31.12, 15.2, 13.37, 162001, ""});
    path_drone4.push_back({31.12, 16.3, 13.37, 162002, ""});    //collision here
    path_drone4.push_back({31.12, 17.5, 13.37, 162003, ""});
    path_drone4.push_back({31.12, 17.5, 11.5, 162004, ""});
    path_drone4.push_back({31.12, 17.5, 9.34, 162005, ""});

    std::cout << "First path point of drone 4 before hash generation :" << std::endl; // output of first path point without hash (drone4)
    std::cout << path_drone4.front().x << " " << path_drone4.front().y << " " << path_drone4.front().z << " " <<  path_drone4.front().timestamp << " " <<  path_drone4.front().hash << std::endl;
    std::cout << std::endl;

    drone4.path_hashing_and_saving(path_drone4);    // path hashed and stored in class variable

    std::cout << "First path point of drone 4 after hash generation :" << std::endl;  // output of first path point with hash (drone4)
    std::cout << drone4.get_path().front().x << " " << drone4.get_path().front().y << " " << drone4.get_path().front().z << " " <<  drone4.get_path().front().timestamp << " " <<  drone4.get_path().front().hash << std::endl;
    std::cout << std::endl;

    std::cout << "Collision path point of drone 4 :" << std::endl;  // hash of collision point
    std::cout << drone4.get_path()[2].x << " " << drone4.get_path()[2].y << " " << drone4.get_path()[2].z << " " <<  drone4.get_path()[2].timestamp << " " <<  drone4.get_path()[2].hash << std::endl;
    std::cout << std::endl;

    std::deque<TrajectoryPoint> path_drone5;    // defining path and timings for drone5
    path_drone5.push_back({34.5, 20.7, 9.37, 162000, ""});
    path_drone5.push_back({32.6, 18.5, 10.37, 162001, ""});
    path_drone5.push_back({31.12, 16.3, 13.37, 162002, ""});    //collision here
    path_drone5.push_back({28.2, 14.23, 15.37, 162003, ""});
    path_drone5.push_back({25.8, 10.5, 18.5, 162004, ""});
    path_drone5.push_back({22.0, 7.7, 20.34, 162005, ""});

    std::cout << "First path point of drone 5 before hash generation :" << std::endl; // output of first path point without hash (drone5)
    std::cout << path_drone5.front().x << " " << path_drone5.front().y << " " << path_drone5.front().z << " " <<  path_drone5.front().timestamp << " " <<  path_drone5.front().hash << std::endl;
    std::cout << std::endl;

    drone5.path_hashing_and_saving(path_drone5);    // path hashed and stored in class variable

    std::cout << "First path point of drone 5 after hash generation :" << std::endl;  // output of first path point with hash (drone5)
    std::cout << drone5.get_path().front().x << " " << drone5.get_path().front().y << " " << drone5.get_path().front().z << " " <<  drone5.get_path().front().timestamp << " " <<  drone5.get_path().front().hash << std::endl;
    std::cout << std::endl;

    std::cout << "Collision path point of drone 5 :" << std::endl;  // hash of collision point
    std::cout << drone5.get_path()[2].x << " " << drone5.get_path()[2].y << " " << drone5.get_path()[2].z << " " <<  drone5.get_path()[2].timestamp << " " <<  drone5.get_path()[2].hash << std::endl;
    std::cout << std::endl;

    //generating broadcast windows, exchanging hashes and detecting collision
    std::deque<std::string> path_window_drone4 = drone4.broadcast_path();
    std::deque<std::string> path_window_drone5 = drone5.broadcast_path();

    if(!drone4.listen_broadcast_and_analyze(path_window_drone5)){
        std::cout << "No collision detected" << std::endl;
        std::cout << std::endl;
    } else {
        std::cout << "Collision detected" << std::endl;
        std::cout << std::endl;
    }

    if(!drone5.listen_broadcast_and_analyze(path_window_drone4)) {
            std::cout << "No collision detected" << std::endl;
            std::cout << std::endl;
    } else {
        std::cout << "Collision detected" << std::endl;
        std::cout << std::endl;
    }

    std::cout << "##### Example with longer path and moving broadcast window :" << std::endl;

    std::deque<TrajectoryPoint> path_drone6;   // defining path and timings for drone6
    path_drone6.push_back({10.0, 10.0, 10.0, 162000, ""});
    path_drone6.push_back({10.0, 15.0, 10.0, 162001, ""});
    path_drone6.push_back({10.0, 20.0, 10.0, 162002, ""});
    path_drone6.push_back({10.0, 25.0, 10.0, 162003, ""});
    path_drone6.push_back({10.0, 30.0, 10.0, 162004, ""});    // collision here (will be detected on 3-rd step with 3-step broadcast window)
    path_drone6.push_back({10.0, 35.0, 10.0, 162005, ""});
    path_drone6.push_back({10.0, 40.0, 10.0, 162006, ""});
    path_drone6.push_back({10.0, 45.0, 10.0, 162007, ""});
    path_drone6.push_back({10.0, 50.0, 10.0, 162008, ""});
    path_drone6.push_back({10.0, 55.0, 10.0, 162009, ""});
    path_drone6.push_back({10.0, 60.0, 10.0, 162010, ""});

    std::deque<TrajectoryPoint> path_drone7;   // defining path and timings for drone6
    path_drone7.push_back({30.0, 30.0, 10.0, 162000, ""});
    path_drone7.push_back({25.0, 30.0, 10.0, 162001, ""});
    path_drone7.push_back({20.0, 30.0, 10.0, 162002, ""});
    path_drone7.push_back({15.0, 30.0, 10.0, 162003, ""});
    path_drone7.push_back({10.0, 30.0, 10.0, 162004, ""});    // collision here (will be detected on 3-rd step with 3-step broadcast window)
    path_drone7.push_back({5.0,  30.0, 10.0, 162005, ""});
    path_drone7.push_back({0.0,  30.0, 10.0, 162006, ""});
    path_drone7.push_back({0.0,  25.0, 10.0, 162007, ""});
    path_drone7.push_back({0.0,  20.0, 10.0, 162008, ""});
    path_drone7.push_back({0.0,  15.0, 10.0, 162009, ""});
    path_drone7.push_back({0.0,  10.0, 10.0, 162010, ""});

    // drones receive paths and process them
    drone6.path_hashing_and_saving(path_drone6);
    drone7.path_hashing_and_saving(path_drone7);

    size_t total_steps = std::max(drone6.get_path().size(), drone7.get_path().size());

    // start of simulation with several steps
    for(long unsigned int step=0; step < total_steps; step++) {
        std::cout << "Step " << step << " :" << std::endl;

        std::deque<std::string> path_window_drone6 = drone6.broadcast_path();
        std::deque<std::string> path_window_drone7 = drone7.broadcast_path();

        if(!drone6.listen_broadcast_and_analyze(path_window_drone7)){
            std::cout << "No collision detected" << std::endl;
            std::cout << std::endl;
        } else {
            std::cout << "Collision detected" << std::endl;
            std::cout << std::endl;
        }

        if(!drone7.listen_broadcast_and_analyze(path_window_drone6)) {
                std::cout << "No collision detected" << std::endl;
                std::cout << std::endl;
        } else {
            std::cout << "Collision detected" << std::endl;
            std::cout << std::endl;
        }

        // drones moving their broadcast window further
        drone6.next_step();
        drone7.next_step();
    }
}