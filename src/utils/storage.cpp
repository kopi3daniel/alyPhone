/**
 * ---------------------------------------------------------------------------
 * storage.cpp - Implémentation du stockage Flash
 * ---------------------------------------------------------------------------
 */

#include "storage.h"
#include <string.h>

// ============================================
// CONSTRUCTEUR
// ============================================
Storage::Storage() {
    initialized = false;
    dataChanged = false;
    lastSave = 0;
    contactCount = 0;
    messageCount = 0;
    callLogCount = 0;
    
    memset(contacts, 0, sizeof(contacts));
    memset(messages, 0, sizeof(messages));
    memset(callLog, 0, sizeof(callLog));
    memset(&settings, 0, sizeof(settings));
    memset(&identity, 0, sizeof(identity));
}

void Storage::init(void) {
    // Configurer l'identité par défaut
    identity.phoneId = PHONE_ID;
    strncpy(identity.phoneNumber, PHONE_NUMBER, 15);
    strncpy(identity.phoneName, "LoRaPhone", 31);
    identity.serialNumber = HAL_GetUIDw0();
    identity.hardwareVersion = 1;
    identity.softwareVersion = 1;
    
    // Charger toutes les données
    loadAll();
    
    initialized = true;
}

// ============================================
// SAUVEGARDE / CHARGEMENT GLOBAL
// ============================================
void Storage::saveAll(void) {
    if (!initialized) return;
    
    saveContacts();
    saveMessages();
    saveCallLog();
    saveSettings();
    saveIdentity();
    
    dataChanged = false;
    lastSave = HAL_GetTick();
}

void Storage::loadAll(void) {
    if (!loadIdentity()) {
        // Première utilisation : sauvegarder l'identité par défaut
        saveIdentity();
    }
    
    loadContacts();
    loadMessages();
    loadCallLog();
    loadSettings();
}

void Storage::factoryReset(void) {
    // Effacer les pages de données
    erasePage(FLASH_CONTACTS_ADDR);
    erasePage(FLASH_MESSAGES_ADDR);
    erasePage(FLASH_CALLLOG_ADDR);
    erasePage(FLASH_SETTINGS_ADDR);
    
    // Réinitialiser les structures en RAM
    clearContacts();
    clearMessages();
    clearCallLog();
    resetSettings();
    
    dataChanged = true;
}

// ============================================
// OPÉRATIONS FLASH
// ============================================
HAL_StatusTypeDef Storage::erasePage(uint32_t pageAddress) {
    unlockFlash();
    
    FLASH_EraseInitTypeDef eraseInit;
    eraseInit.TypeErase = FLASH_TYPEERASE_PAGES;
    eraseInit.PageAddress = pageAddress;
    eraseInit.NbPages = 1;
    
    uint32_t pageError;
    HAL_StatusTypeDef status = HAL_FLASHEx_Erase(&eraseInit, &pageError);
    
    lockFlash();
    return status;
}

HAL_StatusTypeDef Storage::programWord(uint32_t address, uint32_t data) {
    unlockFlash();
    HAL_StatusTypeDef status = HAL_FLASH_Program(FLASH_TYPEPROGRAM_WORD, address, data);
    lockFlash();
    return status;
}

HAL_StatusTypeDef Storage::programBuffer(uint32_t address, uint8_t* data, uint32_t length) {
    unlockFlash();
    
    HAL_StatusTypeDef status = HAL_OK;
    uint32_t* data32 = (uint32_t*)data;
    uint32_t wordCount = (length + 3) / 4;
    
    for (uint32_t i = 0; i < wordCount && status == HAL_OK; i++) {
        status = HAL_FLASH_Program(FLASH_TYPEPROGRAM_WORD, address + (i * 4), data32[i]);
    }
    
    lockFlash();
    return status;
}

void Storage::unlockFlash(void) {
    HAL_FLASH_Unlock();
}

void Storage::lockFlash(void) {
    HAL_FLASH_Lock();
}

uint32_t Storage::calculateChecksum(uint8_t* data, uint32_t length) {
    uint32_t checksum = 0;
    for (uint32_t i = 0; i < length; i++) {
        checksum += data[i];
    }
    return checksum;
}

bool Storage::verifyMagic(uint32_t address, uint32_t expectedMagic) {
    uint32_t* magicPtr = (uint32_t*)address;
    return (*magicPtr == expectedMagic);
}

void Storage::writeMagic(uint32_t address, uint32_t magic) {
    programWord(address, magic);
}

// ============================================
// CONTACTS
// ============================================
bool Storage::loadContacts(void) {
    if (!verifyMagic(FLASH_CONTACTS_ADDR, MAGIC_CONTACTS)) {
        contactCount = 0;
        return false;
    }
    
    // Lire le nombre de contacts (après le magic)
    uint16_t* countPtr = (uint16_t*)(FLASH_CONTACTS_ADDR + 4);
    contactCount = *countPtr;
    
    if (contactCount > STORAGE_MAX_CONTACTS) {
        contactCount = 0;
        return false;
    }
    
    // Lire les contacts
    StoredContact_t* storedContacts = (StoredContact_t*)(FLASH_CONTACTS_ADDR + 8);
    memcpy(contacts, storedContacts, contactCount * sizeof(StoredContact_t));
    
    return true;
}

