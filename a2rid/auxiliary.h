/**
 * @file auxiliary.h
 * @brief Cryptographic auxiliary functions for A²RID Zero-Knowledge Proofs and key serialization
 */

#ifndef _AUXILIARY_
#define _AUXILIARY_
    #include <iostream>
    #include <fstream>
    #include <sstream>
    #include <string>
    #include <iomanip>
    #include <string.h>
    #include <pbc/pbc.h>
    #include <unistd.h>
    #include <cstdlib>
    #include <tins/tins.h>
    #include "sha1/sha1.h"
    #include "base58/base58.h"

using namespace std;

/**
 * @class Auxiliary
 * @brief Static helper class for hashing, encoding, and formatting PBC cryptographic elements
 */
class Auxiliary
{
public:
    /**
     * @brief Hashes a generator element and a public tracking element
     * @param[in] g The generator element of the group
     * @param[in] R The randomized element
     * @return Hexadecimal string representation of the SHA-1 digest
     */
    static string  Hash_g_R(element_t g, element_t R);

    /**
     * @brief Computes the SHA-1 digest of three group elements and maps it to a Zr element
     * @param[out] res The resulting mapped element in the field Zr
     * @param[in] T1 Group element T1 (part of the encrypted identity)
     * @param[in] T2 Group element T2 (part of the encrypted identity)
     * @param[in] T3 Group element T3 (part of the encrypted identity)
     */
    static void    Hash_T1_T2_T3(element_t res,element_t T1,element_t T2,element_t T3);

    /**
     * @brief The core Fiat-Shamir heuristic hash generating the Zero-Knowledge Challenge (c_H).
     * @details Binds the randomized mathematical commitments (R1-R5), the public key elements, and the drone's actual telemetry payload into a single unforgeable cryptographic challenge
     * @param[out] res The resulting challenge hash element allocated in Zr.
     * @param[in] R1 randomized proof commitment 1
     * @param[in] R2 randomized proof commitment 2
     * @param[in] R3 randomized proof commitment 3
     * @param[in] R4 randomized proof commitment 4
     * @param[in] R5 randomized proof commitment 5
     * @param[in] g Group public key generator
     * @param[in] gt Group public key target element
     * @param[in] X Group public key element X
     * @param[in] Y Group public key element Y
     * @param[in] h Group public key element h
     * @param[in] y1 Group public key element y1
     * @param[in] y2 Group public key element y2
     * @param[in] y3 Group public key element y3
     * @param[in] mes Pointer to the plaintext telemetry and salt payload
     * @param[in] len_mes Length of the telemetry payload in bytes
     */
    static void    Hash_C(element_t res,element_t R1,element_t R2,element_t R3,element_t R4, element_t R5,element_t g,element_t gt,element_t X, element_t Y, element_t h,element_t y1, element_t y2, element_t y3, char* mes, int len_mes);

    /**
     * @brief Converts a PBC cryptographic element into a Base58 encoded string
     * @param[in] elem The PBC element to encode
     * @return A Base58 formatted string safe for text-file storage or network transmission
     */
    static string  Element_to_BASE_58(element_t elem);

    /**
     * @brief Reconstructs a PBC cryptographic element from a Base58 encoded string
     * @param[out] elem The pre-initialized PBC element to populate
     * @param[in] elem_base58 The incoming Base58 string
     */
    static void    Element_from_BASE_58(element_t elem,string elem_base58);

    /**
     * @brief Serializes the complete 11-part A²RID mathematical signature into a single payload string
     * @return Base58 encoded string containing c, Sp, Sm, Sv, and T1 through T7 separated by newlines
     */
    static string  SignatureToString(element_t c,element_t Sp,element_t Sm,element_t Sv,element_t T1,element_t T2,element_t T3,element_t T4,element_t T5,element_t T6,element_t T7);

    /**
     * @brief Utility function to extract the next Base58 element from a newline-delimited string
     */
    static void    NextString(string & str,element_t elem);

    /**
     * @brief Deserializes an incoming network payload string back into the 11-part A²RID mathematical signature
     */
    static void    SignatureFromString(string signature, element_t c_H,element_t Sp,element_t Sm,element_t Sv,element_t T1,element_t T2,element_t T3,element_t T4,element_t T5,element_t T6,element_t T7);

    /**
     * @brief Serializes the Master Public Key into a storage string
    */
    static string  GroupPublicKeyToString(element_t g_w,element_t gt_w,element_t X_w,element_t Y_w,element_t h_w,element_t y1_w,element_t y2_w,element_t y3_w);

    /**
     * @brief Loads the Master Public Key from a storage string
     */
    static void    SetPublicKey(string gpk, element_t g_r, element_t gt_r, element_t X_r, element_t Y_r, element_t h_r, element_t y1_r, element_t y2_r, element_t y3_r);

    /**
     * @brief Serializes the Manufacturer's Secret Issuing Key (MSK)
     */
    static string  SecretIssuingKeyToString(element_t x, element_t y);

    /**
     * @brief Loads the Manufacturer's Secret Issuing Key (MSK)
     */
    static void    SetSecretIssuingKey(string ik, element_t x, element_t y);

    /**
     * @brief Serializes the Police Opening Key (OK) used to revoke anonymity
     * */
    static string  OpeningKeyToString(element_t x1, element_t x2, element_t x3, element_t x4, element_t x5);

    /**
     * @brief Loads the Police Opening Key (OK)
     */
    static void    SetOpeningKey(string ok, element_t x1, element_t x2, element_t x3, element_t x4, element_t x5);

    /**
     * @brief Serializes the Drone's Secret Signing Credential (gsk_i)
     */
    static string  SecretSigningKeyToString(element_t ki, element_t ai, element_t bi, element_t ci);

    /**
     * @brief Loads the Drone's Secret Signing Credential (gsk_i)
     */
    static void    SetSecretSigning(string gsk, element_t ki, element_t ai, element_t bi, element_t ci);

    /**
     * @brief Serializes the registered user tokens
     */
    static string  RegisterUserToString(element_t Pi1, element_t Pi2);

    /**
     * @brief Converts a standard integer into a 4-byte unsigned char array
     */
    static vector<unsigned char> intToBytes(int paramInt);
};
#endif