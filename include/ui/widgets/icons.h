/**
 * ---------------------------------------------------------------------------
 * icons.h - Bibliothèque d'icônes bitmap pour le Téléphone LoRa
 * ---------------------------------------------------------------------------
 * 
 * Ce fichier contient TOUTES les icônes utilisées dans l'interface
 * sous forme de bitmaps 8x8 et 16x16 pixels.
 * 
 * Organisation :
 * - Icônes de la barre d'état (8x8)
 * - Icônes de notification (8x8)
 * - Icônes du menu principal (16x16)
 * - Icônes d'action (16x16)
 * - Icônes diverses (8x8 et 16x16)
 * 
 * Chaque icône est un tableau d'octets où chaque bit
 * représente un pixel (1 = blanc, 0 = noir).
 */

#ifndef ICONS_H
#define ICONS_H

#include "stm32f1xx_hal.h"
#include "config.h"

class Icons {
    
public:
    // ============================================
    // DIMENSIONS DES ICÔNES
    // ============================================
    static const uint8_t ICON_SMALL  = 8;    // 8x8 pixels
    static const uint8_t ICON_MEDIUM = 16;   // 16x16 pixels
    static const uint8_t ICON_LARGE  = 32;   // 32x32 pixels
    
    // ============================================
    // ICÔNES 8x8 - SIGNAL LORA
    // ============================================
    static const uint8_t signal_none[8];
    static const uint8_t signal_low[8];
    static const uint8_t signal_medium[8];
    static const uint8_t signal_good[8];
    static const uint8_t signal_excellent[8];
    
    // ============================================
    // ICÔNES 8x8 - BATTERIE
    // ============================================
    static const uint8_t battery_full[8];
    static const uint8_t battery_75[8];
    static const uint8_t battery_50[8];
    static const uint8_t battery_25[8];
    static const uint8_t battery_empty[8];
    static const uint8_t battery_charging[8];
    
    // ============================================
    // ICÔNES 8x8 - NOTIFICATIONS
    // ============================================
    static const uint8_t notif_message[8];      // Enveloppe (SMS)
    static const uint8_t notif_call_missed[8];  // Appel manqué
    static const uint8_t notif_silent[8];       // Mode silencieux
    static const uint8_t notif_vibrate[8];      // Vibreur
    static const uint8_t notif_alarm[8];        // Alarme
    static const uint8_t notif_torch[8];        // Torche allumée
    static const uint8_t notif_lock[8];         // Cadenas
    static const uint8_t notif_relay[8];        // Mode relais
    
    // ============================================
    // ICÔNES 8x8 - ACTIONS
    // ============================================
    static const uint8_t action_call[8];        // Téléphone
    static const uint8_t action_end_call[8];    // Raccrocher
    static const uint8_t action_mute[8];        // Micro coupé
    static const uint8_t action_speaker[8];     // Haut-parleur
    static const uint8_t action_contacts[8];    // Personne
    static const uint8_t action_settings[8];    // Engrenage
    static const uint8_t action_search[8];      // Loupe
    static const uint8_t action_delete[8];      // Poubelle
    static const uint8_t action_edit[8];        // Crayon
    static const uint8_t action_add[8];         // Plus
    static const uint8_t action_check[8];       // Cocher
    static const uint8_t action_cross[8];       // Croix
    static const uint8_t action_arrow_up[8];    // Flèche haut
    static const uint8_t action_arrow_down[8];  // Flèche bas
    static const uint8_t action_arrow_left[8];  // Flèche gauche
    static const uint8_t action_arrow_right[8]; // Flèche droite
    static const uint8_t action_back[8];        // Retour
    static const uint8_t action_menu[8];        // Menu
    static const uint8_t action_power[8];       // Alimentation
    static const uint8_t action_info[8];        // Information
    
    // ============================================
    // ICÔNES 16x16 - MENU PRINCIPAL
    // ============================================
    static const uint8_t menu_calls[32];        // Journal d'appels
    static const uint8_t menu_messages[32];     // Messages
    static const uint8_t menu_contacts[32];     // Contacts
    static const uint8_t menu_settings[32];     // Réglages
    
    // ============================================
    // ICÔNES 16x16 - APPELS
    // ============================================
    static const uint8_t call_incoming[32];     // Appel entrant
    static const uint8_t call_outgoing[32];     // Appel sortant
    static const uint8_t call_missed[32];       // Appel manqué
    static const uint8_t call_active[32];       // En communication
    
    // ============================================
    // ICÔNES 16x16 - DIVERS
    // ============================================
    static const uint8_t icon_phone[32];        // Téléphone
    static const uint8_t icon_sms[32];          // SMS
    static const uint8_t icon_contact[32];      // Contact
    static const uint8_t icon_keypad[32];       // Clavier
    static const uint8_t icon_clock[32];        // Horloge
    static const uint8_t icon_shield[32];       // Sécurité
    static const uint8_t icon_network[32];      // Réseau
    static const uint8_t icon_bluetooth[32];    // Bluetooth
    static const uint8_t icon_gps[32];          // GPS
    
    // ============================================
    // MÉTHODES UTILITAIRES
    // ============================================
    
    // Retourne le bitmap d'une icône 8x8 par son nom
    static const uint8_t* getSmallIcon(const char* name);
    
    // Retourne le bitmap d'une icône 16x16 par son nom
    static const uint8_t* getMediumIcon(const char* name);
    
    // Retourne l'icône de signal correspondant au RSSI
    static const uint8_t* getSignalIcon(int8_t rssi);
    
    // Retourne l'icône de batterie correspondant au pourcentage
    static const uint8_t* getBatteryIcon(uint8_t percent, bool charging);
    
    // Retourne l'icône d'un type d'appel
    static const uint8_t* getCallTypeIcon(uint8_t callType);
};

#endif // ICONS_H