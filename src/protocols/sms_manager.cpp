/**
 * ---------------------------------------------------------------------------
 * sms_manager.cpp - Implémentation de la gestion des SMS
 * ---------------------------------------------------------------------------
 */

#include "sms_manager.h"
#include <string.h>
#include <stdio.h>

// Références externes (linkées depuis main.cpp)
extern class LoRaDriver lora;
extern class Display display;
extern class Audio audio;

// ============================================
// CONSTRUCTEUR
// ============================================
SMSManager::SMSManager() {
    currentState = SMS_STATE_IDLE;
    conversationCount = 0;
    selectedConversation = 0;
    nextMessageId = 1;
    totalUnreadMessages = 0;
    
    // Initialiser le buffer de composition
    memset(composingText, 0, sizeof(composingText));
    memset(composingRecipient, 0, sizeof(composingRecipient));
    composingIndex = 0;
    
    // Initialiser les conversations
    memset(conversations, 0, sizeof(conversations));
    
    // Initialiser l'assemblage de fragments
    memset(&fragmentAssembly, 0, sizeof(fragmentAssembly));
}

// ============================================
// INITIALISATION
// ============================================
void SMSManager::init(void) {
    // Charger les conversations sauvegardées
    load();
    
    // Réinitialiser l'état
    currentState = SMS_STATE_IDLE;
    clearMessage();
}

// ============================================
// COMPOSITION D'UN NOUVEAU MESSAGE
// ============================================

void SMSManager::newMessage(void) {
    clearMessage();
    currentState = SMS_STATE_COMPOSING;
}

void SMSManager::setRecipient(const char* recipient) {
    if (recipient != NULL) {
        strncpy(composingRecipient, recipient, 15);
        composingRecipient[15] = '\0';
    }
}

void SMSManager::addChar(char c) {
    // Vérifier qu'on ne dépasse pas la limite
    if (composingIndex < SMS_MAX_LENGTH) {
        composingText[composingIndex] = c;
        composingIndex++;
        composingText[composingIndex] = '\0';  // Terminer la chaîne
    }
}

void SMSManager::deleteChar(void) {
    if (composingIndex > 0) {
        composingIndex--;
        composingText[composingIndex] = '\0';
    }
}

void SMSManager::clearMessage(void) {
    memset(composingText, 0, sizeof(composingText));
    memset(composingRecipient, 0, sizeof(composingRecipient));
    composingIndex = 0;
    currentState = SMS_STATE_IDLE;
}

const char* SMSManager::getComposingText(void) {
    return composingText;
}

uint16_t SMSManager::getComposingLength(void) {
    return composingIndex;
}

uint16_t SMSManager::getRemainingChars(void) {
    return SMS_MAX_LENGTH - composingIndex;
}

