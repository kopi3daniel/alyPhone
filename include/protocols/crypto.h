/**
 * ---------------------------------------------------------------------------
 * crypto.h - Chiffrement et sécurité pour Téléphone LoRa
 * ---------------------------------------------------------------------------
 * 
 * Ce fichier déclare la classe CryptoManager qui gère :
 * - Le chiffrement/déchiffrement AES-128 des communications
 * - La gestion des clés partagées
 * - L'authentification par ID unique
 * - La vérification d'intégrité (hash simple)
 * - La génération de nombres aléatoires
 * - La protection des données sensibles
 */

#ifndef CRYPTO_H
#define CRYPTO_H

#include "stm32f1xx_hal.h"
#include "config.h"
#include <stdint.h>

// ============================================
// CONSTANTES DE CHIFFREMENT
// ============================================
#define AES_BLOCK_SIZE      16      // Taille d'un bloc AES (128 bits)
#define AES_KEY_SIZE        16      // Taille d'une clé AES-128
#define AES_ROUNDS          10      // Nombre de rounds pour AES-128
#define MAX_KEY_COUNT       10      // Nombre max de clés stockées

// ============================================
// TYPES DE CHIFFREMENT
// ============================================
typedef enum {
    CIPHER_NONE,            // Pas de chiffrement
    CIPHER_AES_128_ECB,     // AES-128 mode ECB (simple)
    CIPHER_AES_128_CBC      // AES-128 mode CBC (recommandé)
} CipherType_t;

// ============================================
// STRUCTURE D'UNE CLÉ
// ============================================
typedef struct {
    uint8_t key[AES_KEY_SIZE];      // La clé elle-même (16 octets)
    uint16_t keyId;                  // Identifiant de la clé
    char     name[16];               // Nom descriptif
    uint32_t created;                // Date de création
    bool     active;                 // Clé active ?
} CryptoKey_t;

// ============================================
// STRUCTURE POUR UN BLOC CHIFFRÉ
// ============================================
typedef struct {
    uint8_t  encrypted;              // true = chiffré, false = clair
    uint8_t  cipherType;            // Type de chiffrement utilisé
    uint16_t keyId;                  // Quelle clé a été utilisée
    uint8_t  iv[AES_BLOCK_SIZE];    // Vecteur d'initialisation (CBC)
    uint8_t  data[256];             // Données chiffrées
    uint16_t dataLength;             // Longueur des données
} EncryptedBlock_t;

// ============================================
// CLASSE PRINCIPALE
// ============================================
class CryptoManager {
    
private:
    // ============================================
    // CLÉS STOCKÉES
    // ============================================
    CryptoKey_t keys[MAX_KEY_COUNT];
    uint8_t keyCount;
    uint8_t activeKeyIndex;         // Index de la clé active
    
    // ============================================
    // ÉTAT
    // ============================================
    bool encryptionEnabled;         // Chiffrement activé globalement ?
    CipherType_t currentCipher;     // Type de chiffrement actuel
    
    // ============================================
    // TABLES DE L'AES
    // ============================================
    
    // S-Box (table de substitution)
    static const uint8_t sbox[256];
    
    // Inverse S-Box
    static const uint8_t rsbox[256];
    
    // Table de multiplication par 2 dans GF(2^8)
    static const uint8_t mul2[256];
    
    // Table de multiplication par 3 dans GF(2^8)
    static const uint8_t mul3[256];
    
    // Constante de round (Rcon)
    static const uint8_t rcon[10];
    
    // ============================================
    // FONCTIONS AES INTERNES
    // ============================================
    
    // Étend la clé (Key Expansion)
    void keyExpansion(const uint8_t* key, uint8_t* roundKeys);
    
    // SubBytes : substitution de chaque octet via la S-Box
    void subBytes(uint8_t* state);
    
    // Inverse SubBytes
    void invSubBytes(uint8_t* state);
    
    // ShiftRows : décalage des lignes
    void shiftRows(uint8_t* state);
    
    // Inverse ShiftRows
    void invShiftRows(uint8_t* state);
    
    // MixColumns : mélange des colonnes
    void mixColumns(uint8_t* state);
    
    // Inverse MixColumns
    void invMixColumns(uint8_t* state);
    
    // AddRoundKey : XOR avec la clé de round
    void addRoundKey(uint8_t* state, const uint8_t* roundKey);
    
    // Chiffre un bloc de 16 octets
    void aesEncryptBlock(const uint8_t* input, uint8_t* output, const uint8_t* roundKeys);
    
