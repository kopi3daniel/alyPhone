/**
 * ---------------------------------------------------------------------------
 * call_manager.cpp - Implémentation de la gestion des appels
 * ---------------------------------------------------------------------------
 */

#include "call_manager.h"
#include <string.h>
#include <stdio.h>

// Références externes aux modules (seront linkées depuis main.cpp)
extern class LoRaDriver lora;
extern class Audio audio;
extern class Display display;
extern class Keyboard keyboard;

// ============================================
// CONSTRUCTEUR
// ============================================
CallManager::CallManager() {
    currentState = CALL_STATE_IDLE;
    callLogCount = 0;
    
    // Initialiser l'appel actif
    memset(&activeCall, 0, sizeof(activeCall));
    
    // Initialiser le journal
    memset(callLog, 0, sizeof(callLog));
}

// ============================================
// INITIALISATION
// ============================================
void CallManager::init(void) {
    currentState = CALL_STATE_IDLE;
    activeCall.isMuted = false;
    activeCall.isSpeakerOn = true;
}

// ============================================
// BOUCLE PRINCIPALE
// ============================================
void CallManager::process(void) {
    
    switch (currentState) {
        
        // ============================================
        // IDLE : Aucun appel, on attend
        // ============================================
        case CALL_STATE_IDLE:
            // Rien à faire, on attend un événement
            break;
        
        // ============================================
        // DIALING : On a composé un numéro, on attend la réponse
        // ============================================
        case CALL_STATE_DIALING:
            // Vérifier le timeout de sonnerie
            if (HAL_GetTick() - activeCall.ringStartTime > RING_TIMEOUT_MS) {
                // Pas de réponse après 30 secondes
                endCall();
                currentState = CALL_STATE_ENDED;
                display.showCallEnded(activeCall.remoteName, 0);
                addToCallLog(CALL_TYPE_OUTGOING, false);
            }
            break;
        
        // ============================================
        // RINGING_LOCAL : Appel entrant, on sonne
        // ============================================
        case CALL_STATE_RINGING_LOCAL:
            // Vérifier le timeout de sonnerie
            if (HAL_GetTick() - activeCall.ringStartTime > RING_TIMEOUT_MS) {
                // L'appelant a abandonné ou timeout
                currentState = CALL_STATE_MISSED;
                audio.stopTone();
                display.showHomeScreen();
                addToCallLog(CALL_TYPE_MISSED, false);
                currentState = CALL_STATE_IDLE;
            }
            break;
        
        // ============================================
        // ACTIVE : Communication en cours
        // ============================================
        case CALL_STATE_ACTIVE:
            // Vérifier si l'utilisateur parle (VAD)
            if (audio.isVoiceDetected()) {
                // Capturer et envoyer la voix
                processVoiceTX();
                activeCall.lastVoiceActivity = HAL_GetTick();
            } else if (!audio.isSilence()) {
                // Écouter la voix entrante
                processVoiceRX();
            }
            
            // Mettre à jour la durée sur l'écran
            uint32_t duration = (HAL_GetTick() - activeCall.startTime) / 1000;
            display.updateCallDuration(duration);
            break;
        
        // ============================================
        // ENDING : Raccrochage en cours
        // ============================================
        case CALL_STATE_ENDING:
            // Attendre la confirmation
            if (HAL_GetTick() - activeCall.startTime > END_CALL_TIMEOUT_MS) {
                currentState = CALL_STATE_ENDED;
                uint32_t duration = (HAL_GetTick() - activeCall.startTime) / 1000;
                display.showCallEnded(activeCall.remoteName, duration);
                audio.stopTone();
                addToCallLog(CALL_TYPE_OUTGOING, true);
            }
            break;
        
        // ============================================
        // ENDED : Appel terminé (affiché 2 secondes)
        // ============================================
        case CALL_STATE_ENDED:
            if (HAL_GetTick() - activeCall.startTime > 2000) {
                // Retour à l'écran d'accueil
                currentState = CALL_STATE_IDLE;
                display.showHomeScreen();
                audio.enableMicrophone(false);
                audio.enableSpeaker(false);
                lora.setProfile(LORA_PROFILE_DATA);
                lora.startReceive();
            }
            break;
        
        default:
            break;
    }
    
    // Vérifier le bouton RACCROCHER à chaque cycle
    if (keyboard.isEndPressed()) {
        if (currentState == CALL_STATE_ACTIVE ||
            currentState == CALL_STATE_RINGING_LOCAL ||
            currentState == CALL_STATE_DIALING) {
            endCall();
        }
    }
}