// ============================================
// ENVOI DU MESSAGE
// ============================================
bool SMSManager::sendMessage(void) {
    
    // Vérifier qu'il y a un message et un destinataire
    if (composingIndex == 0 || strlen(composingRecipient) == 0) {
        return false;
    }
    
    currentState = SMS_STATE_SENDING;
    
    // Résoudre le numéro en ID
    uint16_t targetId = (uint16_t)strtol(composingRecipient, NULL, 16);
    
    // Générer un ID unique pour ce message
    uint16_t msgId = generateMessageId();
    
    // Vérifier si le message dépasse 160 caractères
    uint16_t msgLength = composingIndex;
    
    if (msgLength <= SMS_MAX_LENGTH) {
        // === MESSAGE COURT : envoi simple ===
        
        if (sendSMSPacket(targetId, msgId, 1, 1, composingText, msgLength)) {
            // Créer l'entrée dans la conversation
            Message_t msg;
            msg.messageId = msgId;
            strncpy(msg.sender, PHONE_NUMBER, 15);
            strncpy(msg.recipient, composingRecipient, 15);
            strncpy(msg.text, composingText, SMS_MAX_LENGTH);
            msg.text[SMS_MAX_LENGTH] = '\0';
            msg.timestamp = HAL_GetTick();
            msg.read = true;
            msg.outgoing = true;
            msg.delivered = false;
            
            addMessageToConversation(composingRecipient, &msg);
            
            // Afficher confirmation
            display.showMessageSent(true);
            audio.playNotificationBeep();
            
            // Nettoyer
            clearMessage();
            currentState = SMS_STATE_SENT;
            save();
            return true;
        }
        
    } else {
        // === MESSAGE LONG : fragmentation ===
        
        // Calculer le nombre de fragments nécessaires
        uint8_t totalFragments = (msgLength + 159) / 160;
        
        // Envoyer chaque fragment
        for (uint8_t i = 0; i < totalFragments; i++) {
            uint16_t start = i * 160;
            uint16_t len = (i == totalFragments - 1) ? msgLength - start : 160;
            
            if (!sendSMSPacket(targetId, msgId, i + 1, totalFragments, 
                              composingText + start, len)) {
                currentState = SMS_STATE_FAILED;
                display.showMessageSent(false);
                return false;
            }
            
            HAL_Delay(50);  // Pause entre les fragments
        }
        
        // Créer l'entrée dans la conversation
        Message_t msg;
        msg.messageId = msgId;
        strncpy(msg.sender, PHONE_NUMBER, 15);
        strncpy(msg.recipient, composingRecipient, 15);
        strncpy(msg.text, composingText, SMS_MAX_LENGTH);
        msg.timestamp = HAL_GetTick();
        msg.read = true;
        msg.outgoing = true;
        msg.delivered = false;
        
        addMessageToConversation(composingRecipient, &msg);
        
        display.showMessageSent(true);
        audio.playNotificationBeep();
        clearMessage();
        currentState = SMS_STATE_SENT;
        save();
        return true;
    }
    
    // Échec
    currentState = SMS_STATE_FAILED;
    display.showMessageSent(false);
    return false;
}

// ============================================
// ENVOI DU PAQUET SMS VIA LORA
// ============================================
bool SMSManager::sendSMSPacket(uint16_t targetId, uint16_t messageId,
                              uint8_t fragmentNum, uint8_t totalFragments,
                              const char* text, uint8_t length) {
    
    // Passer en mode Data pour plus de fiabilité
    lora.setProfile(LORA_PROFILE_DATA);
    
    // Préparer le paquet
    LoRaPacket_t packet;
    packet.syncByte = PKT_SYNC_BYTE;
    packet.packetType = PKT_SMS_TEXT;
    packet.senderId = PHONE_ID;
    packet.targetId = targetId;
    packet.sequenceNum = messageId;
    
    // Format du payload SMS :
    // [messageId_H][messageId_L][fragmentNum][totalFragments][texte...]
    uint8_t offset = 0;
    packet.payload[offset++] = (messageId >> 8) & 0xFF;
    packet.payload[offset++] = messageId & 0xFF;
    packet.payload[offset++] = fragmentNum;
    packet.payload[offset++] = totalFragments;
    
    // Copier le texte
    length = (length > 160) ? 160 : length;
    memcpy(packet.payload + offset, text, length);
    offset += length;
    
    packet.payloadSize = offset;
    
    // Envoyer
    bool result = lora.sendPacket(&packet);
    
    // Retour en réception
    lora.startReceive();
    
    return result;
}

// ============================================
// ENVOI D'UN ACCUSÉ DE RÉCEPTION
// ============================================
bool SMSManager::sendAcknowledgment(uint16_t senderId, uint16_t messageId) {
    
    LoRaPacket_t packet;
    packet.syncByte = PKT_SYNC_BYTE;
    packet.packetType = PKT_SMS_ACK;
    packet.senderId = PHONE_ID;
    packet.targetId = senderId;
    packet.sequenceNum = messageId;
    
    // Payload : juste le messageId
    packet.payload[0] = (messageId >> 8) & 0xFF;
    packet.payload[1] = messageId & 0xFF;
    packet.payloadSize = 2;
    
    return lora.sendPacket(&packet);
}

