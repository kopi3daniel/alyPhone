/**
 * ---------------------------------------------------------------------------
 * status_bar.h - Barre d'état du Téléphone LoRa
 * ---------------------------------------------------------------------------
 * 
 * Ce widget gère l'affichage de la barre d'état en haut de l'écran.
 * Elle affiche en permanence :
 * - La force du signal LoRa (icône + dBm)
 * - L'heure actuelle (format 24h)
 * - Le niveau de batterie (icône + pourcentage)
 * - Les icônes de notification (message, appel manqué, silencieux, torche)
 * - Le mode de fonctionnement (normal, relais)
 */

#ifndef STATUS_BAR_H
#define STATUS_BAR_H

#include "stm32f1xx_hal.h"
#include "config.h"

// ============================================
// DIMENSIONS DE LA BARRE D'ÉTAT
// ============================================
#define STATUSBAR_HEIGHT        8       // Hauteur en pixels
#define STATUSBAR_WIDTH         128     // Largeur (plein écran)

// ============================================
// POSITIONS DES ÉLÉMENTS
// ============================================
#define SIGNAL_ICON_X           0       // Icône signal (gauche)
#define SIGNAL_TEXT_X           10      // Texte dBm
#define TIME_X                  50      // Heure (centre)
#define BATTERY_ICON_X          95      // Icône batterie
#define BATTERY_TEXT_X          105     // Pourcentage batterie
#define NOTIF_START_X           28      // Début zone notifications
#define NOTIF_SPACING           8       // Espacement entre icônes

// ============================================
// CLASSE STATUS BAR
// ============================================
class StatusBar {
    
private:
    // ============================================
    // DONNÉES AFFICHÉES
    // ============================================
    
    // Signal
    int8_t signalRSSI;              // Force du signal (-120 à 0 dBm)
    uint8_t signalBars;             // Nombre de barres (0-4)
    
    // Heure
    uint8_t currentHour;            // Heure (0-23)
    uint8_t currentMinute;          // Minute (0-59)
    bool clockVisible;              // Horloge visible ?
    
    // Batterie
    uint8_t batteryPercent;         // Pourcentage (0-100)
    bool batteryCharging;           // En charge ?
    bool batteryLow;                // Batterie faible (< 15%) ?
    
    // Notifications
    bool hasNewMessage;             // Nouveau message ?
    bool hasMissedCall;             // Appel manqué ?
    bool silentMode;                // Mode silencieux ?
    bool torchOn;                   // Torche allumée ?
    bool isLocked;                  // Téléphone verrouillé ?
    
    // Réseau
    bool relayMode;                 // Mode relais actif ?
    bool networkConnected;          // Connecté au réseau ?
    
    // ============================================
    // ÉTAT INTERNE
    // ============================================
    bool needsRedraw;               // Doit être redessinée ?
    uint32_t lastUpdate;            // Dernière mise à jour
    uint32_t lastBlink;             // Dernier clignotement
    bool blinkState;                // État du clignotement
    
    // ============================================
    // ICÔNES BITMAP (8x8 pixels)
    // ============================================
    
    // Signal (0 à 4 barres)
    static const uint8_t icon_signal_0[8];
    static const uint8_t icon_signal_1[8];
    static const uint8_t icon_signal_2[8];
    static const uint8_t icon_signal_3[8];
    static const uint8_t icon_signal_4[8];
    
    // Batterie (états)
    static const uint8_t icon_battery_full[8];
    static const uint8_t icon_battery_75[8];
    static const uint8_t icon_battery_50[8];
    static const uint8_t icon_battery_25[8];
    static const uint8_t icon_battery_empty[8];
    static const uint8_t icon_battery_charge[8];
    
    // Notifications
    static const uint8_t icon_message[8];
    static const uint8_t icon_call_missed[8];
    static const uint8_t icon_silent[8];
    static const uint8_t icon_torch[8];
    static const uint8_t icon_lock[8];
    static const uint8_t icon_relay[8];
    
    // ============================================
    // MÉTHODES PRIVÉES
    // ============================================
    
    // Convertit le RSSI en nombre de barres
    uint8_t rssiToBars(int8_t rssi);
    
    // Sélectionne la bonne icône de signal
    const uint8_t* getSignalIcon(void);
    
    // Sélectionne la bonne icône de batterie
    const uint8_t* getBatteryIcon(void);
    
    // Dessine un élément de la barre
    void drawSignal(void);
    void drawClock(void);
    void drawBattery(void);
    void drawNotifications(void);
    
public:
    // ============================================
    // CONSTRUCTEUR
    // ============================================
    StatusBar();
    
    // ============================================
    // INITIALISATION
    // ============================================
    void init(void);
    
    // ============================================
    // MISE À JOUR
    // ============================================
    
    // Appelé périodiquement pour rafraîchir
    void update(void);
    
    // Force le redessin
    void forceRedraw(void);
    
    // ============================================
    // SETTERS (mise à jour des données)
    // ============================================
    
    void setSignal(int8_t rssi);
    void setTime(uint8_t hour, uint8_t minute);
    void setBattery(uint8_t percent, bool charging);
    void setNewMessage(bool has);
    void setMissedCall(bool has);
    void setSilentMode(bool silent);
    void setTorchOn(bool on);
    void setLocked(bool locked);
    void setRelayMode(bool relay);
    void setNetworkConnected(bool connected);
    
    // ============================================
    // GETTERS
    // ============================================
    
    int8_t getSignalRSSI(void);
    uint8_t getBatteryPercent(void);
    bool hasNewMessageIndicator(void);
    bool hasMissedCallIndicator(void);
    
    // ============================================
    // AFFICHAGE
    // ============================================
    
    // Dessine la barre complète (appelé par l'écran parent)
    void draw(void);
};

#endif // STATUS_BAR_H