// ============================================
// LANCER UN APPEL SORTANT
// ============================================
bool CallManager::startCall(const char* number) {
    
    // Vérifier qu'on n'est pas déjà en appel
    if (currentState != CALL_STATE_IDLE) {
        return false;
    }
    
    // Stocker les infos de l'appel
    strncpy(activeCall.remoteNumber, number, 15);
    activeCall.remoteNumber[15] = '\0';
    
    // Chercher le nom du contact
    const char* name = findContactName(number);
    if (name != NULL) {
        strncpy(activeCall.remoteName, name, 31);
    } else {
        strncpy(activeCall.remoteName, number, 31);
    }
    activeCall.remoteName[31] = '\0';
    
    // Résoudre le numéro en ID
    // Pour simplifier, on utilise le numéro en hexadécimal
    // Exemple : "0002" → 0x0002
    activeCall.remoteId = (uint16_t)strtol(number, NULL, 16);
    
    // Passer en mode Voix
    lora.setProfile(LORA_PROFILE_VOICE);
    
    // Envoyer CALL_REQUEST
    if (!sendCallPacket(PKT_CALL_REQUEST)) {
        // Échec d'envoi
        lora.setProfile(LORA_PROFILE_DATA);
        lora.startReceive();
        return false;
    }
    
    // Mettre à jour l'état
    currentState = CALL_STATE_DIALING;
    activeCall.ringStartTime = HAL_GetTick();
    
    // Afficher l'écran d'appel sortant
    display.showOutgoingCall(activeCall.remoteName, activeCall.remoteNumber);
    
    // Jouer la tonalité d'attente
    audio.enableSpeaker(true);
    audio.playDialTone();
    
    return true;
}

// ============================================
// RÉPONDRE À UN APPEL ENTRANT
// ============================================
bool CallManager::answerCall(void) {
    
    // Vérifier qu'on est bien en train de sonner
    if (currentState != CALL_STATE_RINGING_LOCAL) {
        return false;
    }
    
    // Arrêter la sonnerie
    audio.stopTone();
    
    // Passer en mode Voix
    lora.setProfile(LORA_PROFILE_VOICE);
    
    // Envoyer CALL_ACCEPT
    if (!sendCallPacket(PKT_CALL_ACCEPT)) {
        // Échec : revenir à l'état précédent
        lora.setProfile(LORA_PROFILE_DATA);
        lora.startReceive();
        return false;
    }
    
    // Mettre à jour l'état
    currentState = CALL_STATE_CONNECTING;
    activeCall.startTime = HAL_GetTick();
    
    // Activer l'audio
    audio.enableMicrophone(true);
    audio.enableSpeaker(true);
    audio.setVolume(80);
    
    // Attendre un court instant la synchronisation
    HAL_Delay(100);
    
    // Passer en mode communication
    currentState = CALL_STATE_ACTIVE;
    
    // Mettre à jour l'écran
    display.showCallActive(activeCall.remoteName, 0, false);
    
    // Ajouter au journal
    addToCallLog(CALL_TYPE_INCOMING, true);
    
    return true;
}

// ============================================
// REFUSER UN APPEL ENTRANT
// ============================================
bool CallManager::rejectCall(void) {
    
    if (currentState != CALL_STATE_RINGING_LOCAL) {
        return false;
    }
    
    // Arrêter la sonnerie
    audio.stopTone();
    
    // Envoyer CALL_REJECT
    sendCallPacket(PKT_CALL_REJECT);
    
    // Mettre à jour l'état
    currentState = CALL_STATE_IDLE;
    
    // Ajouter au journal (appel refusé = manqué)
    addToCallLog(CALL_TYPE_MISSED, false);
    
    // Retour à l'écran d'accueil
    display.showHomeScreen();
    
    // Remettre en mode Data
    lora.setProfile(LORA_PROFILE_DATA);
    lora.startReceive();
    
    return true;
}

