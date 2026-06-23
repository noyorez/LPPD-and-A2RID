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

// How to use it
// move to a2rid folder
// g++ !(setup|join|sign|open).cpp ./sha1/*.cpp ./base58/*.cpp -o verify -l pbc -l gmp -ltins
// sudo ./verify WIFI_INTERFACE < param/a.param


/**
 * @file verify.cpp
 * @brief Enforcement Ground Station node for intercepting and verifying A²RID packets.
 * @details This executable acts as the Police Radar. It utilizes libtins to sniff the local network interface for broadcasted AridPDU frames. Upon interception, it decodes the Base58 signature and executes pairing-based cryptographic verification to mathematically prove the drone's authorization status without revealing its true identity
 */

#include <iostream>
#include <ctime>
#include <chrono>
#include <fstream>
#include <sstream>
#include <tins/tins.h>
#include "auxiliary.h"
#include "arid_pdu.h"
#include "colors.h"

using namespace Tins;
using namespace std::chrono;
using namespace std;

int main(int argc, char *argv[])
{
    // Pairing
    pairing_t pairing;

    /* Setup Pairing Parameters */
    char param[1024];
    size_t count = fread(param, 1, 1024, stdin);
    if (!count)
        pbc_die("input error");
    pairing_init_set_buf(pairing, param, count);

    // Public key
    element_t gt;
    element_t g;
    element_t X;
    element_t Y;
    element_t h;
    element_t y1;
    element_t y2;
    element_t y3;

    // Init Public Key gpk
    element_init_G1(g, pairing);
    element_init_GT(gt, pairing);
    element_init_G1(X, pairing);
    element_init_G1(Y, pairing);
    element_init_GT(h, pairing);
    element_init_GT(y1, pairing);
    element_init_GT(y2, pairing);
    element_init_GT(y3, pairing);

    // Read Public Key from file
    std::ifstream inFile;
    inFile.open("public_key.txt"); // open the public key
    std::stringstream strStream;
    strStream << inFile.rdbuf();  // read the file
    inFile.close();               // close the file
    string gpk = strStream.str(); // str holds the content of the file
    Auxiliary::SetPublicKey(gpk, g, gt, X, Y, h, y1, y2, y3);

    // elements
    element_t T1r, T2r, T3r, T4r;
    element_t T5r, T6r, T7r;
    element_t c_Hr;
    element_t Hr;
    element_t Spr;
    element_t Smr;
    element_t Svr;

    // init
    element_init_GT(T1r, pairing);
    element_init_GT(T2r, pairing);
    element_init_GT(T3r, pairing);
    element_init_GT(T4r, pairing);
    element_init_G1(T5r, pairing);
    element_init_G1(T6r, pairing);
    element_init_G1(T7r, pairing);
    element_init_Zr(Spr, pairing);
    element_init_Zr(Smr, pairing);
    element_init_Zr(Svr, pairing);
    element_init_Zr(Hr, pairing);
    element_init_Zr(c_Hr, pairing);

    // Networking Part
    Allocators::register_allocator<EthernetII, AridPDU>(0xa21d);
    Allocators::register_allocator<SLL, AridPDU>(0xa21d);
    SnifferConfiguration config;        // Comment the config part if you want to test in local
    config.set_direction(PCAP_D_IN);
    config.set_immediate_mode(true);
    // config.set_rfmon(true);          // SIOCGIWPRIV: Argument list too long
    Sniffer sniffer(argv[1], config);

    // UNCOMMENT FOR BENCHMARK
    int iteration = 0;
    std::ofstream csv_file("verification_benchmarks.csv");
    if (csv_file.is_open()) {
        csv_file << "Iteration,Time_us\n";
    } else {
        std::cerr << "Warning: Could not open CSV file for verification logging." << std::endl;
    }


    std::cout << "[ lo ] Police Radar ACTIVE. Listening for A2RID packets..." << std::endl;

    int total_valid = 0;
    int total_denied = 0;
    int total_salt_errors = 0;

    for (;;)
    {
        try
        {
            Packet pkt(sniffer.next_packet());
            const AridPDU &arid = pkt.pdu()->rfind_pdu<AridPDU>();
            if (arid.pdu_type() == PDU::USER_DEFINED_PDU)
            {
                std::cout << "\n[!] A2RID PDU CAUGHT! Verifying Cryptography..." << std::endl;
                vector<uint8_t> buffer = arid.get_buffer();

                // Message
                const char recv_payload[41] = {
                    buffer[0], buffer[1], buffer[2], buffer[3],     // STATIC ID
                    buffer[4], buffer[5], buffer[6], buffer[7],     // Drone Latitude
                    buffer[8], buffer[9], buffer[10], buffer[11],   // Drone Longitude
                    buffer[12], buffer[13], buffer[14], buffer[15], // Drone Altitude
                    buffer[16], buffer[17], buffer[18], buffer[19], // Drone Speed
                    buffer[20], buffer[21], buffer[22], buffer[23], // Drone COG
                    buffer[24], buffer[25], buffer[26], buffer[27], // UAS Latitude
                    buffer[28], buffer[29], buffer[30], buffer[31], // UAS Longitude
                    buffer[32], buffer[33], buffer[34], buffer[35], // UAS Altitude
                    buffer[36], buffer[37], buffer[38], buffer[39], // Timestamp
                    buffer[40]                                      // Emergency Code
                };

                uint16_t len_sign = buffer[41] * 256 + buffer[42];                                     // Signature Len
                string sign(buffer.begin() + (sizeof(recv_payload) + sizeof(len_sign)), buffer.end()); // Signature

                // compare variables
                bool cmp_value_1 = 0;
                bool cmp_value_2 = 0;

                // UNCOMMENT FOR BENCHMARK
                auto start = high_resolution_clock::now();


                Auxiliary::SignatureFromString(sign, c_Hr, Spr, Smr, Svr, T1r, T2r, T3r, T4r, T5r, T6r, T7r);

                Auxiliary::Hash_T1_T2_T3(Hr, T1r, T2r, T3r);

                // compute R1'
                element_t tmp_1;
                element_t tmp_2;
                element_t tmp_3;
                element_t R1_;
                element_init_GT(R1_, pairing);
                element_init_GT(tmp_1, pairing);
                element_init_GT(tmp_2, pairing);
                element_init_GT(tmp_3, pairing);

                element_pairing(tmp_1, g, T7r);     // e(g, T7)
                element_pow_zn(tmp_2, tmp_1, Spr);  // e(g, T7)^rp
                element_pairing(tmp_1, X, T6r);     // e(X, T6)
                element_pow_zn(tmp_3, tmp_1, Smr);  // e(X, T6)^rm
                element_div(R1_, tmp_2, tmp_3);     // e(g, T7)^rp / e(X, T6)^rm
                element_pairing(tmp_3, X, T5r);     // e(X, T5)
                element_pow_zn(tmp_3, tmp_3, c_Hr); // e(X, T5)^H
                element_div(R1_, R1_, tmp_3);       // e(g, T7)^rp / e(X, T6)^rm / e(X, T5)^H ==> e(g, T7)^rp / [e(X, T6)^rm * e(X, T5)^H]

                // compute R2'
                element_t R2_;
                element_init_GT(R2_, pairing);

                element_pow_zn(R2_, gt, Svr);     // R2 = gt^v
                element_pow_zn(tmp_1, T1r, c_Hr); // T1^H
                element_div(R2_, R2_, tmp_1);     // R2 = gt^v/T1^H

                // compute R3'
                element_t R3_;
                element_init_GT(R3_, pairing);

                element_pow_zn(tmp_1, h, Svr);    // h^v
                element_pow_zn(tmp_2, T2r, c_Hr); // T2^H
                element_sub(R3_, tmp_1, tmp_2);   // R3 = h^v- T2^H

                // compute R4'
                element_t R4_;
                element_init_GT(R4_, pairing);

                element_pow_zn(tmp_1, y1, Svr);   // y1^v
                element_pow_zn(tmp_2, gt, Smr);   // gt^m
                element_mul(tmp_3, tmp_1, tmp_2); // y^v * gt^m
                element_pow_zn(tmp_1, T3r, c_Hr); // T3^H
                element_sub(R4_, tmp_3, tmp_1);   // R4 = (y1^v * gt^m) - T3^H

                // compute R5'
                element_t R5_, tmp_pow, tmp_div;
                element_init_GT(R5_, pairing);
                element_init_Zr(tmp_pow, pairing);
                element_init_GT(tmp_div, pairing);

                element_pow_zn(R5_, y2, Svr);          // R5 = y2^v
                element_pow_zn(tmp_div, y3, Hr);       // y3^H
                element_pow_zn(tmp_div, tmp_div, Svr); // y3^(H*v)
                element_mul(R5_, R5_, tmp_div);        // R5 = y2^v * y3^(H*v)
                element_pow_zn(tmp_div, T4r, c_Hr);    // T4^H
                element_div(R5_, R5_, tmp_div);        //  [y2^v * y3^(H*v)]/T4^H

                // check c_H == c_H'
                element_t check_c_H;
                element_init_Zr(check_c_H, pairing);

                uint32_t extracted_id = (buffer[0] << 24) | (buffer[1] << 16) | (buffer[2] << 8) | buffer[3];
                std::string real_drone_id = std::to_string(extracted_id);
                std::string expected_salt = "SuperSecretSalt228";
                // std::string filename = "../../salt_" + real_drone_id + ".txt";
                std::string filename = "salt_" + real_drone_id + ".txt"; // version for scalability

                std::vector<char> salted_payload(recv_payload, recv_payload + sizeof(recv_payload));
                std::ifstream check_salt_file(filename);
                if (check_salt_file.is_open()) { // Only expect the salt if we have already issued it
                    salted_payload.insert(salted_payload.end(), expected_salt.begin(), expected_salt.end());
                    check_salt_file.close();
                }
                check_salt_file.close();

                Auxiliary::Hash_C(check_c_H, R1_, R2_, R3_, R4_, R5_, g, gt, X, Y, h, y1, y2, y3, salted_payload.data(), salted_payload.size());

                // check e(T 5 , Y ) == e(g, T 6 )
                element_t check_1;
                element_init_GT(check_1, pairing);

                element_t check_2;
                element_init_GT(check_2, pairing);

                element_pairing(check_1, T5r, Y);
                element_pairing(check_2, g, T6r);

                // cmp_value_1
                cmp_value_1 = element_cmp(check_c_H, c_Hr); // 0==success

                // cmp_value_2
                cmp_value_2 = element_cmp(check_1, check_2); // 0==success

                // UNCOMMENT FOR BENCHMARK
                auto end = high_resolution_clock::now();
                auto diff_ms = duration_cast<milliseconds>(end - start);
                auto diff_us = duration_cast<microseconds>(end - start);

                iteration++;
                std::cout << "\033[1;33m[BENCHMARK " << iteration << "] Verification Time: " << diff_ms.count() << " ms (" << diff_us.count() << " us)\033[0m\n";

                if (csv_file.is_open()) {
                    csv_file << iteration << "," << diff_us.count() << "\n";
                    csv_file.flush();
                }

                if (iteration == 10000) {
                    std::cout << "\n\033[1;32m[SUCCESS] 10,000 Verification benchmarks logged to verification_benchmarks.csv!\033[0m\n";
                    std::cout << "\n[Test Complete] Valid: " << total_valid << " | Denied: " << total_denied << "Salt Errors :" << total_salt_errors << std::endl;
                    if (csv_file.is_open()) {
                        csv_file.close();
                    }
                    return 0;
                }


                if (cmp_value_1 == 0 && cmp_value_2 == 0) {
                    std::cout << GREEN << "\n[ V ] Valid Signature! Drone ID: " << extracted_id << RESET << std::endl;
                    std::ofstream saltfile(filename);
                    if (saltfile.is_open()) {
                        saltfile << expected_salt;
                        saltfile.close();
                        total_valid++;
                        std::cout << GREEN << "      -> [AUTHORITY] Access Granted. Salt distributed to Drone " << real_drone_id << "." << RESET << std::endl;
                    } else {
                        total_salt_errors++;
                        std::cout << RED << "      -> [!] Error writing salt file!" << RESET << std::endl;
                    }
                } else {
                    total_denied++;
                    std::cout << RED << "\n[ X ] Signature Not Valid. Access Denied." << RESET << std::endl;
                    // Optionally, can be upgraded with change of salt in case when drone without valid signature have valid salt, but needs overlapping dual-salt grace period, while all valid drones don’t have new salt
                }
            }
        }
        catch (malformed_packet &)
        {
        }
        catch (pdu_not_found &)
        {
        }
    }
    // UNCOMMENT FOR BENCHMARK
    if (csv_file.is_open()) {
        csv_file.close();
    }
    return 0;
}