    // Déchiffre un bloc de 16 octets
    void aesDecryptBlock(const uint8_t* input, uint8_t* output, const uint8_t* roundKeys);
    
    // Padding PKCS7 pour aligner les données sur 16 octets
    uint16_t pkcs7Pad(uint8_t* data, uint16_t length);
    
    // Supprime le padding PKCS7
    uint16_t pkcs7Unpad(uint8_t* data, uint16_t length);
    
    // XOR deux buffers
    void xorBlocks(uint8_t* a, const uint8_t* b, uint8_t length);
    
public:
    // ============================================
    // CONSTRUCTEUR ET INITIALISATION
    // ============================================
    CryptoManager();
    void init(void);
    
    // ============================================
    // ACTIVATION DU CHIFFREMENT
    // ============================================
    
    // Active/désactive le chiffrement global
    void setEncryptionEnabled(bool enabled);
    
    // Vérifie si le chiffrement est activé
    bool isEncryptionEnabled(void);
    
    // Définit le type de chiffrement
    void setCipherType(CipherType_t type);
    
    // Retourne le type de chiffrement actuel
    CipherType_t getCipherType(void);
    
    // ============================================
    // GESTION DES CLÉS
    // ============================================
    
    // Ajoute une nouvelle clé
    bool addKey(const uint8_t* key, const char* name);
    
    // Supprime une clé par index
    bool removeKey(uint8_t index);
    
    // Active une clé spécifique
    bool setActiveKey(uint8_t index);
    
    // Retourne l'index de la clé active
    uint8_t getActiveKeyIndex(void);
    
    // Retourne une clé par index
    CryptoKey_t* getKey(uint8_t index);
    
    // Retourne le nombre de clés stockées
    uint8_t getKeyCount(void);
    
    // Génère une clé aléatoire (basée sur l'UID du MCU)
    void generateRandomKey(uint8_t* keyBuffer);
    
    // Importe une clé depuis une chaîne hexadécimale
    bool importKeyFromHex(const char* hexString, const char* name);
    
    // Exporte la clé active en chaîne hexadécimale
    void exportKeyToHex(char* hexString);
    
    // ============================================
    // CHIFFREMENT / DÉCHIFFREMENT
    // ============================================
    
    // Chiffre un bloc de données
    // Retourne la taille chiffrée (inclut padding)
    uint16_t encrypt(uint8_t* input, uint16_t inputLength,
                    uint8_t* output, uint16_t maxOutputLength);
    
    // Déchiffre un bloc de données
    // Retourne la taille originale (après unpadding)
    uint16_t decrypt(uint8_t* input, uint16_t inputLength,
                    uint8_t* output, uint16_t maxOutputLength);
    
    // Chiffre un paquet LoRa complet
    bool encryptPacket(uint8_t* packet, uint16_t* packetLength);
    
    // Déchiffre un paquet LoRa complet
    bool decryptPacket(uint8_t* packet, uint16_t* packetLength);
    
    // ============================================
    // AUTHENTIFICATION
    // ============================================
    
    // Vérifie l'identité d'un expéditeur
    bool verifySender(uint16_t senderId);
    
    // Génère un code d'authentification simple (hash)
    uint32_t generateAuthCode(const uint8_t* data, uint16_t length);
    
    // Vérifie un code d'authentification
    bool verifyAuthCode(const uint8_t* data, uint16_t length, uint32_t authCode);
    
    // ============================================
    // FONCTIONS DE HASH SIMPLE
    // ============================================
    
    // Hash simple 32 bits (Fletcher-32)
    uint32_t hash32(const uint8_t* data, uint16_t length);
    
    // Hash 64 bits (pour vérification d'intégrité)
    uint64_t hash64(const uint8_t* data, uint16_t length);
    
    // CRC16 pour l'intégrité des paquets
    uint16_t crc16(const uint8_t* data, uint16_t length);
    
    // ============================================
    // UTILITAIRES
    // ============================================
    
    // Efface sécurisé d'un buffer (évite les résidus en RAM)
    void secureZero(uint8_t* buffer, uint16_t length);
    
    // Compare deux buffers en temps constant (anti-timing attack)
    bool constantTimeCompare(const uint8_t* a, const uint8_t* b, uint16_t length);
    
    // Convertit un buffer en chaîne hexadécimale
    void toHex(const uint8_t* data, uint16_t length, char* hexString);
    
    // Convertit une chaîne hexadécimale en buffer
    bool fromHex(const char* hexString, uint8_t* data, uint16_t* length);
    
    // Retourne la version de la bibliothèque crypto
    const char* getVersion(void);
};

#endif // CRYPTO_H