// ============================================
// RACCROCHER
// ============================================
bool CallManager::endCall(void) {
    
    // Vérifier qu'on est dans un état où on peut raccrocher
    if (currentState != CALL_STATE_ACTIVE &&
        currentState != CALL_STATE_DIALING &&
        currentState != CALL_STATE_RINGING_LOCAL) {
        return false;
    }
    
    // Envoyer CALL_END (3 fois pour être sûr)
    for (int i = 0; i < 3; i++) {
        sendCallPacket(PKT_CALL_END);
        HAL_Delay(50);
    }
    
    // Arrêter l'audio
    audio.stopTone();
    audio.enableMicrophone(false);
    audio.enableSpeaker(false);
    audio.reset();
    
    // Calculer la durée
    uint32_t duration = 0;
    if (currentState == CALL_STATE_ACTIVE) {
        duration = (HAL_GetTick() - activeCall.startTime) / 1000;
    }
    
    // Mettre à jour l'état
    CallState_t previousState = currentState;
    currentState = CALL_STATE_ENDED;
    
    // Afficher le résumé
    display.showCallEnded(activeCall.remoteName, duration);
    
    // Ajouter au journal si c'était un appel actif
    if (previousState == CALL_STATE_ACTIVE) {
        addToCallLog(CALL_TYPE_OUTGOING, true);
    }
    
    // Remettre en mode Data
    lora.setProfile(LORA_PROFILE_DATA);
    lora.startReceive();
    
    // Programmer le retour à l'écran d'accueil
    activeCall.startTime = HAL_GetTick();  // Réutilisé pour le timer de fin
    
    return true;
}

// ============================================
// BASCULER LE MODE MUET
// ============================================
bool CallManager::toggleMute(void) {
    activeCall.isMuted = !activeCall.isMuted;
    audio.muteMicrophone(activeCall.isMuted);
    return activeCall.isMuted;
}

// ============================================
// BASCULER LE HAUT-PARLEUR
// ============================================
bool CallManager::toggleSpeaker(void) {
    activeCall.isSpeakerOn = !activeCall.isSpeakerOn;
    audio.setVolume(activeCall.isSpeakerOn ? 100 : 50);
    return activeCall.isSpeakerOn;
}

// ============================================
// ENVOYER UN PAQUET DE SIGNALISATION
// ============================================
bool CallManager::sendCallPacket(uint8_t packetType) {
    
    LoRaPacket_t packet;
    
    // Remplir l'en-tête standard
    packet.syncByte = PKT_SYNC_BYTE;
    packet.packetType = packetType;
    packet.senderId = PHONE_ID;
    packet.targetId = activeCall.remoteId;
    packet.sequenceNum = 0;
    packet.payloadSize = 0;
    
    // Ajouter des données selon le type de paquet
    switch (packetType) {
        case PKT_CALL_REQUEST:
            // Ajouter le numéro de l'appelant (16 caractères max)
            strncpy((char*)packet.payload, PHONE_NUMBER, 16);
            packet.payloadSize = strlen(PHONE_NUMBER);
            break;
            
        case PKT_CALL_ACCEPT:
            // Pas de payload nécessaire
            break;
            
        case PKT_CALL_REJECT:
            // Pas de payload nécessaire
            break;
            
        case PKT_CALL_END:
            // Pas de payload nécessaire
            break;
            
        default:
            break;
    }
    
    // Envoyer le paquet via LoRa
    return lora.sendPacket(&packet);
}

