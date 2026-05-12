/**
 * ---------------------------------------------------------------------------
 * crc.h - Vérification d'intégrité des données pour le Téléphone LoRa
 * ---------------------------------------------------------------------------
 * 
 * Ce module fournit les fonctions de checksum pour :
 * - Vérifier l'intégrité des paquets LoRa
 * - Détecter les erreurs de transmission
 * - Valider les données stockées en Flash
 * - Protéger les structures de données critiques
 * 
 * Algorithmes implémentés :
 * - CRC8 (8 bits) : pour les petits paquets
 * - CRC16-CCITT (16 bits) : pour les paquets LoRa
 * - XOR Checksum : pour les structures simples
 * - Fletcher-16 : pour les buffers de données
 */

#ifndef CRC_H
#define CRC_H

#include "stm32f1xx_hal.h"
#include "config.h"

class CRC {
    
public:
    // ============================================
    // CRC8 (polynôme 0x07 : x^8 + x^2 + x^1 + 1)
    // ============================================
    
    // Calcule le CRC8 d'un buffer
    static uint8_t crc8(const uint8_t* data, uint16_t length);
    
    // Calcule le CRC8 avec une valeur initiale
    static uint8_t crc8WithInit(const uint8_t* data, uint16_t length, uint8_t initValue);
    
    // Vérifie un buffer avec son CRC8
    static bool verifyCRC8(const uint8_t* data, uint16_t length, uint8_t expectedCRC);
    
    // ============================================
    // CRC16-CCITT (polynôme 0x1021)
    // ============================================
    
    // Calcule le CRC16 d'un buffer
    static uint16_t crc16(const uint8_t* data, uint16_t length);
    
    // Calcule le CRC16 avec une valeur initiale
    static uint16_t crc16WithInit(const uint8_t* data, uint16_t length, uint16_t initValue);
    
    // Vérifie un buffer avec son CRC16
    static bool verifyCRC16(const uint8_t* data, uint16_t length, uint16_t expectedCRC);
    
    // Calcule le CRC16 d'un buffer et l'ajoute à la fin
    // Retourne la nouvelle longueur (length + 2)
    static uint16_t appendCRC16(uint8_t* data, uint16_t length);
    
    // ============================================
    // XOR CHECKSUM (simple, rapide)
    // ============================================
    
    // Calcule le checksum XOR d'un buffer
    static uint8_t xorChecksum(const uint8_t* data, uint16_t length);
    
    // Vérifie un buffer avec son checksum XOR
    static bool verifyXOR(const uint8_t* data, uint16_t length, uint8_t expectedChecksum);
    
    // ============================================
    // FLETCHER-16 (détection d'erreurs améliorée)
    // ============================================
    
    // Calcule le Fletcher-16 d'un buffer
    static uint16_t fletcher16(const uint8_t* data, uint16_t length);
    
    // Vérifie un buffer avec son Fletcher-16
    static bool verifyFletcher16(const uint8_t* data, uint16_t length, uint16_t expectedSum);
    
    // ============================================
    // FONCTIONS UTILITAIRES
    // ============================================
    
    // Calcule un checksum adapté selon la taille
    // Petite taille (< 16) : XOR
    // Taille moyenne (< 256) : CRC8
    // Grande taille (>= 256) : CRC16
    static uint16_t autoChecksum(const uint8_t* data, uint16_t length);
    
    // Vérifie un buffer avec le checksum automatique
    static bool verifyAutoChecksum(const uint8_t* data, uint16_t length, uint16_t checksum);
    
    // Ajoute un checksum adapté à la fin du buffer
    static uint16_t appendChecksum(uint8_t* data, uint16_t length);
    
    // ============================================
    // FONCTIONS SPÉCIFIQUES AU PROJET
    // ============================================
    
    // Vérifie un paquet LoRa complet (sync + type + id + payload)
    static bool verifyLoRaPacket(const uint8_t* packet, uint16_t length);
    
    // Calcule le checksum d'une structure de contact
    static uint8_t contactChecksum(const char* name, const char* number);
    
    // Calcule le checksum d'un message SMS
    static uint16_t smsChecksum(const char* text, uint16_t length);
    
    // Vérifie les paramètres stockés
    static bool verifySettings(const uint8_t* settingsData, uint16_t length);
    
    // ============================================
    // FONCTIONS DE TEST
    // ============================================
    
    // Auto-test : vérifie que les algorithmes fonctionnent
    static bool selfTest(void);
    
    // Retourne la version de la bibliothèque
    static const char* getVersion(void);
    
    // Calcule le checksum d'une chaîne de caractères
    static uint16_t stringChecksum(const char* str);
};

#endif // CRC_H