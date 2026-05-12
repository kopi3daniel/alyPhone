/**
 * ---------------------------------------------------------------------------
 * storage.h - Gestion du stockage persistant pour le Téléphone LoRa
 * ---------------------------------------------------------------------------
 * 
 * Ce module gère la sauvegarde et le chargement des données
 * dans la mémoire Flash du STM32F103C8T6 (64KB).
 * 
 * Données stockées :
 * - Contacts (max 100) : nom(32) + numéro(16) + favori(bool)
 * - Messages SMS (max 100) : texte(160) + expéditeur(16) + timestamp
 * - Journal d'appels (max 50) : numéro(16) + durée(4) + type(1)
 * - Paramètres : volume, luminosité, fréquence, etc.
 * - Identité du téléphone : ID, numéro
 * 
 * Organisation de la Flash :
 * - Secteurs 0-120 : Programme (60KB)
 * - Secteur 121-126 : Données (3KB)
 * - Secteur 127 : Paramètres (512B)
 * 
 * Le STM32F103C8T6 a 64KB de Flash organisée en 128 pages de 1KB.
 * On utilise les 4 dernières pages pour le stockage.
 */

#ifndef STORAGE_H
#define STORAGE_H

#include "stm32f1xx_hal.h"
#include "config.h"

// ============================================
// ADRESSES FLASH (dernières pages)
// ============================================
#define FLASH_PAGE_SIZE         1024    // 1KB par page
#define FLASH_STORAGE_START     0x0800F000  // Page 120 (60KB)
#define FLASH_CONTACTS_ADDR     0x0800F000  // Page 120-121
#define FLASH_MESSAGES_ADDR     0x0800F800  // Page 122-123
#define FLASH_CALLLOG_ADDR      0x0800FC00  // Page 124-125
#define FLASH_SETTINGS_ADDR     0x0800FE00  // Page 126
#define FLASH_IDENTITY_ADDR     0x0800FF00  // Page 127 (256 octets)

// ============================================
// TAILLES MAXIMALES
// ============================================
#define STORAGE_MAX_CONTACTS    100
#define STORAGE_MAX_MESSAGES    100
#define STORAGE_MAX_CALL_LOG    50
#define STORAGE_SETTINGS_SIZE   128

// ============================================
// STRUCTURES DE DONNÉES STOCKÉES
// ============================================

// Contact (52 octets)
typedef struct {
    char name[32];              // Nom du contact
    char number[16];            // Numéro de téléphone
    uint8_t favorite;           // 0 = non, 1 = favori
    uint8_t reserved[3];        // Alignement 32 bits
} StoredContact_t;

// Message SMS (184 octets)
typedef struct {
    char text[160];             // Texte du message
    char sender[16];            // Expéditeur
    uint32_t timestamp;         // Horodatage
    uint8_t read;               // 0 = non lu, 1 = lu
    uint8_t outgoing;           // 0 = reçu, 1 = envoyé
    uint8_t reserved[2];        // Alignement
} StoredMessage_t;

// Entrée du journal d'appels (24 octets)
typedef struct {
    char number[16];            // Numéro
    uint32_t duration;          // Durée en secondes
    uint32_t timestamp;         // Horodatage
    uint8_t type;               // 0=entrant, 1=sortant, 2=manqué
    uint8_t reserved[3];        // Alignement
} StoredCallLog_t;

// Paramètres (128 octets)
typedef struct {
    uint8_t ringVolume;         // Volume sonnerie (0-10)
    uint8_t ringTone;           // Sonnerie (0-9)
    uint8_t vibrateEnabled;     // Vibreur
    uint8_t silentMode;         // Mode silencieux
    uint8_t brightness;         // Luminosité écran
    uint8_t screenTimeout;      // Timeout écran (secondes)
    uint8_t frequencyIndex;     // 0=868, 1=915, 2=433
    uint8_t txPower;            // Puissance TX (dBm)
    uint8_t encryptionEnabled;  // Chiffrement
    uint8_t lockEnabled;        // Verrouillage PIN
    char pinCode[5];           // Code PIN
    uint8_t powerSaving;        // Mode économie
    uint8_t sleepTimeout;       // Délai veille (minutes)
    uint8_t reserved[113];      // Réservé pour extensions
} StoredSettings_t;

// Identité du téléphone (64 octets)
typedef struct {
    uint16_t phoneId;           // ID unique
    char phoneNumber[16];       // Numéro de téléphone
    char phoneName[32];         // Nom du téléphone
    uint32_t serialNumber;      // Numéro de série
    uint8_t hardwareVersion;    // Version matérielle
    uint8_t softwareVersion;    // Version logicielle
    uint8_t reserved[8];        // Réservé
} StoredIdentity_t;