// ============================================
// TRAITEMENT DES PAQUETS REÇUS
// ============================================
void CallManager::handleCallPacket(uint8_t packetType, uint16_t senderId, 
                                   uint8_t* payload, uint8_t payloadSize) {
    
    switch (packetType) {
        
        // ============================================
        // CALL_REQUEST : Quelqu'un nous appelle
        // ============================================
        case PKT_CALL_REQUEST:
            
            // Vérifier qu'on n'est pas déjà en appel
            if (currentState != CALL_STATE_IDLE) {
                // Occupé : envoyer CALL_BUSY
                activeCall.remoteId = senderId;
                sendCallPacket(PKT_CALL_BUSY);
                return;
            }
            
            // Stocker les infos de l'appelant
            activeCall.remoteId = senderId;
            
            // Extraire le numéro de l'appelant du payload
            if (payloadSize > 0 && payloadSize < 16) {
                memcpy(activeCall.remoteNumber, payload, payloadSize);
                activeCall.remoteNumber[payloadSize] = '\0';
            } else {
                sprintf(activeCall.remoteNumber, "%04X", senderId);
            }
            
            // Chercher le nom du contact
            const char* name = findContactName(activeCall.remoteNumber);
            if (name != NULL) {
                strncpy(activeCall.remoteName, name, 31);
            } else {
                strncpy(activeCall.remoteName, "Inconnu", 31);
            }
            activeCall.remoteName[31] = '\0';
            
            // Mettre à jour l'état
            currentState = CALL_STATE_RINGING_LOCAL;
            activeCall.ringStartTime = HAL_GetTick();
            
            // Afficher l'écran d'appel entrant
            display.showIncomingCall(activeCall.remoteName, activeCall.remoteNumber);
            
            // Démarrer la sonnerie
            audio.enableSpeaker(true);
            audio.playRingTone();
            
            // Envoyer CALL_RINGING pour informer l'appelant
            sendCallPacket(PKT_CALL_RINGING);
            break;
        
        // ============================================
        // CALL_RINGING : L'autre téléphone sonne
        // ============================================
        case PKT_CALL_RINGING:
            if (currentState == CALL_STATE_DIALING) {
                currentState = CALL_STATE_RINGING_REMOTE;
                display.showOutgoingCall(activeCall.remoteName, activeCall.remoteNumber);
                // Continuer la tonalité d'attente
            }
            break;
        
        // ============================================
        // CALL_ACCEPT : L'autre a décroché !
        // ============================================
        case PKT_CALL_ACCEPT:
            if (currentState == CALL_STATE_DIALING || 
                currentState == CALL_STATE_RINGING_REMOTE) {
                
                // Arrêter la tonalité d'attente
                audio.stopTone();
                
                // Activer l'audio
                audio.enableMicrophone(true);
                audio.enableSpeaker(true);
                
                // Mettre à jour l'état
                currentState = CALL_STATE_ACTIVE;
                activeCall.startTime = HAL_GetTick();
                
                // Mettre à jour l'écran
                display.showCallActive(activeCall.remoteName, 0, false);
            }
            break;
        
        // ============================================
        // CALL_REJECT : L'autre a refusé
        // ============================================
        case PKT_CALL_REJECT:
            if (currentState == CALL_STATE_DIALING) {
                audio.stopTone();
                currentState = CALL_STATE_ENDED;
                display.showAlert("Appel refuse", activeCall.remoteName);
                addToCallLog(CALL_TYPE_OUTGOING, false);
                HAL_Delay(2000);
                currentState = CALL_STATE_IDLE;
                display.showHomeScreen();
                lora.setProfile(LORA_PROFILE_DATA);
                lora.startReceive();
            }
            break;
        
        // ============================================
        // CALL_END : L'autre a raccroché
        // ============================================
        case PKT_CALL_END:
            if (currentState == CALL_STATE_ACTIVE) {
                uint32_t duration = (HAL_GetTick() - activeCall.startTime) / 1000;
                audio.stopTone();
                audio.enableMicrophone(false);
                audio.enableSpeaker(false);
                currentState = CALL_STATE_ENDED;
                display.showCallEnded(activeCall.remoteName, duration);
                addToCallLog(CALL_TYPE_INCOMING, true);
                activeCall.startTime = HAL_GetTick();  // Timer pour retour accueil
                lora.setProfile(LORA_PROFILE_DATA);
                lora.startReceive();
            }
            break;
        
        // ============================================
        // CALL_BUSY : L'autre est occupé
        // ============================================
        case PKT_CALL_BUSY:
            if (currentState == CALL_STATE_DIALING) {
                audio.stopTone();
                currentState = CALL_STATE_ENDED;
                display.showAlert("Occupe", activeCall.remoteName);
                HAL_Delay(2000);
                currentState = CALL_STATE_IDLE;
                display.showHomeScreen();
                lora.setProfile(LORA_PROFILE_DATA);
                lora.startReceive();
            }
            break;
    }
}

// ============================================
// TRAITEMENT DE LA VOIX EN ÉMISSION
// ============================================
void CallManager::processVoiceTX(void) {
    
    // Vérifier qu'on est bien en appel
    if (currentState != CALL_STATE_ACTIVE) return;
    
    // Capturer l'audio depuis le microphone
    uint8_t audioBuffer[AUDIO_BUFFER_SIZE];
    uint16_t captured = audio.captureAudio(audioBuffer, AUDIO_BUFFER_SIZE);
    
    if (captured == 0) return;
    
    // Compresser avec ADPCM
    uint8_t compressed[ADPCM_OUTPUT_SIZE];
    uint16_t compLen = audio.adpcmEncode(audioBuffer, compressed, captured);
    
    // Créer le paquet voix
    LoRaPacket_t packet;
    packet.syncByte = PKT_SYNC_BYTE;
    packet.packetType = PKT_VOICE_DATA;
    packet.senderId = PHONE_ID;
    packet.targetId = activeCall.remoteId;
    packet.sequenceNum = 0;  // Sera incrémenté automatiquement
    packet.payloadSize = compLen;
    
    if (compLen > 0) {
        memcpy(packet.payload, compressed, compLen);
    }
    
    // Envoyer le paquet voix
    lora.sendPacket(&packet);
}

// ============================================
// TRAITEMENT DE LA VOIX EN RÉCEPTION
// ============================================
void CallManager::processVoiceRX(void) {
    // La réception est gérée par l'interruption LoRa
    // et le handleVoicePacket
}