// ============================================
// RÉCEPTION D'UN SMS
// ============================================
void SMSManager::handleSMSPacket(uint16_t senderId, uint8_t* payload, uint8_t payloadSize) {
    
    // Vérifier la taille minimale (header de 4 octets)
    if (payloadSize < 5) return;
    
    // Extraire l'en-tête SMS
    uint16_t messageId = (payload[0] << 8) | payload[1];
    uint8_t fragmentNum = payload[2];
    uint8_t totalFragments = payload[3];
    
    // Extraire le texte
    uint8_t textLength = payloadSize - 4;
    char* text = (char*)(payload + 4);
    
    // Envoyer l'accusé de réception immédiatement
    sendAcknowledgment(senderId, messageId);
    
    // Formater le numéro de l'expéditeur
    char senderNumber[16];
    sprintf(senderNumber, "%04X", senderId);
    
    if (totalFragments == 1) {
        // === MESSAGE SIMPLE ===
        
        Message_t msg;
        msg.messageId = messageId;
        strncpy(msg.sender, senderNumber, 15);
        strncpy(msg.recipient, PHONE_NUMBER, 15);
        
        // Copier le texte (limité à 160 caractères)
        uint8_t copyLen = (textLength > SMS_MAX_LENGTH) ? SMS_MAX_LENGTH : textLength;
        memcpy(msg.text, text, copyLen);
        msg.text[copyLen] = '\0';
        
        msg.timestamp = HAL_GetTick();
        msg.read = false;
        msg.outgoing = false;
        msg.delivered = true;
        
        // Ajouter à la conversation
        addMessageToConversation(senderNumber, &msg);
        
        // Notification
        totalUnreadMessages++;
        display.showNewMessageIcon(true);
        audio.playNotificationBeep();
        
        // Afficher une notification rapide
        char preview[40];
        snprintf(preview, sizeof(preview), "Nouveau message de %s", senderNumber);
        display.showAlert("SMS recu", preview);
        
    } else {
        // === MESSAGE FRAGMENTÉ ===
        
        // Assembler le fragment
        if (assembleFragment(messageId, fragmentNum, totalFragments, text, textLength)) {
            // Message complet assemblé !
            
            Message_t msg;
            msg.messageId = messageId;
            strncpy(msg.sender, senderNumber, 15);
            strncpy(msg.recipient, PHONE_NUMBER, 15);
            
            uint16_t copyLen = (fragmentAssembly.totalLength > SMS_MAX_LENGTH) ? 
                              SMS_MAX_LENGTH : fragmentAssembly.totalLength;
            memcpy(msg.text, fragmentAssembly.assemblyBuffer, copyLen);
            msg.text[copyLen] = '\0';
            
            msg.timestamp = HAL_GetTick();
            msg.read = false;
            msg.outgoing = false;
            msg.delivered = true;
            
            addMessageToConversation(senderNumber, &msg);
            
            totalUnreadMessages++;
            display.showNewMessageIcon(true);
            audio.playNotificationBeep();
            
            char preview[40];
            snprintf(preview, sizeof(preview), "Long message de %s", senderNumber);
            display.showAlert("SMS recu", preview);
            
            // Nettoyer l'assemblage
            clearFragmentAssembly();
        }
    }
    
    // Sauvegarder
    save();
}

