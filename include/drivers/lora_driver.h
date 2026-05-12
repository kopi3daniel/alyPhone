/**
 * ---------------------------------------------------------------------------
 * lora_driver.h - Driver pour le module LoRa RA-02 (SX1278)
 * ---------------------------------------------------------------------------
 * 
 * Ce fichier déclare la classe LoRaDriver qui gère :
 * - L'initialisation du module SX1278 via SPI
 * - L'envoi de paquets radio
 * - La réception de paquets radio (avec interruption DIO0)
 * - La configuration des paramètres (fréquence, SF, BW, puissance)
 * - Les modes : SLEEP, STANDBY, TX, RX continu, RX cyclique
 * - La mesure RSSI/SNR
 * - La détection de canal occupé (CAD)
 * - Les deux profils : Voix (rapide) et Data (fiable)
 */

#ifndef LORA_DRIVER_H
#define LORA_DRIVER_H

#include "stm32f1xx_hal.h"
#include "config.h"

// ============================================
// MODES DE FONCTIONNEMENT DU MODULE LORA
// ============================================
typedef enum {
    LORA_MODE_SLEEP,        // Module en sommeil (consommation minimale)
    LORA_MODE_STANDBY,      // Module réveillé mais pas d'écoute
    LORA_MODE_TX,           // Transmission en cours
    LORA_MODE_RX_CONTINUOUS,// Réception continue (écoute permanente)
    LORA_MODE_RX_CYCLIC,    // Réception cyclique (écoute par intervalles)
    LORA_MODE_CAD           // Channel Activity Detection
} LoRaMode_t;

// ============================================
// PROFILS DE CONFIGURATION LORA
// ============================================
typedef enum {
    LORA_PROFILE_VOICE,     // Mode voix : SF7, BW250kHz (rapide, ~30ms latence)
    LORA_PROFILE_DATA       // Mode données : SF9, BW125kHz (fiable, longue portée)
} LoRaProfile_t;

// ============================================
// STRUCTURE POUR UN PAQUET LORA
// ============================================
typedef struct {
    uint8_t  syncByte;          // Octet de synchronisation (0xAA)
    uint8_t  packetType;        // Type de paquet (CALL_REQUEST, SMS_TEXT, etc.)
    uint16_t senderId;          // ID de l'émetteur (mon téléphone)
    uint16_t targetId;          // ID du destinataire (0xFFFF = broadcast)
    uint16_t sequenceNum;       // Numéro de séquence (pour ordre et détection perte)
    uint8_t  payloadSize;       // Taille des données utiles (max 250 octets)
    uint8_t  payload[PKT_MAX_PAYLOAD]; // Données utiles
} LoRaPacket_t;

// ============================================
// STATISTIQUES DE TRANSMISSION
// ============================================
typedef struct {
    uint32_t packetsSent;       // Nombre de paquets envoyés
    uint32_t packetsReceived;   // Nombre de paquets reçus
    uint32_t packetsLost;       // Paquets perdus (détectés par trou dans séquence)
    uint32_t crcErrors;         // Erreurs CRC
    int16_t  lastRSSI;         // Dernière valeur RSSI (dBm)
    int8_t   lastSNR;          // Dernier rapport signal/bruit (dB)
    uint32_t totalBytesSent;   // Total octets émis
    uint32_t totalBytesReceived;// Total octets reçus
} LoRaStats_t;

// ============================================
// CLASSE PRINCIPALE : LORADRIVER
// ============================================
class LoRaDriver {
    
private:
    // ============================================
    // HANDLES STM32
    // ============================================
    SPI_HandleTypeDef* hspi;    // Handle SPI pour communication avec SX1278
    
    // ============================================
    // ÉTAT DU MODULE
    // ============================================
    LoRaMode_t currentMode;         // Mode actuel
    LoRaProfile_t currentProfile;   // Profil actif (voix ou data)
    bool packetAvailable;           // Un paquet est disponible en réception
    bool transmitting;              // Transmission en cours
    
    // ============================================
    // PARAMÈTRES DE CONFIGURATION
    // ============================================
    float frequency;            // Fréquence actuelle (868.0, 915.0, 433.0)
    float bandwidth;            // Bande passante (125, 250, 500 kHz)
    uint8_t spreadingFactor;    // Facteur d'étalement (6-12)
    uint8_t codingRate;         // Taux de codage (5-8 → 4/5 à 4/8)
    int8_t txPower;            // Puissance d'émission (2-20 dBm)
    uint16_t preambleLength;    // Longueur du préambule (symboles)
    bool crcEnabled;           // CRC activé ?
    
    // ============================================
    // BUFFERS DE RÉCEPTION
    // ============================================
    uint8_t rxBuffer[256];      // Buffer pour la réception
    uint8_t rxBufferIndex;      // Index dans le buffer
    uint16_t expectedSeqNum;    // Numéro de séquence attendu
    
    // ============================================
    // STATISTIQUES
    // ============================================
    LoRaStats_t stats;
    
