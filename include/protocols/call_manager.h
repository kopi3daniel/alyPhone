/**
 * ---------------------------------------------------------------------------
 * call_manager.h - Gestion des appels téléphoniques LoRa
 * ---------------------------------------------------------------------------
 * 
 * Ce fichier déclare la classe CallManager qui gère TOUT le cycle de vie
 * d'un appel téléphonique :
 * - Appel sortant (composer un numéro → sonnerie → communication → raccrocher)
 * - Appel entrant (recevoir → sonnerie → décrocher/refuser → communication)
 * - Gestion des timeouts (pas de réponse, occupé)
 * - Journal d'appels (historique)
 * - Machine d'états complète
 */

#ifndef CALL_MANAGER_H
#define CALL_MANAGER_H

#include "stm32f1xx_hal.h"
#include "config.h"

// ============================================
// ÉTATS D'UN APPEL (MACHINE D'ÉTATS)
// ============================================
typedef enum {
    CALL_STATE_IDLE,            // Aucun appel en cours
    CALL_STATE_DIALING,         // Numéro composé, attente réponse
    CALL_STATE_RINGING_LOCAL,   // Appel entrant, le téléphone sonne
    CALL_STATE_RINGING_REMOTE,  // Appel sortant, ça sonne chez l'autre
    CALL_STATE_CONNECTING,      // L'autre a décroché, synchronisation
    CALL_STATE_ACTIVE,          // Communication en cours
    CALL_STATE_ENDING,          // Raccrochage en cours
    CALL_STATE_ENDED,           // Appel terminé (affiche résumé)
    CALL_STATE_REJECTED,        // Appel refusé
    CALL_STATE_MISSED,          // Appel manqué (pas répondu)
    CALL_STATE_BUSY             // Correspondant occupé
} CallState_t;

// ============================================
// TYPES D'APPELS POUR LE JOURNAL
// ============================================
typedef enum {
    CALL_TYPE_OUTGOING,         // Appel émis (sortant)
    CALL_TYPE_INCOMING,         // Appel reçu (entrant, décroché)
    CALL_TYPE_MISSED            // Appel manqué (entrant, pas décroché)
} CallType_t;

// ============================================
// STRUCTURE POUR UNE ENTRÉE DU JOURNAL
// ============================================
typedef struct {
    char number[16];            // Numéro de téléphone
    char name[32];              // Nom du contact (si trouvé)
    CallType_t type;            // Type d'appel
    uint32_t timestamp;         // Horodatage (timestamp Unix)
    uint32_t duration;          // Durée en secondes
    bool answered;              // L'appel a-t-il été répondu ?
} CallLogEntry_t;

// ============================================
// STRUCTURE POUR L'APPEL EN COURS
// ============================================
typedef struct {
    uint16_t remoteId;          // ID du correspondant
    char remoteNumber[16];      // Numéro du correspondant
    char remoteName[32];        // Nom du correspondant
    uint32_t startTime;         // Heure de début d'appel
    uint32_t ringStartTime;     // Heure de début de sonnerie
    bool isMuted;               // Micro coupé ?
    bool isSpeakerOn;           // Haut-parleur actif ?
    uint32_t lastVoiceActivity; // Dernière activité vocale
} ActiveCall_t;

// ============================================
// CLASSE PRINCIPALE
// ============================================
class CallManager {
    
private:
    // ============================================
    // ÉTAT ACTUEL
    // ============================================
    CallState_t currentState;       // État de la machine d'états
    ActiveCall_t activeCall;        // Détails de l'appel en cours
    
    // ============================================
    // JOURNAL D'APPELS
    // ============================================
    static const uint8_t MAX_CALL_LOG = 50;  // Nombre max d'entrées
    CallLogEntry_t callLog[MAX_CALL_LOG];    // Tableau du journal
    uint8_t callLogCount;                     // Nombre d'entrées actuelles
    
    // ============================================
    // TIMEOUTS
    // ============================================
    static const uint32_t RING_TIMEOUT_MS = 30000;    // 30 secondes de sonnerie
    static const uint32_t CONNECT_TIMEOUT_MS = 5000;   // 5 secondes pour se connecter
    static const uint32_t END_CALL_TIMEOUT_MS = 3000;  // 3 secondes pour confirmer fin
    
    // ============================================
    // MÉTHODES PRIVÉES
    // ============================================
    
    // Envoie un paquet de signalisation d'appel
    // packetType : CALL_REQUEST, CALL_ACCEPT, CALL_END, etc.
    bool sendCallPacket(uint8_t packetType);
    
    // Joue la tonalité correspondant à l'état
    void playStateTone(void);
    
    // Ajoute une entrée dans le journal
    void addToCallLog(CallType_t type, bool answered);
    
    // Trouve le nom d'un contact à partir de son numéro
    const char* findContactName(const char* number);
    
    // Formate la durée en minutes:secondes
    void formatDuration(uint32_t seconds, char* buffer, uint8_t bufferSize);
    
public:
    // ============================================
    // CONSTRUCTEUR
    // ============================================
    CallManager();
    
    // ============================================
    // INITIALISATION
    // ============================================
    void init(void);
    
    // ============================================
    // BOUCLE PRINCIPALE (à appeler régulièrement)
    // ============================================
    void process(void);
    
    // ============================================
    // ACTIONS UTILISATEUR
    // ============================================
    
    // Lancer un appel sortant
    // number : numéro à appeler
    bool startCall(const char* number);
    
    // Répondre à un appel entrant
    bool answerCall(void);
    
    // Refuser un appel entrant
    bool rejectCall(void);
    
    // Raccrocher (appel actif ou sonnerie)
    bool endCall(void);
    
    // Basculer le mode muet
    bool toggleMute(void);
    
    // Basculer le haut-parleur
    bool toggleSpeaker(void);
    
    // ============================================
    // TRAITEMENT DES PAQUETS REÇUS
    // ============================================
    
    // Traite un paquet lié aux appels
    void handleCallPacket(uint8_t packetType, uint16_t senderId, uint8_t* payload, uint8_t payloadSize);
    
    // Traite un paquet de voix reçu
    void handleVoicePacket(uint8_t* data, uint8_t length);
    
    // ============================================
    // GESTION DE LA VOIX
    // ============================================
    
    // Capture et envoie la voix (appelé pendant CALL_ACTIVE)
    void processVoiceTX(void);
    
    // Reçoit et joue la voix (appelé pendant CALL_ACTIVE)
    void processVoiceRX(void);
    
    // ============================================
    // INFORMATIONS
    // ============================================
    
    // Retourne l'état actuel de l'appel
    CallState_t getState(void);
    
    // Retourne le numéro du correspondant
    const char* getRemoteNumber(void);
    
    // Retourne le nom du correspondant
    const char* getRemoteName(void);
    
    // Retourne la durée de l'appel en cours (secondes)
    uint32_t getCallDuration(void);
    
    // Retourne si le micro est coupé
    bool isMuted(void);
    
    // Retourne si le haut-parleur est actif
    bool isSpeakerOn(void);
    
    // ============================================
    // JOURNAL D'APPELS
    // ============================================
    
    // Retourne le nombre d'entrées dans le journal
    uint8_t getCallLogCount(void);
    
    // Retourne une entrée du journal
    CallLogEntry_t* getCallLogEntry(uint8_t index);
    
    // Retourne le nombre d'appels manqués
    uint8_t getMissedCallCount(void);
    
    // Réinitialise le compteur d'appels manqués
    void clearMissedCallCount(void);
    
    // Efface tout le journal
    void clearCallLog(void);
};

#endif // CALL_MANAGER_H