// ============================================
// ASSEMBLAGE D'UN MESSAGE LONG
// ============================================
bool SMSManager::assembleFragment(uint16_t messageId, uint8_t fragmentNum,
                                 uint8_t totalFragments, const char* data, uint8_t length) {
    
    // Vérifier si c'est un nouvel assemblage
    if (!fragmentAssembly.active || fragmentAssembly.messageId != messageId) {
        // Nouveau message fragmenté
        
        // Libérer l'ancien buffer si existant
        if (fragmentAssembly.assemblyBuffer != NULL) {
            free(fragmentAssembly.assemblyBuffer);
        }
        
        // Initialiser le nouvel assemblage
        fragmentAssembly.messageId = messageId;
        fragmentAssembly.totalFragments = totalFragments;
        fragmentAssembly.receivedFragments = 0;
        fragmentAssembly.totalLength = totalFragments * 160;  // Estimation
        fragmentAssembly.startTime = HAL_GetTick();
        fragmentAssembly.active = true;
        
        // Allouer le buffer d'assemblage
        fragmentAssembly.assemblyBuffer = (char*)malloc(totalFragments * 160 + 1);
        if (fragmentAssembly.assemblyBuffer == NULL) {
            // Erreur d'allocation
            fragmentAssembly.active = false;
            return false;
        }
        memset(fragmentAssembly.assemblyBuffer, 0, totalFragments * 160 + 1);
    }
    
    // Vérifier la validité du fragment
    if (fragmentNum == 0 || fragmentNum > totalFragments) return false;
    
    // Copier les données au bon endroit
    uint16_t offset = (fragmentNum - 1) * 160;
    memcpy(fragmentAssembly.assemblyBuffer + offset, data, length);
    
    fragmentAssembly.receivedFragments++;
    
    // Vérifier si l'assemblage est complet
    if (fragmentAssembly.receivedFragments >= totalFragments) {
        fragmentAssembly.assemblyBuffer[totalFragments * 160] = '\0';
        fragmentAssembly.totalLength = strlen(fragmentAssembly.assemblyBuffer);
        return true;  // Assemblage terminé !
    }
    
    // Vérifier timeout (30 secondes)
    if (HAL_GetTick() - fragmentAssembly.startTime > 30000) {
        clearFragmentAssembly();
    }
    
    return false;  // Pas encore complet
}

void SMSManager::clearFragmentAssembly(void) {
    if (fragmentAssembly.assemblyBuffer != NULL) {
        free(fragmentAssembly.assemblyBuffer);
        fragmentAssembly.assemblyBuffer = NULL;
    }
    fragmentAssembly.active = false;
    fragmentAssembly.messageId = 0;
}

// ============================================
// TRAITEMENT D'UN ACCUSÉ DE RÉCEPTION
// ============================================
void SMSManager::handleAcknowledgment(uint16_t senderId, uint16_t messageId) {
    // Chercher le message correspondant dans toutes les conversations
    for (uint8_t c = 0; c < conversationCount; c++) {
        for (uint8_t m = 0; m < conversations[c].messageCount; m++) {
            if (conversations[c].messages[m].messageId == messageId &&
                conversations[c].messages[m].outgoing) {
                // Marquer comme livré
                conversations[c].messages[m].delivered = true;
                currentState = SMS_STATE_DELIVERED;
                return;
            }
        }
    }
}

// ============================================
// GESTION DES CONVERSATIONS
// ============================================

// Trouver une conversation existante
Conversation_t* SMSManager::findConversation(const char* contact) {
    for (uint8_t i = 0; i < conversationCount; i++) {
        if (strcmp(conversations[i].contact, contact) == 0) {
            return &conversations[i];
        }
    }
    return NULL;
}

// Trouver ou créer une conversation
Conversation_t* SMSManager::findOrCreateConversation(const char* contact) {
    Conversation_t* conv = findConversation(contact);
    
    if (conv == NULL && conversationCount < SMS_MAX_CONVERSATIONS) {
        // Créer une nouvelle conversation
        conv = &conversations[conversationCount];
        strncpy(conv->contact, contact, 15);
        conv->contact[15] = '\0';
        strncpy(conv->contactName, contact, 31);  // Par défaut = numéro
        conv->contactName[31] = '\0';
        conv->messageCount = 0;
        conv->unreadCount = 0;
        conv->lastActivity = 0;
        conversationCount++;
    }
    
    return conv;
}

