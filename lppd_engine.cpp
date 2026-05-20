#include <openssl/evp.h>
#include <cmath>
#include <string>
#include <sstream>
#include <iomanip>
#include <iostream>

class LPPD_Engine {
    private :
        long id ;   // id of drone
        double grid_size = 1.0;	// defining size of grid cell in m
        std::string salt; // the secret salt provided by A2RID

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

    void set_id() {
        this->id = rand() % 10000;
    }

    public :
		LPPD_Engine(double size, std::string daily_salt) : grid_size(size), salt(daily_salt) {
            set_id();
        }

    long get_id() {
        return id;
    }

    std::string get_id_formatted() {
        std::stringstream ss;
        ss << std::setw(4) << std::setfill('0') << id;
        return ss.str();
    }

    std::string get_cell_id(double x, double y, double z) {	// getting id of cell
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

    void listen_and_compare(std::string my_hash, long drone_id, std::string drone_hash) {
        if (my_hash == drone_hash) {
            std::cout << std::setw(4) << std::setfill('0') << id << " : Collision with " << std::setw(4) << std::setfill('0') << drone_id << std::endl;
        } else {
            std::cout << std::setw(4) << std::setfill('0') << id << " : No collision with " << std::setw(4) << std::setfill('0') << drone_id << std::endl;
        }
    }
};

int main() {
    std::string daily_salt = "somerandomsymbols";
    long timestamp = 162000; // equal to 16h 20m 0s, e.g. 4h 20m 0s = 042000
    double grid_size = 2.0;

    LPPD_Engine drone1 = LPPD_Engine(grid_size, daily_salt);
    LPPD_Engine drone2 = LPPD_Engine(grid_size, daily_salt);
    LPPD_Engine drone3 = LPPD_Engine(grid_size, daily_salt);

    drone1.get_cell_id(30.12, 15.2, 13.37);
    std::string hash1 = drone1.generate_proximity_token(30.12, 15.2, 13.37, timestamp);

    drone2.get_cell_id(30.12, 15.2, 13.37);
    std::string hash2 = drone1.generate_proximity_token(30.5, 15.70, 13.2, timestamp);

    drone3.get_cell_id(30.12, 15.2, 13.37);
    std::string hash3 = drone3.generate_proximity_token(14.12, 15.2, 13.37, timestamp);

    std::cout << "drone 1 ("<< drone1.get_id() << ") broadcasts: " << hash1 << std::endl;
    std::cout << "drone 2 ("<< drone2.get_id() << ") broadcasts: " << hash2 << std::endl;
    std::cout << "drone 3 ("<< drone3.get_id() << ") broadcasts: " << hash3 << std::endl;

    std::cout << std::endl;

    drone1.listen_and_compare(hash1, drone2.get_id(), hash2);
    drone1.listen_and_compare(hash1, drone3.get_id(), hash3);

    std::cout << std::endl;

    drone2.listen_and_compare(hash2, drone1.get_id(), hash1);
    drone2.listen_and_compare(hash2, drone3.get_id(), hash3);

    std::cout << std::endl;

    drone3.listen_and_compare(hash3, drone1.get_id(), hash1);
    drone3.listen_and_compare(hash3, drone2.get_id(), hash2);
}