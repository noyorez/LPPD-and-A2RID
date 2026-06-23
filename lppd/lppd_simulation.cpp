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
    LPPD_Engine drone8 = LPPD_Engine(grid_size, daily_salt);
    LPPD_Engine drone9 = LPPD_Engine(grid_size, daily_salt);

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
    std::cout << "drone 8 ("<< drone8.get_id() << ")" << std::endl;
    std::cout << "drone 9 ("<< drone9.get_id() << ")" << std::endl;
    std::cout << std::endl;

    // each drone checks occupation of same cell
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
    path_drone4.push_back({30.5,  15.2, 13.37, 162000, ""});
    path_drone4.push_back({31.12, 15.2, 13.37, 162001, ""});
    path_drone4.push_back({31.12, 16.3, 13.37, 162002, ""});    //collision here
    path_drone4.push_back({31.12, 17.5, 13.37, 162003, ""});
    path_drone4.push_back({31.12, 17.5, 11.5,  162004, ""});
    path_drone4.push_back({31.12, 17.5, 9.34,  162005, ""});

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
    path_drone5.push_back({34.5,  20.7,  9.37,  162000, ""});
    path_drone5.push_back({32.6,  18.5,  10.37, 162001, ""});
    path_drone5.push_back({31.12, 16.3,  13.37, 162002, ""});    //collision here
    path_drone5.push_back({28.2,  14.23, 15.37, 162003, ""});
    path_drone5.push_back({25.8,  10.5,  18.5,  162004, ""});
    path_drone5.push_back({22.0,  7.7,   20.34, 162005, ""});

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

    // Situation where drones are at boundaries of neighbor cells, and actually are too close
    std::cout << "##### Example with different cells, but close distance :" << std::endl;

    std::deque<TrajectoryPoint> path_drone8;   // defining path and timings for drone8
    path_drone8.push_back({10.0, 10.0, 10.0, 162000, ""});
    path_drone8.push_back({10.0, 15.0, 10.0, 162001, ""});
    path_drone8.push_back({10.0, 20.0, 10.0, 162002, ""});
    path_drone8.push_back({10.0, 25.0, 10.0, 162003, ""});
    path_drone8.push_back({10.0, 29.9, 10.0, 162004, ""});    // being too close here
    path_drone8.push_back({10.0, 35.0, 10.0, 162005, ""});
    path_drone8.push_back({10.0, 40.0, 10.0, 162006, ""});
    path_drone8.push_back({10.0, 45.0, 10.0, 162007, ""});
    path_drone8.push_back({10.0, 50.0, 10.0, 162008, ""});
    path_drone8.push_back({10.0, 55.0, 10.0, 162009, ""});
    path_drone8.push_back({10.0, 60.0, 10.0, 162010, ""});

    std::deque<TrajectoryPoint> path_drone9;   // defining path and timings for drone9
    path_drone9.push_back({30.0, 30.0, 10.0, 162000, ""});
    path_drone9.push_back({25.0, 30.0, 10.0, 162001, ""});
    path_drone9.push_back({20.0, 30.0, 10.0, 162002, ""});
    path_drone9.push_back({15.0, 30.0, 10.0, 162003, ""});
    path_drone9.push_back({9.9,  30.0, 10.0, 162004, ""});    // being too close here
    path_drone9.push_back({5.0,  30.0, 10.0, 162005, ""});
    path_drone9.push_back({0.0,  30.0, 10.0, 162006, ""});
    path_drone9.push_back({0.0,  25.0, 10.0, 162007, ""});
    path_drone9.push_back({0.0,  20.0, 10.0, 162008, ""});
    path_drone9.push_back({0.0,  15.0, 10.0, 162009, ""});
    path_drone9.push_back({0.0,  10.0, 10.0, 162010, ""});

    // drones receive paths and process them
    drone8.path_hashing_and_saving(path_drone8);
    drone9.path_hashing_and_saving(path_drone9);

    total_steps = std::max(drone8.get_path().size(), drone9.get_path().size());

    // start of simulation with several steps
    for(long unsigned int step=0; step < total_steps; step++) {
        std::cout << "Step " << step << " :" << std::endl;

        std::deque<std::string> path_window_drone8 = drone8.broadcast_path();
        std::deque<std::string> path_window_drone9 = drone9.broadcast_path();

        if(!drone8.listen_broadcast_and_analyze(path_window_drone9)){
            std::cout << "No collision detected" << std::endl;
            std::cout << std::endl;
        } else {
            std::cout << "Collision detected" << std::endl;
            std::cout << std::endl;
        }

        if(!drone9.listen_broadcast_and_analyze(path_window_drone8)) {
                std::cout << "No collision detected" << std::endl;
                std::cout << std::endl;
        } else {
            std::cout << "Collision detected" << std::endl;
            std::cout << std::endl;
        }

        // drones moving their broadcast window further
        drone8.next_step();
        drone9.next_step();
    }
}