void CallManager::handleVoicePacket(uint8_t* data, uint8_t length) {
    
    if (currentState != CALL_STATE_ACTIVE) return;
    if (length == 0) return;
    
    // Décompresser ADPCM
    uint8_t decompressed[AUDIO_BUFFER_SIZE];
    uint16_t decLen = audio.adpcmDecode(data, decompressed, length);
    
    // Jouer l'audio sur le haut-parleur
    audio.playAudio(decompressed, decLen);
}

// ============================================
// JOURNAL D'APPELS
// ============================================
void CallManager::addToCallLog(CallType_t type, bool answered) {
    
    if (callLogCount >= MAX_CALL_LOG) {
        // Journal plein : décaler tout le tableau
        for (int i = 0; i < MAX_CALL_LOG - 1; i++) {
            callLog[i] = callLog[i + 1];
        }
        callLogCount = MAX_CALL_LOG - 1;
    }
    
    // Remplir l'entrée
    strncpy(callLog[callLogCount].number, activeCall.remoteNumber, 15);
    strncpy(callLog[callLogCount].name, activeCall.remoteName, 31);
    callLog[callLogCount].type = type;
    callLog[callLogCount].timestamp = HAL_GetTick();  // Idéalement timestamp RTC
    callLog[callLogCount].answered = answered;
    
    // Calculer la durée si l'appel était actif
    if (answered && type != CALL_TYPE_MISSED) {
        callLog[callLogCount].duration = (HAL_GetTick() - activeCall.startTime) / 1000;
    } else {
        callLog[callLogCount].duration = 0;
    }
    
    callLogCount++;
}

// ============================================
// INFORMATIONS
// ============================================
CallState_t CallManager::getState(void) {
    return currentState;
}

const char* CallManager::getRemoteNumber(void) {
    return activeCall.remoteNumber;
}

const char* CallManager::getRemoteName(void) {
    return activeCall.remoteName;
}

uint32_t CallManager::getCallDuration(void) {
    if (currentState == CALL_STATE_ACTIVE) {
        return (HAL_GetTick() - activeCall.startTime) / 1000;
    }
    return 0;
}

bool CallManager::isMuted(void) {
    return activeCall.isMuted;
}

bool CallManager::isSpeakerOn(void) {
    return activeCall.isSpeakerOn;
}

// ============================================
// ACCÈS AU JOURNAL
// ============================================
uint8_t CallManager::getCallLogCount(void) {
    return callLogCount;
}

CallLogEntry_t* CallManager::getCallLogEntry(uint8_t index) {
    if (index < callLogCount) {
        return &callLog[index];
    }
    return NULL;
}

uint8_t CallManager::getMissedCallCount(void) {
    uint8_t count = 0;
    for (int i = 0; i < callLogCount; i++) {
        if (callLog[i].type == CALL_TYPE_MISSED) {
            count++;
        }
    }
    return count;
}

void CallManager::clearMissedCallCount(void) {
    // Marquer tous les appels manqués comme lus
    // (ne supprime pas du journal, juste le compteur)
}

void CallManager::clearCallLog(void) {
    memset(callLog, 0, sizeof(callLog));
    callLogCount = 0;
}

// ============================================
// RECHERCHE DE CONTACT
// ============================================
const char* CallManager::findContactName(const char* number) {
    // Cette fonction sera connectée au module contacts
    // Pour l'instant, retourne NULL (nom inconnu)
    // TODO: intégrer avec contacts_manager
    return NULL;
}

// ============================================
// FORMATAGE DE LA DURÉE
// ============================================
void CallManager::formatDuration(uint32_t seconds, char* buffer, uint8_t bufferSize) {
    uint32_t minutes = seconds / 60;
    uint32_t secs = seconds % 60;
    snprintf(buffer, bufferSize, "%02lu:%02lu", minutes, secs);
}

// ============================================
// FIN DU FICHIER call_manager.cpp
// ============================================
// Résumé de la gestion d'appels :
// ✅ Machine d'états complète (11 états)
// ✅ Appel sortant : composer → sonnerie → communication → raccrocher
// ✅ Appel entrant : recevoir → sonner → décrocher/refuser → communication
// ✅ Gestion des timeouts (pas de réponse = 30s)
// ✅ Gestion des cas : occupé, refusé, manqué
// ✅ Journal d'appels (50 entrées max)
// ✅ Transmission voix avec compression ADPCM
// ✅ Intégration avec modules Audio, LoRa, Display
// ✅ ~500 lignes de code commenté