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
 * @file sign.cpp
 * @brief Active drone telemetry broadcaster and A2RID signature generator.
 * @details This executable acts as active UAV node. It continuously reads drone's physical GPS coordinates, applies the Fiat-Shamir heuristic to generate a Zero-Knowledge Proof group signature using its Secret Signing Key, binds payload with the current Daily Salt, and broadcasts the encapsulated AridPDU over the designated network interface
 */

// How to use it
// move to a2rid folder
// g++ -std=c++17 -L/usr/lib !(setup|join|verify|open).cpp ./sha1/*.cpp ./base58/*.cpp -o sign -l pbc -l gmp -ltins
// sudo ./sign WIFI_INTERFACE < param/a.param

#include <ctime>
#include <chrono>
#include <cstdint>
#include <future>
#include <thread>
#include <fcntl.h>
#include <fstream>
#include <sstream>
#include <iostream>
#include "auxiliary.h"
#include "arid_pdu.h"

using namespace std::chrono;
using namespace std;
using namespace Tins;

int main(int argc, char *argv[]) {
    if (argc < 3) {
        std::cerr << "Usage: sudo ./sign <interface> <drone_id>" << std::endl;
        return 1;
    }
    std::string interface = argv[1];
    uint32_t drone_id = std::stoul(argv[2]);

    int lat = 0, lon = 0, alt = 0, speed = 0, cog = 0;

    // Pairing
    pairing_t pairing;

    /* Setup Pairing Parameters */
    char param[1024];
    size_t count = fread(param, 1, 1024, stdin);
    if (!count)
        pbc_die("input error");
    pairing_init_set_buf(pairing, param, count);

    element_t gt, g, X, Y, h, y1, y2, y3;   // Public key
    element_t ai, bi, ci, ki;   // Secret Signing Key
    element_init_G1(ai, pairing);
    element_init_G1(bi, pairing);
    element_init_G1(ci, pairing);
    element_init_Zr(ki, pairing);

    // Random Entropy
    char *src_rnd = (char *)"/dev/random";
    pbc_random_set_file(src_rnd);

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

    // Read Membership Certificate and Secret Signing Key (gpk, ki, ai, bi, ci)
    strStream.str(std::string());            // Clean the Stream
    inFile.open("secret_signing_key_i.txt"); // open the secret signing key
    strStream << inFile.rdbuf();             // read the file
    inFile.close();                          // close the file
    string gsk_i = strStream.str();          // str holds the content of the file
    Auxiliary::SetSecretSigning(gsk_i, ki, ai, bi, ci);

    element_t r1, r2, T1, T2, T3, T4, T5, T6, T7, member_Pi2, u, H;
    // Initialize Elements for 1. and 2. Signature Generation
    element_init_GT(member_Pi2, pairing);
    element_init_Zr(r1, pairing);
    element_init_Zr(r2, pairing);
    element_init_GT(T1, pairing);
    element_init_GT(T2, pairing);
    element_init_GT(T3, pairing);
    element_init_GT(T4, pairing);
    element_init_G1(T5, pairing);
    element_init_G1(T6, pairing);
    element_init_G1(T7, pairing);
    element_init_Zr(u, pairing);
    element_init_Zr(H, pairing);

    bool first_run = true;

    for (;;)
    {
        // if (first_run) {
            lat = 48665553;
            lon = 6157109;
            alt = 100000000;
            speed = 15;
            cog = 90;
            // first_run = false;
        // } else {
            // std::string filename = "../../../safe_telemetry_" + std::to_string(drone_id) + ".txt";
            // bool data_loaded = false;
            // while (!data_loaded) {
            //     std::ifstream telemetry_file(filename);
            //     std::string line;
            //     if (telemetry_file.is_open() && std::getline(telemetry_file, line) && !line.empty()) {
            //         std::stringstream ss(line);
            //         double parsed_lat, parsed_lon, parsed_alt;
            //         char comma;
            //         if (ss >> parsed_lat >> comma >> parsed_lon >> comma >> parsed_alt) {
            //             lat = static_cast<int>(parsed_lat * 1e6);
            //             lon = static_cast<int>(parsed_lon * 1e6);
            //             alt = static_cast<int>(parsed_alt * 1e6);
            //             speed = 15;
            //             cog = 90;
            //             data_loaded = true;
            //         }
            //         telemetry_file.close();
            //     }
            //     if (!data_loaded) {
            //         std::cout << "Waiting for LPPD telemetry..." << std::endl;
            //         std::this_thread::sleep_for(std::chrono::milliseconds(500));
            //     }
            // }
        // }

        std::string daily_salt = "";
        // std::string salt_filename = "../../../salt_" + std::to_string(drone_id) + ".txt";
        std::string salt_filename = "salt_" + std::to_string(drone_id) + ".txt"; // version for scalability
        std::ifstream salt_file(salt_filename);
        if (salt_file.is_open()) {
            std::getline(salt_file, daily_salt);
            salt_file.close();
        }

        int ts = std::time(nullptr); // Timestamp
        auto start = high_resolution_clock::now();

        // Setting
        element_random(r1);
        element_random(r2);

        // compute T5 T6 T7
        element_pow_zn(T5, ai, r2); // T5 = ai^r2
        element_pow_zn(T6, bi, r2); // T6 = bi^r2
        element_pow_zn(T7, ci, r1);
        element_pow_zn(T7, T7, r2); // T7 = ci^(r2r1)

        // compute Pi2
        element_pow_zn(member_Pi2, gt, ki); // Pi2 = gt^ki = e(Pi,g)

        // Encrypt Pi2 under the group public Key
        element_random(u);

        // compute T1 T2 T3
        element_pow_zn(T1, gt, u); // T1 = gt^u
        element_pow_zn(T2, h, u);  // T2 = h^u
        element_pow_zn(T3, y1, u);
        element_mul(T3, T3, member_Pi2); // T3 = y1^u * Pi2

        // H(T1||T2||T3)
        Auxiliary::Hash_T1_T2_T3(H, T1, T2, T3);

        // compute T4
        element_t temp_GT;
        element_init_GT(temp_GT, pairing);

        element_pow_zn(temp_GT, y2, u);
        element_pow_zn(T4, y3, H);
        element_pow_zn(T4, T4, u);
        element_mul(T4, T4, temp_GT); // T4 = y2^u * y3^(u*H(T1||T2||T3))

        // Compute S as a signature of knowledge

        // Set rp rm rv
        element_t rp, rm, rv;
        element_t tmp1_s, tmp2_s;
        element_init_Zr(rp, pairing); // ro
        element_init_Zr(rm, pairing); // mu
        element_init_Zr(rv, pairing); // ni
        element_init_GT(tmp1_s, pairing);
        element_init_GT(tmp2_s, pairing);

        // Set ro, mu, ni
        element_random(rp);
        element_random(rm);
        element_random(rv);

        element_t R1, R2, R3, R4, R5;
        element_init_GT(R1, pairing);
        element_init_GT(R2, pairing);
        element_init_GT(R3, pairing);
        element_init_GT(R4, pairing);
        element_init_GT(R5, pairing);

        // compute R1
        element_pairing(tmp1_s, g, T7);     // e(g, T7)
        element_pow_zn(tmp1_s, tmp1_s, rp); // e(g, T7)^rp
        element_pairing(tmp2_s, X, T6);     // e(X, T6)
        element_pow_zn(tmp2_s, tmp2_s, rm); // e(X, T6)^rm
        element_div(R1, tmp1_s, tmp2_s);    // R1 = e(g, T7)^rp / e(X, T6)^rm

        // compute R2
        element_pow_zn(R2, gt, rv); // R2 = gt^rv

        // compute R3
        element_pow_zn(R3, h, rv); // R3 = h^rv

        // compute R4
        element_pow_zn(tmp1_s, y1, rv);
        element_pow_zn(tmp2_s, gt, rm);
        element_mul(R4, tmp1_s, tmp2_s); // R4 = y1^rv * gt^rm

        // compute R5
        element_pow_zn(tmp2_s, y3, rv);
        element_pow_zn(tmp2_s, tmp2_s, H);
        element_pow_zn(R5, y2, rv);
        element_mul(R5, R5, tmp2_s); // R5 = y3^(rv*H(T1||T2||T3))

        string mes; // Message

        const unsigned char id_bytes[4] = {(drone_id >> 24), (drone_id >> 16), (drone_id >> 8), (drone_id >> 0)}; // STATIC ID
        const char latb[4] = {(lat >> 24), (lat >> 16), (lat >> 8), (lat >> 0)};                                  // Drone Latitude
        const char lonb[4] = {(lon >> 24), (lon >> 16), (lon >> 8), (lon >> 0)};                                  // Drone Longitude
        const char altb[4] = {(alt >> 24), (alt >> 16), (alt >> 8), (alt >> 0)};                                  // Drone Altitude
        const char speedb[4] = {(speed >> 24), (speed >> 24), (speed >> 24), (speed >> 24)};                      // Drone Speed
        const char cogb[4] = {(cog >> 24), (cog >> 24), (cog >> 24), (cog >> 24)};                                // Course Over Ground
        const char latub[4] = {(lat >> 24), (lat >> 16), (lat >> 8), (lat >> 0)};                                 // UAS Latitude
        const char lonub[4] = {(lon >> 24), (lon >> 16), (lon >> 8), (lon >> 0)};                                 // UAS Longitude
        const char altub[4] = {(alt >> 24), (alt >> 16), (alt >> 8), (alt >> 0)};                                 // UAS Altitude
        const char tsb[4] = {(ts >> 24), (ts >> 16), (ts >> 8), (ts >> 0)};                                       // Timestamp
        const char es_bytes[1] = {0x01};

        char message[41] = {
            (drone_id >> 24), (drone_id >> 16), (drone_id >> 8), (drone_id >> 0), // Static ID
            (lat >> 24), (lat >> 16), (lat >> 8), (lat >> 0),                     // Drone Latitude
            (lon >> 24), (lon >> 16), (lon >> 8), (lon >> 0),                     // Drone Longitude
            (alt >> 24), (alt >> 16), (alt >> 8), (alt >> 0),                     // Drone Altitude
            (speed >> 24), (speed >> 24), (speed >> 24), (speed >> 24),           // Speed
            (cog >> 24), (cog >> 24), (cog >> 24), (cog >> 24),                   // Course Over Ground (COG)
            (lat >> 24), (lat >> 16), (lat >> 8), (lat >> 0),                     // UAS Latitude
            (lon >> 24), (lon >> 16), (lon >> 8), (lon >> 0),                     // UAS Longitude
            (alt >> 24), (alt >> 16), (alt >> 8), (alt >> 0),                     // UAS Altitude
            (ts >> 24), (ts >> 16), (ts >> 8), (ts >> 0),                         // Timestamp
            0x01                                                                  // Emergency Code
        };

        std::vector<char> salted_message(message, message + sizeof(message));
        salted_message.insert(salted_message.end(), daily_salt.begin(), daily_salt.end());

        mes.append(reinterpret_cast<const char *>(id_bytes), sizeof(id_bytes) / sizeof(id_bytes[0]));
        mes.append(reinterpret_cast<const char *>(latb), sizeof(latb) / sizeof(latb[0]));
        mes.append(reinterpret_cast<const char *>(lonb), sizeof(lonb) / sizeof(lonb[0]));
        mes.append(reinterpret_cast<const char *>(altb), sizeof(altb) / sizeof(altb[0]));
        mes.append(reinterpret_cast<const char *>(speedb), sizeof(speedb) / sizeof(speedb[0]));
        mes.append(reinterpret_cast<const char *>(cogb), sizeof(cogb) / sizeof(cogb[0]));
        mes.append(reinterpret_cast<const char *>(latub), sizeof(latub) / sizeof(latub[0]));
        mes.append(reinterpret_cast<const char *>(lonub), sizeof(lonub) / sizeof(lonub[0]));
        mes.append(reinterpret_cast<const char *>(altub), sizeof(altub) / sizeof(altub[0]));
        mes.append(reinterpret_cast<const char *>(&tsb), sizeof(tsb) / sizeof(tsb[0]));
        mes.append(reinterpret_cast<const char *>(es_bytes), sizeof(es_bytes) / sizeof(es_bytes[0]));

        // Now, we will add the Signature LEN and then the Signature

        // compute c_H
        element_t c_H;
        element_init_Zr(c_H, pairing);
        Auxiliary::Hash_C(c_H, R1, R2, R3, R4, R5, g, gt, X, Y, h, y1, y2, y3, salted_message.data(), salted_message.size());

        element_t Sp, Sm, Sv;
        element_init_Zr(Sp, pairing);
        element_init_Zr(Sm, pairing);
        element_init_Zr(Sv, pairing);

        // compute Sp
        element_div(Sp, c_H, r1); // Sp = c_H/r1
        element_add(Sp, Sp, rp);  // Sp = c_H/r1 + rp

        // compute Sm
        element_mul(Sm, c_H, ki); // Sm = c_H*ki
        element_add(Sm, Sm, rm);  // Sm = c_H*ki + rm

        // compute Sv
        element_mul(Sv, c_H, u); // Sv = c_H*u
        element_add(Sv, Sv, rv); // Sv = Sv + rv

        auto end = high_resolution_clock::now();

        // Write Signature on a text file
        // Convert signature to hex string
        string sign = Auxiliary::SignatureToString(c_H, Sp, Sm, Sv, T1, T2, T3, T4, T5, T6, T7);

        int16_t sign_len = sign.length();
        sign_len = ntohs(sign_len);
        mes.append(reinterpret_cast<char *>(&sign_len), sizeof sign_len); // Signature Len

        // ARID^2 Protocol - Networking Part
        Allocators::register_allocator<EthernetII, AridPDU>(0xa21d);
        vector<uint8_t> payload(mes.begin(), mes.end());
        payload.insert(payload.end(), sign.begin(), sign.end());

        PacketSender sender(interface);
        // SMART NETWORKING: Check if we are on Loopback or Real Wi-Fi
        if (interface == "lo") {
            EthernetII eth = EthernetII("ff:ff:ff:ff:ff:ff", "00:c0:ca:af:60:ef") / AridPDU(payload.data(), payload.size());
            eth.payload_type(0xa21d);
            sender.send(eth, interface);
        } else {
            Dot11Data data = Dot11Data() / SNAP() / AridPDU(payload.data(), payload.size());
            data.addr1(Dot11::BROADCAST);
            data.addr2("00:c0:ca:af:60:ef");
            data.addr3(data.addr2());

            RadioTap radio = RadioTap() / data;
            radio.flags(Tins::RadioTap::FrameFlags());
            sender.send(radio, interface);
        }
        std::cout << "[ " << interface << " ] Broadcasted A2RID Packet -> Drone: " << drone_id << " | Lat: " << (lat / 1e6) << " | Lon: " << (lon / 1e6) << " | Alt: " << (alt / 1e6) << "m" << std::endl;
        // std::this_thread::sleep_for(std::chrono::seconds(1)); // comment for faster benchmark
        std::this_thread::sleep_for(std::chrono::milliseconds(100));
    }
    return 0;
}
