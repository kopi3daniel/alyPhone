/**
 * ---------------------------------------------------------------------------
 * sms_manager.h - Gestion des messages texte (SMS) pour Téléphone LoRa
 * ---------------------------------------------------------------------------
 * 
 * Ce fichier déclare la classe SMSManager qui gère :
 * - L'envoi de SMS (max 160 caractères)
 * - La réception de SMS
 * - Le stockage des conversations
 * - La fragmentation des messages longs
 * - Les accusés de réception
 * - Les notifications de nouveaux messages
 */

#ifndef SMS_MANAGER_H
#define SMS_MANAGER_H

#include "stm32f1xx_hal.h"
#include "config.h"

// ============================================
// ÉTATS D'UN SMS
// ============================================
typedef enum {
    SMS_STATE_IDLE,             // Aucune opération en cours
    SMS_STATE_COMPOSING,        // Rédaction du message
    SMS_STATE_SENDING,          // Envoi en cours
    SMS_STATE_SENT,             // Envoyé (attente accusé)
    SMS_STATE_DELIVERED,        // Livré confirmé
    SMS_STATE_FAILED,           // Échec d'envoi
    SMS_STATE_RECEIVING,        // Réception en cours
    SMS_STATE_RECEIVED          // Message reçu
} SMSState_t;

// ============================================
// STRUCTURE D'UN MESSAGE
// ============================================
typedef struct {
    uint16_t messageId;         // Identifiant unique du message
    char sender[16];            // Numéro de l'expéditeur
    char recipient[16];         // Numéro du destinataire
    char text[SMS_MAX_LENGTH + 1]; // Texte du message (+1 pour '\0')
    uint32_t timestamp;         // Horodatage
    bool read;                  // Lu ou non lu
    bool outgoing;              // true = envoyé, false = reçu
    bool delivered;             // Accusé de réception reçu ?
} Message_t;

// ============================================
// STRUCTURE D'UNE CONVERSATION
// ============================================
typedef struct {
    char contact[16];           // Numéro du contact
    char contactName[32];       // Nom du contact (si trouvé)
    Message_t messages[SMS_MAX_PER_CONVERSATION]; // Messages
    uint8_t messageCount;       // Nombre de messages
    uint8_t unreadCount;        // Nombre de messages non lus
    uint32_t lastActivity;      // Dernière activité
} Conversation_t;

// ============================================
// STRUCTURE POUR LE FRAGMENTEUR DE SMS LONGS
// ============================================
typedef struct {
    uint16_t messageId;         // ID commun à tous les fragments
    uint8_t totalFragments;     // Nombre total de fragments
    uint8_t receivedFragments;  // Fragments reçus
    char* assemblyBuffer;       // Buffer d'assemblage
    uint16_t totalLength;       // Longueur totale du message
    uint32_t startTime;         // Début de la réception
    bool active;                // Assemblage en cours
} FragmentAssembly_t;

// ============================================
// CLASSE PRINCIPALE
// ============================================
class SMSManager {
    
private:
    // ============================================
    // ÉTAT ACTUEL
    // ============================================
    SMSState_t currentState;
    
    // ============================================
    // MESSAGE EN COURS DE COMPOSITION
    // ============================================
    char composingText[SMS_MAX_LENGTH + 1];  // Texte en cours
    char composingRecipient[16];             // Destinataire
    uint16_t composingIndex;                  // Position dans le texte
    
    // ============================================
    // CONVERSATIONS STOCKÉES
    // ============================================
    Conversation_t conversations[SMS_MAX_CONVERSATIONS];
    uint8_t conversationCount;
    uint8_t selectedConversation;    // Conversation affichée
    
    // ============================================
    // FRAGMENTATION (messages > 160 car.)
    // ============================================
    FragmentAssembly_t fragmentAssembly;
    
    // ============================================
    // COMPTEURS
    // ============================================
    uint16_t nextMessageId;         // Prochain ID de message
    uint8_t totalUnreadMessages;    // Messages non lus (tous contacts)
    