    // ============================================
    // MODE CYCLIQUE (économie d'énergie)
    // ============================================
    uint32_t cyclicOnTime;      // Temps d'écoute (ms)
    uint32_t cyclicOffTime;     // Temps de sommeil (ms)
    uint32_t lastCyclicWake;    // Dernier réveil cyclique
    
    // ============================================
    // MÉTHODES PRIVÉES - COMMUNICATION SPI
    // ============================================
    
    // Lit un registre du SX1278
    // addr : adresse du registre (0x00-0x42)
    uint8_t readRegister(uint8_t addr);
    
    // Écrit dans un registre du SX1278
    void writeRegister(uint8_t addr, uint8_t value);
    
    // Lit plusieurs registres consécutifs (burst read)
    void readBurst(uint8_t addr, uint8_t* buffer, uint8_t length);
    
    // Écrit plusieurs registres consécutifs (burst write)
    void writeBurst(uint8_t addr, uint8_t* buffer, uint8_t length);
    
    // ============================================
    // MÉTHODES PRIVÉES - CONFIGURATION
    // ============================================
    
    // Configure les broches GPIO (NSS, RESET, DIO0)
    void initGPIO(void);
    
    // Réinitialise le module (hardware reset)
    void resetModule(void);
    
    // Configure le mode de fonctionnement
    void setMode(LoRaMode_t mode);
    
    // Configure la fréquence
    void setFrequency(float freq);
    
    // Configure les paramètres LoRa (SF, BW, CR)
    void setLoRaParameters(void);
    
    // Configure la puissance d'émission
    void setTxPower(int8_t power);
    
    // Vérifie si un paquet est en cours de réception
    bool isRxInProgress(void);
    
    // Vide le buffer FIFO de réception
    void clearRxFIFO(void);
    
public:
    // ============================================
    // CONSTRUCTEUR ET INITIALISATION
    // ============================================
    LoRaDriver();
    
    // Initialise le module LoRa
    void init(SPI_HandleTypeDef* spiHandle);
    
    // ============================================
    // CONFIGURATION DES PROFILS
    // ============================================
    
    // Configure le module pour le mode Voix ou Data
    void setProfile(LoRaProfile_t profile);
    
    // Retourne le profil actuel
    LoRaProfile_t getProfile(void);
    
    // ============================================
    // ENVOI DE PAQUETS
    // ============================================
    
    // Envoie un paquet structuré
    bool sendPacket(LoRaPacket_t* packet);
    
    // Envoie des données brutes (utilisé en interne par sendPacket)
    bool sendRaw(uint8_t* data, uint16_t length);
    
    // Envoie un paquet en broadcast (à tous)
    bool sendBroadcast(uint8_t* data, uint16_t length);
    
    // Vérifie si une transmission est en cours
    bool isTransmitting(void);
    
    // ============================================
    // RÉCEPTION DE PAQUETS
    // ============================================
    
    // Passe en mode réception continue
    void startReceive(void);
    
    // Passe en mode réception cyclique (économie d'énergie)
    // onTime  : durée d'écoute en ms
    // offTime : durée de sommeil en ms
    void startCyclicReceive(uint32_t onTime, uint32_t offTime);
    
    // Vérifie si un paquet est disponible
    bool isPacketAvailable(void);
    
    // Lit le paquet reçu (remplit la structure)
    bool receivePacket(LoRaPacket_t* packet);
    
    // Lit des données brutes reçues
    uint16_t receiveRaw(uint8_t* buffer, uint16_t maxLen);
    
    // ============================================
    // GESTION DE L'INTERRUPTION DIO0
    // ============================================
    
    // À appeler dans le handler d'interruption EXTI0
    void handleInterrupt(void);
    
    // ============================================
    // MESURES RADIO
    // ============================================
    
    // Mesure le RSSI (Received Signal Strength Indicator)
    int16_t getRSSI(void);
    
    // Mesure le SNR (Signal-to-Noise Ratio)
    int8_t getSNR(void);
    
    // Détecte si le canal est occupé (CAD)
    bool isChannelBusy(void);
    
    // ============================================
    // CONTRÔLE DU MODULE
    // ============================================
    
    // Met le module en sommeil
    void sleep(void);
    
    // Réveille le module
    void wakeup(void);
    
    // Éteint complètement le module
    void powerDown(void);
    
    // Retourne le mode actuel
    LoRaMode_t getMode(void);
    
    // ============================================
    // STATISTIQUES
    // ============================================
    
    // Retourne les statistiques
    LoRaStats_t getStats(void);
    
    // Réinitialise les statistiques
    void resetStats(void);
    
    // ============================================
    // DIAGNOSTIC
    // ============================================
    
    // Vérifie si le module répond (test de communication SPI)
    bool isAlive(void);
    
    // Retourne la version du silicium
    uint8_t getVersion(void);
    
    // Test de boucle locale (loopback sans antenne)
    bool selfTest(void);
};

#endif // LORA_DRIVER_H