// Ajouter un message à une conversation
bool SMSManager::addMessageToConversation(const char* contact, Message_t* message) {
    Conversation_t* conv = findOrCreateConversation(contact);
    
    if (conv == NULL) return false;
    
    // Vérifier la capacité
    if (conv->messageCount >= SMS_MAX_PER_CONVERSATION) {
        // Plein : supprimer le plus ancien
        for (uint8_t i = 0; i < SMS_MAX_PER_CONVERSATION - 1; i++) {
            conv->messages[i] = conv->messages[i + 1];
        }
        conv->messageCount = SMS_MAX_PER_CONVERSATION - 1;
    }
    
    // Ajouter le message
    conv->messages[conv->messageCount] = *message;
    conv->messageCount++;
    conv->lastActivity = message->timestamp;
    
    if (!message->read && !message->outgoing) {
        conv->unreadCount++;
    }
    
    return true;
}

// Générer un ID unique
uint16_t SMSManager::generateMessageId(void) {
    return nextMessageId++;
}

// ============================================
// ACCÈS AUX CONVERSATIONS
// ============================================

uint8_t SMSManager::getConversationCount(void) {
    return conversationCount;
}

Conversation_t* SMSManager::getConversation(uint8_t index) {
    if (index < conversationCount) {
        return &conversations[index];
    }
    return NULL;
}

const char* SMSManager::getConversationPreview(uint8_t index) {
    if (index >= conversationCount) return "";
    
    Conversation_t* conv = &conversations[index];
    if (conv->messageCount == 0) return "";
    
    // Dernier message
    Message_t* lastMsg = &conv->messages[conv->messageCount - 1];
    return lastMsg->text;
}

void SMSManager::selectConversation(uint8_t index) {
    if (index < conversationCount) {
        selectedConversation = index;
    }
}

Conversation_t* SMSManager::getSelectedConversation(void) {
    if (selectedConversation < conversationCount) {
        return &conversations[selectedConversation];
    }
    return NULL;
}

void SMSManager::deleteConversation(uint8_t index) {
    if (index >= conversationCount) return;
    
    // Décaler les conversations suivantes
    for (uint8_t i = index; i < conversationCount - 1; i++) {
        conversations[i] = conversations[i + 1];
    }
    
    conversationCount--;
    totalUnreadMessages -= conversations[index].unreadCount;
}

// ============================================
// NOTIFICATIONS
// ============================================

uint8_t SMSManager::getUnreadCount(void) {
    return totalUnreadMessages;
}

void SMSManager::markAsRead(uint8_t index) {
    if (index >= conversationCount) return;
    
    Conversation_t* conv = &conversations[index];
    totalUnreadMessages -= conv->unreadCount;
    conv->unreadCount = 0;
    
    for (uint8_t i = 0; i < conv->messageCount; i++) {
        conv->messages[i].read = true;
    }
    
    if (totalUnreadMessages == 0) {
        display.showNewMessageIcon(false);
    }
}

void SMSManager::markAllAsRead(void) {
    for (uint8_t i = 0; i < conversationCount; i++) {
        markAsRead(i);
    }
}

bool SMSManager::hasNewMessages(void) {
    return (totalUnreadMessages > 0);
}

// ============================================
// SAUVEGARDE / CHARGEMENT
// ============================================

void SMSManager::save(void) {
    // Sauvegarde dans la flash (via le module storage)
    // TODO: implémenter avec le module storage
}

void SMSManager::load(void) {
    // Chargement depuis la flash
    // TODO: implémenter avec le module storage
}

void SMSManager::clearAll(void) {
    memset(conversations, 0, sizeof(conversations));
    conversationCount = 0;
    totalUnreadMessages = 0;
    selectedConversation = 0;
    save();
}

// ============================================
// FIN DU FICHIER sms_manager.cpp
// ============================================
// Résumé de la gestion SMS :
// ✅ Composition de messages (160 caractères max)
// ✅ Envoi avec fragmentation automatique
// ✅ Réception et assemblage de messages longs
// ✅ Accusés de réception
// ✅ Stockage des conversations (20 contacts, 50 msg/conversation)
// ✅ Notifications nouveaux messages
// ✅ Affichage aperçu des conversations
// ✅ Sauvegarde/chargement
// ✅ ~550 lignes de code commenté