    // ============================================
    // MÉTHODES PRIVÉES
    // ============================================
    
    // Trouve une conversation existante ou en crée une
    Conversation_t* findOrCreateConversation(const char* contact);
    
    // Trouve une conversation par numéro
    Conversation_t* findConversation(const char* contact);
    
    // Ajoute un message à une conversation
    bool addMessageToConversation(const char* contact, Message_t* message);
    
    // Génère un ID unique pour un message
    uint16_t generateMessageId(void);
    
    // Envoie un paquet SMS via LoRa
    bool sendSMSPacket(uint16_t targetId, uint16_t messageId, 
                      uint8_t fragmentNum, uint8_t totalFragments,
                      const char* text, uint8_t length);
    
    // Envoie un accusé de réception
    bool sendAcknowledgment(uint16_t senderId, uint16_t messageId);
    
    // Assemble un message long à partir de fragments
    bool assembleFragment(uint16_t messageId, uint8_t fragmentNum,
                         uint8_t totalFragments, const char* data, uint8_t length);
    
    // Libère les ressources d'assemblage
    void clearFragmentAssembly(void);
    
    // Formate la date/heure pour affichage
    void formatTimestamp(uint32_t timestamp, char* buffer, uint8_t bufferSize);
    
public:
    // ============================================
    // CONSTRUCTEUR ET INITIALISATION
    // ============================================
    SMSManager();
    void init(void);
    
    // ============================================
    // COMPOSITION DE MESSAGE
    // ============================================
    
    // Commence un nouveau message
    void newMessage(void);
    
    // Définit le destinataire
    void setRecipient(const char* recipient);
    
    // Ajoute un caractère au texte
    void addChar(char c);
    
    // Supprime le dernier caractère
    void deleteChar(void);
    
    // Efface tout le message
    void clearMessage(void);
    
    // Retourne le texte en cours
    const char* getComposingText(void);
    
    // Retourne la longueur actuelle
    uint16_t getComposingLength(void);
    
    // Retourne le nombre de caractères restants
    uint16_t getRemainingChars(void);
    
    // ============================================
    // ENVOI DE MESSAGE
    // ============================================
    
    // Envoie le message en cours
    bool sendMessage(void);
    
    // Réessaie d'envoyer le dernier message échoué
    bool retrySend(void);
    
    // Retourne l'état actuel
    SMSState_t getState(void);
    
    // ============================================
    // RÉCEPTION DE MESSAGE
    // ============================================
    
    // Traite un paquet SMS reçu
    void handleSMSPacket(uint16_t senderId, uint8_t* payload, uint8_t payloadSize);
    
    // Traite un accusé de réception
    void handleAcknowledgment(uint16_t senderId, uint16_t messageId);
    
    // Vérifie si de nouveaux messages sont arrivés
    bool hasNewMessages(void);
    
    // ============================================
    // CONVERSATIONS
    // ============================================
    
    // Retourne le nombre de conversations
    uint8_t getConversationCount(void);
    
    // Retourne une conversation par index
    Conversation_t* getConversation(uint8_t index);
    
    // Retourne l'aperçu d'une conversation (dernier message)
    const char* getConversationPreview(uint8_t index);
    
    // Sélectionne une conversation pour l'afficher
    void selectConversation(uint8_t index);
    
    // Retourne la conversation sélectionnée
    Conversation_t* getSelectedConversation(void);
    
    // Supprime une conversation
    void deleteConversation(uint8_t index);
    
    // ============================================
    // NOTIFICATIONS
    // ============================================
    
    // Retourne le nombre total de messages non lus
    uint8_t getUnreadCount(void);
    
    // Marque une conversation comme lue
    void markAsRead(uint8_t index);
    
    // Marque tous les messages comme lus
    void markAllAsRead(void);
    
    // ============================================
    // STOCKAGE
    // ============================================
    
    // Sauvegarde les conversations (dans la flash)
    void save(void);
    
    // Charge les conversations (depuis la flash)
    void load(void);
    
    // Efface toutes les conversations
    void clearAll(void);
};

#endif // SMS_MANAGER_H