// ============================================
// MAGIC NUMBERS (pour vérifier l'intégrité)
// ============================================
#define MAGIC_CONTACTS      0xCAFE0001
#define MAGIC_MESSAGES      0xCAFE0002
#define MAGIC_CALLLOG       0xCAFE0003
#define MAGIC_SETTINGS      0xCAFE0004
#define MAGIC_IDENTITY      0xCAFE0005

// ============================================
// CLASSE STORAGE
// ============================================
class Storage {
    
private:
    // ============================================
    // ÉTAT
    // ============================================
    bool initialized;           // Initialisé ?
    bool dataChanged;           // Données modifiées ?
    uint32_t lastSave;          // Dernière sauvegarde
    
    // ============================================
    // BUFFERS EN RAM
    // ============================================
    StoredContact_t contacts[STORAGE_MAX_CONTACTS];
    uint16_t contactCount;
    
    StoredMessage_t messages[STORAGE_MAX_MESSAGES];
    uint16_t messageCount;
    
    StoredCallLog_t callLog[STORAGE_MAX_CALL_LOG];
    uint16_t callLogCount;
    
    StoredSettings_t settings;
    StoredIdentity_t identity;
    
    // ============================================
    // MÉTHODES PRIVÉES
    // ============================================
    
    // Efface une page Flash
    HAL_StatusTypeDef erasePage(uint32_t pageAddress);
    
    // Programme un mot 32 bits en Flash
    HAL_StatusTypeDef programWord(uint32_t address, uint32_t data);
    
    // Programme un buffer en Flash
    HAL_StatusTypeDef programBuffer(uint32_t address, uint8_t* data, uint32_t length);
    
    // Déverrouille la Flash
    void unlockFlash(void);
    
    // Verrouille la Flash
    void lockFlash(void);
    
    // Calcule un checksum simple
    uint32_t calculateChecksum(uint8_t* data, uint32_t length);
    
    // Vérifie le magic number
    bool verifyMagic(uint32_t address, uint32_t expectedMagic);
    
    // Écrit le magic number
    void writeMagic(uint32_t address, uint32_t magic);
    
public:
    // ============================================
    // CONSTRUCTEUR
    // ============================================
    Storage();
    
    // ============================================
    // INITIALISATION
    // ============================================
    void init(void);
    
    // ============================================
    // SAUVEGARDE / CHARGEMENT GLOBAL
    // ============================================
    
    // Sauvegarde toutes les données modifiées
    void saveAll(void);
    
    // Charge toutes les données
    void loadAll(void);
    
    // Efface toutes les données (reset usine)
    void factoryReset(void);
    
    // ============================================
    // CONTACTS
    // ============================================
    bool loadContacts(void);
    bool saveContacts(void);
    uint16_t getContactCount(void);
    bool getContact(uint16_t index, char* name, char* number, bool* favorite);
    bool addContact(const char* name, const char* number);
    bool updateContact(uint16_t index, const char* name, const char* number);
    bool deleteContact(uint16_t index);
    bool setFavorite(uint16_t index, bool favorite);
    void clearContacts(void);
    
    // ============================================
    // MESSAGES
    // ============================================
    bool loadMessages(void);
    bool saveMessages(void);
    uint16_t getMessageCount(void);
    bool getMessage(uint16_t index, char* text, char* sender, uint32_t* timestamp, bool* read);
    bool addMessage(const char* text, const char* sender, bool outgoing);
    bool markMessageRead(uint16_t index);
    bool deleteMessage(uint16_t index);
    void clearMessages(void);
    
    // ============================================
    // JOURNAL D'APPELS
    // ============================================
    bool loadCallLog(void);
    bool saveCallLog(void);
    uint16_t getCallLogCount(void);
    bool getCallLogEntry(uint16_t index, char* number, uint32_t* duration, uint32_t* timestamp, uint8_t* type);
    bool addCallLogEntry(const char* number, uint32_t duration, uint8_t type);
    void clearCallLog(void);
    
    // ============================================
    // PARAMÈTRES
    // ============================================
    bool loadSettings(void);
    bool saveSettings(void);
    StoredSettings_t* getSettings(void);
    void setSettings(StoredSettings_t* newSettings);
    void resetSettings(void);
    
    // ============================================
    // IDENTITÉ
    // ============================================
    bool loadIdentity(void);
    bool saveIdentity(void);
    StoredIdentity_t* getIdentity(void);
    
    // ============================================
    // ÉTAT
    // ============================================
    bool isDataChanged(void);
    uint32_t getLastSaveTime(void);
};

#endif // STORAGE_H