/**
 * ---------------------------------------------------------------------------
 * home_screen.h - Écran d'accueil du Téléphone LoRa
 * ---------------------------------------------------------------------------
 * 
 * Cet écran est la page principale affichée quand le téléphone est allumé.
 * Il montre :
 * - L'horloge en grand
 * - La date
 * - Les icônes de menu principal (Appels, SMS, Contacts, Réglages)
 * - Les notifications (messages non lus, appels manqués)
 * - Le niveau de batterie
 * - La force du signal LoRa
 */

#ifndef HOME_SCREEN_H
#define HOME_SCREEN_H

#include "stm32f1xx_hal.h"
#include "config.h"

// ============================================
// ÉLÉMENTS DU MENU D'ACCUEIL
// ============================================
typedef enum {
    HOME_MENU_CALLS,        // Journal d'appels
    HOME_MENU_MESSAGES,     // Messages SMS
    HOME_MENU_CONTACTS,     // Répertoire
    HOME_MENU_SETTINGS,     // Paramètres
    HOME_MENU_COUNT         // Nombre total d'éléments (4)
} HomeMenuItem_t;

// ============================================
// CLASSE HOME SCREEN
// ============================================
class HomeScreen {
    
private:
    // ============================================
    // ÉTAT DE L'ÉCRAN
    // ============================================
    HomeMenuItem_t selectedItem;    // Élément sélectionné
    bool isActive;                  // Écran actif ?
    uint32_t lastUpdate;            // Dernière mise à jour
    
    // ============================================
    // DONNÉES AFFICHÉES
    // ============================================
    uint8_t currentHour;            // Heure actuelle
    uint8_t currentMinute;          // Minute actuelle
    uint8_t currentDay;             // Jour
    uint8_t currentMonth;           // Mois
    char    dayName[4];             // Nom du jour (Lun, Mar...)
    
    int8_t  signalRSSI;             // Force du signal (dBm)
    uint8_t batteryPercent;         // Pourcentage batterie
    bool    batteryCharging;        // En charge ?
    
    uint8_t unreadMessages;         // Messages non lus
    uint8_t missedCalls;            // Appels manqués
    bool    silentMode;             // Mode silencieux
    bool    torchOn;                // Torche allumée
    
    // ============================================
    // COORDONNÉES DES ICÔNES
    // ============================================
    static const uint8_t ICON_SIZE = 16;      // Taille des icônes
    static const uint8_t ICON_SPACING = 8;    // Espacement
    
    // Positions des 4 icônes du menu
    struct IconPosition {
        uint8_t x;
        uint8_t y;
    };
    
    IconPosition iconPositions[4];
    
    // ============================================
    // BITMAPS DES ICÔNES DU MENU
    // ============================================
    
    // Icône Appels (combiné téléphonique)
    static const uint8_t icon_calls[16];
    
    // Icône Messages (bulle de dialogue)
    static const uint8_t icon_messages[16];
    
    // Icône Contacts (silhouette)
    static const uint8_t icon_contacts[16];
    
    // Icône Réglages (engrenage)
    static const uint8_t icon_settings[16];
    
    // ============================================
    // MÉTHODES PRIVÉES
    // ============================================
    
    // Dessine l'arrière-plan
    void drawBackground(void);
    
    // Dessine l'horloge
    void drawClock(void);
    
    // Dessine la date
    void drawDate(void);
    
    // Dessine les icônes du menu
    void drawMenuIcons(void);
    
    // Dessine une icône avec son étiquette
    void drawMenuIcon(uint8_t index, const uint8_t* bitmap, const char* label);
    
    // Surligne l'icône sélectionnée
    void highlightSelected(void);
    
    // Dessine les badges de notification
    void drawNotificationBadges(void);
    
    // Dessine un badge circulaire avec un nombre
    void drawBadge(uint8_t x, uint8_t y, uint8_t count);
    
    // Met à jour l'horloge interne
    void updateClock(void);
    
    // Convertit un numéro de mois en nom
    const char* getMonthName(uint8_t month);
    
    // Tableau des noms de jours
    static const char* dayNames[7];
    
public:
    // ============================================
    // CONSTRUCTEUR ET INITIALISATION
    // ============================================
    HomeScreen();
    void init(void);
    
    // ============================================
    // CYCLE DE VIE DE L'ÉCRAN
    // ============================================
    
    // Appelé quand l'écran devient actif
    void onEnter(void);
    
    // Appelé quand l'écran n'est plus actif
    void onExit(void);
    
    // Mise à jour périodique (appelé dans la boucle)
    void update(void);
    
    // Dessine tout l'écran
    void draw(void);
    
    // ============================================
    // GESTION DES TOUCHES
    // ============================================
    
    // Touche pressée : retourne l'action à effectuer
    // Retourne 0 si l'écran gère la touche lui-même
    // Retourne un code d'action sinon
    uint8_t handleKeyPress(char key);
    
    // Navigation
    void moveSelectionLeft(void);
    void moveSelectionRight(void);
    void moveSelectionUp(void);
    void moveSelectionDown(void);
    void selectItem(void);
    
    // ============================================
    // MISE À JOUR DES DONNÉES
    // ============================================
    
    // Met à jour le signal
    void setSignal(int8_t rssi);
    
    // Met à jour la batterie
    void setBattery(uint8_t percent, bool charging);
    
    // Met à jour l'heure
    void setTime(uint8_t hour, uint8_t minute);
    
    // Met à jour la date
    void setDate(uint8_t day, uint8_t month, const char* dayName);
    
    // Définit le nombre de messages non lus
    void setUnreadMessages(uint8_t count);
    
    // Définit le nombre d'appels manqués
    void setMissedCalls(uint8_t count);
    
    // Active/désactive le mode silencieux
    void setSilentMode(bool silent);
    
    // Active/désactive l'icône torche
    void setTorchOn(bool on);
    
    // ============================================
    // INFORMATIONS
    // ============================================
    
    // Retourne l'élément sélectionné
    HomeMenuItem_t getSelectedItem(void);
    
    // Vérifie si l'écran est actif
    bool isActiveScreen(void);
};

#endif // HOME_SCREEN_H