bool Storage::saveContacts(void) {
    // Effacer la page
    erasePage(FLASH_CONTACTS_ADDR);
    
    // Écrire le magic number
    writeMagic(FLASH_CONTACTS_ADDR, MAGIC_CONTACTS);
    
    // Écrire le nombre de contacts
    programWord(FLASH_CONTACTS_ADDR + 4, contactCount);
    
    // Écrire les contacts
    programBuffer(FLASH_CONTACTS_ADDR + 8, (uint8_t*)contacts, contactCount * sizeof(StoredContact_t));
    
    return true;
}

uint16_t Storage::getContactCount(void) { return contactCount; }

bool Storage::getContact(uint16_t index, char* name, char* number, bool* favorite) {
    if (index >= contactCount) return false;
    
    strncpy(name, contacts[index].name, 31);
    name[31] = '\0';
    strncpy(number, contacts[index].number, 15);
    number[15] = '\0';
    *favorite = (contacts[index].favorite == 1);
    
    return true;
}

bool Storage::addContact(const char* name, const char* number) {
    if (contactCount >= STORAGE_MAX_CONTACTS || name == NULL || number == NULL) return false;
    
    strncpy(contacts[contactCount].name, name, 31);
    contacts[contactCount].name[31] = '\0';
    strncpy(contacts[contactCount].number, number, 15);
    contacts[contactCount].number[15] = '\0';
    contacts[contactCount].favorite = 0;
    
    contactCount++;
    dataChanged = true;
    return true;
}

bool Storage::updateContact(uint16_t index, const char* name, const char* number) {
    if (index >= contactCount) return false;
    
    if (name) {
        strncpy(contacts[index].name, name, 31);
        contacts[index].name[31] = '\0';
    }
    if (number) {
        strncpy(contacts[index].number, number, 15);
        contacts[index].number[15] = '\0';
    }
    
    dataChanged = true;
    return true;
}

bool Storage::deleteContact(uint16_t index) {
    if (index >= contactCount) return false;
    
    for (uint16_t i = index; i < contactCount - 1; i++) {
        contacts[i] = contacts[i + 1];
    }
    contactCount--;
    dataChanged = true;
    return true;
}

bool Storage::setFavorite(uint16_t index, bool favorite) {
    if (index >= contactCount) return false;
    contacts[index].favorite = favorite ? 1 : 0;
    dataChanged = true;
    return true;
}

void Storage::clearContacts(void) {
    memset(contacts, 0, sizeof(contacts));
    contactCount = 0;
    dataChanged = true;
}

// ============================================
// MESSAGES
// ============================================
bool Storage::loadMessages(void) {
    if (!verifyMagic(FLASH_MESSAGES_ADDR, MAGIC_MESSAGES)) {
        messageCount = 0;
        return false;
    }
    
    uint16_t* countPtr = (uint16_t*)(FLASH_MESSAGES_ADDR + 4);
    messageCount = *countPtr;
    
    if (messageCount > STORAGE_MAX_MESSAGES) {
        messageCount = 0;
        return false;
    }
    
    StoredMessage_t* storedMessages = (StoredMessage_t*)(FLASH_MESSAGES_ADDR + 8);
    memcpy(messages, storedMessages, messageCount * sizeof(StoredMessage_t));
    
    return true;
}

bool Storage::saveMessages(void) {
    erasePage(FLASH_MESSAGES_ADDR);
    writeMagic(FLASH_MESSAGES_ADDR, MAGIC_MESSAGES);
    programWord(FLASH_MESSAGES_ADDR + 4, messageCount);
    programBuffer(FLASH_MESSAGES_ADDR + 8, (uint8_t*)messages, messageCount * sizeof(StoredMessage_t));
    return true;
}

uint16_t Storage::getMessageCount(void) { return messageCount; }

bool Storage::addMessage(const char* text, const char* sender, bool outgoing) {
    if (messageCount >= STORAGE_MAX_MESSAGES) return false;
    
    strncpy(messages[messageCount].text, text, 159);
    messages[messageCount].text[159] = '\0';
    strncpy(messages[messageCount].sender, sender, 15);
    messages[messageCount].sender[15] = '\0';
    messages[messageCount].timestamp = HAL_GetTick();
    messages[messageCount].read = false;
    messages[messageCount].outgoing = outgoing ? 1 : 0;
    
    messageCount++;
    dataChanged = true;
    return true;
}

bool Storage::markMessageRead(uint16_t index) {
    if (index >= messageCount) return false;
    messages[index].read = 1;
    dataChanged = true;
    return true;
}

bool Storage::deleteMessage(uint16_t index) {
    if (index >= messageCount) return false;
    for (uint16_t i = index; i < messageCount - 1; i++) {
        messages[i] = messages[i + 1];
    }
    messageCount--;
    dataChanged = true;
    return true;
}

void Storage::clearMessages(void) {
    memset(messages, 0, sizeof(messages));
    messageCount = 0;
    dataChanged = true;
}

