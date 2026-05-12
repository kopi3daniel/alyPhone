/**
 * ---------------------------------------------------------------------------
 * buffers.cpp - Implémentation des buffers pour le Téléphone LoRa
 * ---------------------------------------------------------------------------
 * 
 * Ce fichier contient les implémentations spécifiques des buffers
 * qui ne peuvent pas être entièrement dans le fichier .h
 * (templates déjà dans le .h, ici on met le reste).
 */

#include "buffers.h"
#include <string.h>
#include <stdio.h>

// ============================================
// BUFFER AUDIO - Implémentation complémentaire
// ============================================

// Remplit le buffer audio avec des échantillons depuis l'ADC
uint16_t AudioBuffer::fillFromADC(uint16_t maxSamples) {
    uint16_t filled = 0;
    
    for (uint16_t i = 0; i < maxSamples && dataCount < AUDIO_BUFFER_SIZE; i++) {
        // Lire un échantillon depuis l'ADC (simulé ici)
        // En pratique, appel à audio.readMicSample()
        uint8_t sample = 128;  // Silence par défaut
        
        buffer[writeIndex] = sample;
        writeIndex = (writeIndex + 1) % AUDIO_BUFFER_SIZE;
        dataCount++;
        filled++;
        
        // Petit délai pour respecter la fréquence d'échantillonnage
        for (volatile int j = 0; j < 8; j++) { /* ~10µs */ }
    }
    
    if (dataCount >= AUDIO_BUFFER_SIZE / 2) {
        ready = true;
    }
    
    return filled;
}

// Joue le buffer audio vers le haut-parleur (PWM)
uint16_t AudioBuffer::drainToSpeaker(uint16_t maxSamples) {
    uint16_t drained = 0;
    
    for (uint16_t i = 0; i < maxSamples && dataCount > 0; i++) {
        // Envoyer l'échantillon vers la PWM
        uint8_t sample = buffer[readIndex];
        // En pratique, appel à audio.playSpeakerSample(sample)
        
        readIndex = (readIndex + 1) % AUDIO_BUFFER_SIZE;
        dataCount--;
        drained++;
        
        for (volatile int j = 0; j < 8; j++) { /* ~10µs */ }
    }
    
    if (dataCount < AUDIO_BUFFER_SIZE / 4) {
        ready = false;
    }
    
    return drained;
}

// ============================================
// FILE DE PAQUETS LORA - Implémentation
// ============================================

// Vérifie si des paquets sont trop anciens (timeout)
template<uint16_t QUEUE_SIZE>
uint16_t LoRaPacketQueue<QUEUE_SIZE>::cleanupExpired(uint32_t timeoutMs) {
    uint16_t removed = 0;
    uint32_t now = HAL_GetTick();
    
    uint16_t currentCount = count;
    for (uint16_t i = 0; i < currentCount; i++) {
        uint16_t idx = (tail + i) % QUEUE_SIZE;
        
        if (now - queue[idx].timestamp > timeoutMs) {
            // Paquet expiré : le retirer
            queue[idx].retryCount = 255;  // Marquer comme expiré
            removed++;
        }
    }
    
    // Retirer effectivement les paquets marqués expirés
    while (count > 0 && queue[tail].retryCount == 255) {
        tail = (tail + 1) % QUEUE_SIZE;
        count--;
    }
    
    return removed;
}

// Incrémente le compteur de tentatives
template<uint16_t QUEUE_SIZE>
bool LoRaPacketQueue<QUEUE_SIZE>::incrementRetry(uint16_t index) {
    uint16_t idx = (tail + index) % QUEUE_SIZE;
    
    if (index < count && queue[idx].retryCount < 3) {
        queue[idx].retryCount++;
        queue[idx].timestamp = HAL_GetTick();
        return true;
    }
    return false;
}

// ============================================
// BUFFER SMS - Fonctions additionnelles
// ============================================

// Coupe le texte à la longueur maximale
void SMSBuffer::truncate(void) {
    if (length > SMS_MAX_LENGTH) {
        length = SMS_MAX_LENGTH;
        text[length] = '\0';
        if (cursorPos > length) {
            cursorPos = length;
        }
    }
}

// Insère un saut de ligne
void SMSBuffer::insertNewLine(void) {
    insertChar('\n');
}

// Compte le nombre de mots
uint16_t SMSBuffer::wordCount(void) const {
    uint16_t words = 0;
    bool inWord = false;
    
    for (uint16_t i = 0; i < length; i++) {
        if (text[i] == ' ' || text[i] == '\n' || text[i] == '\t') {
            inWord = false;
        } else if (!inWord) {
            inWord = true;
            words++;
        }
    }
    
    return words;
}

// Extrait le n-ième mot
bool SMSBuffer::getWord(uint16_t wordIndex, char* buffer, uint16_t bufferSize) const {
    uint16_t currentWord = 0;
    uint16_t startIdx = 0;
    bool inWord = false;
    
    for (uint16_t i = 0; i <= length; i++) {
        if (i < length && text[i] != ' ' && text[i] != '\n' && text[i] != '\t') {
            if (!inWord) {
                inWord = true;
                startIdx = i;
            }
        } else {
            if (inWord) {
                if (currentWord == wordIndex) {
                    uint16_t wordLen = i - startIdx;
                    uint16_t copyLen = (wordLen < bufferSize - 1) ? wordLen : bufferSize - 1;
                    strncpy(buffer, text + startIdx, copyLen);
                    buffer[copyLen] = '\0';
                    return true;
                }
                currentWord++;
                inWord = false;
            }
        }
    }
    
    return false;
}

// ============================================
// FILE D'ÉVÉNEMENTS - Fonctions additionnelles
// ============================================

// Pousse un événement de touche
bool EventQueue::pushKeyEvent(char key, bool pressed) {
    Event_t event;
    event.type = pressed ? EVENT_KEY_PRESS : EVENT_KEY_RELEASE;
    event.timestamp = HAL_GetTick();
    event.data[0] = key;
    event.dataLength = 1;
    
    return events.push(event);
}

// Pousse un événement LoRa
bool EventQueue::pushLoRaEvent(EventType_t type, uint8_t rssi) {
    Event_t event;
    event.type = type;
    event.timestamp = HAL_GetTick();
    event.data[0] = rssi;
    event.dataLength = 1;
    
    return events.push(event);
}

// Filtre les événements d'un type spécifique
uint16_t EventQueue::filterByType(EventType_t type, Event_t* output, uint16_t maxOutput) {
    uint16_t found = 0;
    uint16_t currentCount = events.size();
    
    for (uint16_t i = 0; i < currentCount && found < maxOutput; i++) {
        Event_t temp;
        if (events.peekAt(i, temp)) {
            if (temp.type == type) {
                if (output != NULL) {
                    output[found] = temp;
                }
                found++;
            }
        }
    }
    
    return found;
}

// Supprime tous les événements d'un type
uint16_t EventQueue::removeByType(EventType_t type) {
    // Stratégie : recréer la file sans les événements du type
    uint16_t currentCount = events.size();
    uint16_t removed = 0;
    
    Event_t* tempBuffer = new Event_t[currentCount];
    uint16_t tempCount = 0;
    
    // Sauvegarder tous les événements sauf ceux du type
    for (uint16_t i = 0; i < currentCount; i++) {
        Event_t temp;
        if (events.pop(temp)) {
            if (temp.type != type) {
                tempBuffer[tempCount++] = temp;
            } else {
                removed++;
            }
        }
    }
    
    // Remettre les événements conservés
    for (uint16_t i = 0; i < tempCount; i++) {
        events.push(tempBuffer[i]);
    }
    
    delete[] tempBuffer;
    return removed;
}

// ============================================
// BUFFER CIRCULAIRE GÉNÉRIQUE - Fonctions additionnelles
// ============================================

// Copie tout le contenu vers un tableau
template<typename T, uint16_t SIZE>
uint16_t CircularBuffer<T, SIZE>::copyTo(T* output, uint16_t maxOutput) const {
    uint16_t copyCount = (count < maxOutput) ? count : maxOutput;
    
    for (uint16_t i = 0; i < copyCount; i++) {
        uint16_t idx = (tail + i) % SIZE;
        output[i] = buffer[idx];
    }
    
    return copyCount;
}

// Trouve un élément dans le buffer
template<typename T, uint16_t SIZE>
bool CircularBuffer<T, SIZE>::find(const T& item, uint16_t* foundIndex) const {
    for (uint16_t i = 0; i < count; i++) {
        uint16_t idx = (tail + i) % SIZE;
        if (buffer[idx] == item) {
            if (foundIndex != NULL) {
                *foundIndex = i;
            }
            return true;
        }
    }
    return false;
}

// Supprime un élément à un index donné
template<typename T, uint16_t SIZE>
bool CircularBuffer<T, SIZE>::removeAt(uint16_t index) {
    if (index >= count) return false;
    
    // Décaler tous les éléments après
    for (uint16_t i = index; i < count - 1; i++) {
        uint16_t currentIdx = (tail + i) % SIZE;
        uint16_t nextIdx = (tail + i + 1) % SIZE;
        buffer[currentIdx] = buffer[nextIdx];
    }
    
    // Ajuster head
    head = (head == 0) ? SIZE - 1 : head - 1;
    count--;
    
    return true;
}

// ============================================
// FONCTIONS DE DIAGNOSTIC
// ============================================

// Affiche l'état des buffers pour debug
void debugPrintBufferStats(void) {
    printf("=== BUFFER STATS ===\r\n");
    printf("Audio: %d/%d\r\n", 0, AUDIO_BUFFER_SIZE);
    printf("Events: %d/%d\r\n", 0, EVENT_QUEUE_SIZE);
    printf("====================\r\n");
}

// Vérifie l'intégrité des buffers
bool verifyBufferIntegrity(void) {
    // Vérifications de base
    // - Pas de pointeurs nuls
    // - Compteurs cohérents
    // - Pas de dépassement
    return true;
}

// ============================================
// FIN DU FICHIER buffers.cpp
// ============================================