// ============================================
// JOURNAL D'APPELS
// ============================================
bool Storage::loadCallLog(void) {
    if (!verifyMagic(FLASH_CALLLOG_ADDR, MAGIC_CALLLOG)) {
        callLogCount = 0;
        return false;
    }
    
    uint16_t* countPtr = (uint16_t*)(FLASH_CALLLOG_ADDR + 4);
    callLogCount = *countPtr;
    
    if (callLogCount > STORAGE_MAX_CALL_LOG) {
        callLogCount = 0;
        return false;
    }
    
    StoredCallLog_t* storedLog = (StoredCallLog_t*)(FLASH_CALLLOG_ADDR + 8);
    memcpy(callLog, storedLog, callLogCount * sizeof(StoredCallLog_t));
    
    return true;
}

bool Storage::saveCallLog(void) {
    erasePage(FLASH_CALLLOG_ADDR);
    writeMagic(FLASH_CALLLOG_ADDR, MAGIC_CALLLOG);
    programWord(FLASH_CALLLOG_ADDR + 4, callLogCount);
    programBuffer(FLASH_CALLLOG_ADDR + 8, (uint8_t*)callLog, callLogCount * sizeof(StoredCallLog_t));
    return true;
}

uint16_t Storage::getCallLogCount(void) { return callLogCount; }

bool Storage::addCallLogEntry(const char* number, uint32_t duration, uint8_t type) {
    if (callLogCount >= STORAGE_MAX_CALL_LOG) {
        // Décaler pour faire de la place
        for (uint16_t i = 0; i < STORAGE_MAX_CALL_LOG - 1; i++) {
            callLog[i] = callLog[i + 1];
        }
        callLogCount = STORAGE_MAX_CALL_LOG - 1;
    }
    
    strncpy(callLog[callLogCount].number, number, 15);
    callLog[callLogCount].number[15] = '\0';
    callLog[callLogCount].duration = duration;
    callLog[callLogCount].timestamp = HAL_GetTick();
    callLog[callLogCount].type = type;
    
    callLogCount++;
    dataChanged = true;
    return true;
}

void Storage::clearCallLog(void) {
    memset(callLog, 0, sizeof(callLog));
    callLogCount = 0;
    dataChanged = true;
}

// ============================================
// PARAMÈTRES
// ============================================
bool Storage::loadSettings(void) {
    if (!verifyMagic(FLASH_SETTINGS_ADDR, MAGIC_SETTINGS)) {
        resetSettings();
        return false;
    }
    
    StoredSettings_t* storedSettings = (StoredSettings_t*)(FLASH_SETTINGS_ADDR + 4);
    memcpy(&settings, storedSettings, sizeof(StoredSettings_t));
    return true;
}

bool Storage::saveSettings(void) {
    erasePage(FLASH_SETTINGS_ADDR);
    writeMagic(FLASH_SETTINGS_ADDR, MAGIC_SETTINGS);
    programBuffer(FLASH_SETTINGS_ADDR + 4, (uint8_t*)&settings, sizeof(StoredSettings_t));
    return true;
}

StoredSettings_t* Storage::getSettings(void) { return &settings; }

void Storage::setSettings(StoredSettings_t* newSettings) {
    if (newSettings) {
        memcpy(&settings, newSettings, sizeof(StoredSettings_t));
        dataChanged = true;
    }
}

void Storage::resetSettings(void) {
    memset(&settings, 0, sizeof(settings));
    settings.ringVolume = 7;
    settings.ringTone = 0;
    settings.vibrateEnabled = 1;
    settings.silentMode = 0;
    settings.brightness = 200;
    settings.screenTimeout = 30;
    settings.frequencyIndex = 0;
    settings.txPower = 17;
    settings.encryptionEnabled = 0;
    settings.lockEnabled = 0;
    strcpy(settings.pinCode, "0000");
    settings.powerSaving = 1;
    settings.sleepTimeout = 5;
    dataChanged = true;
}

// ============================================
// IDENTITÉ
// ============================================
bool Storage::loadIdentity(void) {
    if (!verifyMagic(FLASH_IDENTITY_ADDR, MAGIC_IDENTITY)) {
        return false;
    }
    
    StoredIdentity_t* storedIdentity = (StoredIdentity_t*)(FLASH_IDENTITY_ADDR + 4);
    memcpy(&identity, storedIdentity, sizeof(StoredIdentity_t));
    return true;
}

bool Storage::saveIdentity(void) {
    erasePage(FLASH_IDENTITY_ADDR);
    writeMagic(FLASH_IDENTITY_ADDR, MAGIC_IDENTITY);
    programBuffer(FLASH_IDENTITY_ADDR + 4, (uint8_t*)&identity, sizeof(StoredIdentity_t));
    return true;
}

StoredIdentity_t* Storage::getIdentity(void) { return &identity; }

// ============================================
// ÉTAT
// ============================================
bool Storage::isDataChanged(void) { return dataChanged; }
uint32_t Storage::getLastSaveTime(void) { return lastSave; }

// ============================================
// FIN DU FICHIER storage.cpp
// ============================================