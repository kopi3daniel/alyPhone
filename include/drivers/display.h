/**
 * ---------------------------------------------------------------------------
 * display.h - Gestion de l'écran OLED 1.3" 128x64 pour Téléphone LoRa
 * ---------------------------------------------------------------------------
 * 
 * Ce fichier déclare TOUT ce qui concerne l'affichage :
 * - Initialisation de l'OLED SSD1306 en I2C
 * - Barre d'état (signal, batterie, heure, notifications)
 * - Écrans complets (accueil, appel, SMS, contacts, réglages)
 * - Widgets (menus, dialogues, barre de progression)
 * - Icônes bitmap
 * - Gestion de l'alimentation écran
 */

#ifndef DISPLAY_H
#define DISPLAY_H

// ============================================
// INCLUDES
// ============================================
#include "stm32f1xx_hal.h"      // Bibliothèque HAL STM32
#include "config.h"              // Notre configuration globale

// Bibliothèques Adafruit pour l'OLED
#include <Adafruit_GFX.h>        // Fonctions graphiques de base
#include <Adafruit_SSD1306.h>    // Driver spécifique SSD1306

// ============================================
// TYPES D'ÉCRANS DISPONIBLES
// ============================================
// Cette énumération liste tous les écrans que le téléphone peut afficher
// Chaque écran a un comportement et une interface différente
typedef enum {
    SCREEN_HOME,            // Écran d'accueil (horloge + icônes)
    SCREEN_DIALER,          // Composeur numérique (saisie du numéro)
    SCREEN_CALL_ACTIVE,     // Appel en cours (durée, options)
    SCREEN_INCOMING_CALL,   // Appel entrant (qui appelle ?)
    SCREEN_CALL_ENDED,      // Appel terminé (résumé)
    SCREEN_MESSAGE_EDITOR,  // Éditeur de SMS (saisie texte)
    SCREEN_MESSAGE_LIST,    // Liste des conversations
    SCREEN_CONTACTS_LIST,   // Liste des contacts
    SCREEN_CONTACT_VIEW,    // Détail d'un contact
    SCREEN_CONTACT_EDIT,    // Édition d'un contact
    SCREEN_SETTINGS_MENU,   // Menu des réglages
    SCREEN_CALL_LOG,        // Journal d'appels
    SCREEN_LOCK             // Écran de verrouillage
} ScreenType_t;

// ============================================
// STRUCTURE POUR UNE ICÔNE BITMAP
// ============================================
// Regroupe le bitmap et ses dimensions pour faciliter l'affichage
typedef struct {
    const uint8_t* bitmap;  // Pointeur vers le tableau de pixels
    uint8_t width;          // Largeur en pixels
    uint8_t height;         // Hauteur en pixels
} Icon_t;

// ============================================
// CLASSE DISPLAY
// ============================================
class Display {
    
private:
    // ============================================
    // OBJETS INTERNES
    // ============================================
    Adafruit_SSD1306 oled;          // Objet écran OLED de la bibliothèque Adafruit
    I2C_HandleTypeDef* hi2c;        // Pointeur vers le handle I2C du STM32
    
    // ============================================
    // ÉTAT ACTUEL DE L'ÉCRAN
    // ============================================
    ScreenType_t currentScreen;     // Quel écran est actuellement affiché
    bool screenOn;                  // true = allumé, false = en veille
    uint8_t brightness;             // Luminosité actuelle (0-255)
    
    // ============================================
    // DIMENSIONS CONSTANTES DE L'ÉCRAN
    // ============================================
    static const uint8_t W = 128;   // Largeur totale en pixels
    static const uint8_t H = 64;    // Hauteur totale en pixels
    
    // Zones de l'écran
    static const uint8_t STATUS_Y = 0;       // Barre d'état (tout en haut)
    static const uint8_t STATUS_H = 8;       // Hauteur de la barre d'état
    static const uint8_t TITLE_Y = 10;       // Barre de titre
    static const uint8_t CONTENT_Y = 20;     // Zone de contenu principal
    static const uint8_t BOTTOM_Y = 54;      // Barre du bas (touches programmables)
    
    // ============================================
    // BITMAPS DES ICÔNES (tableaux de 8 octets = 8x8 pixels)
    // ============================================
    
    // Signal LoRa (5 niveaux : 0, 1, 2, 3, 4 barres)
    static const uint8_t signal_0[8];
    static const uint8_t signal_1[8];
    static const uint8_t signal_2[8];
    static const uint8_t signal_3[8];
    static const uint8_t signal_4[8];
    
    // Batterie (6 états : pleine, 75%, 50%, 25%, vide, charge)
    static const uint8_t battery_full[8];
    static const uint8_t battery_75[8];
    static const uint8_t battery_50[8];
    static const uint8_t battery_25[8];
    static const uint8_t battery_empty[8];
    static const uint8_t battery_charge[8];
    
    // Notifications et statuts
    static const uint8_t icon_message[8];       // Nouveau message (enveloppe)
    static const uint8_t icon_call_missed[8];   // Appel manqué
    static const uint8_t icon_torch[8];         // Lampe torche active
    static const uint8_t icon_lock[8];          // Cadenas (verrouillé)
    static const uint8_t icon_silent[8];        // Mode silencieux
    static const uint8_t icon_mute[8];          // Micro coupé
    static const uint8_t icon_speaker[8];       // Haut-parleur actif
    
    // ============================================
    // MÉTHODES PRIVÉES (internes à la classe)
    // ============================================
    
    // Dessine une icône bitmap à la position (x, y)
    void drawIcon(uint8_t x, uint8_t y, const uint8_t* bitmap, uint8_t w, uint8_t h);
    
    // Dessine du texte centré horizontalement
    void drawCenteredText(uint8_t y, const char* text, uint8_t size);
    
    // Affiche l'écran de démarrage (logo)
    void showSplashScreen(void);
    
    // Retourne l'icône de signal correspondant au RSSI
    const uint8_t* getSignalIcon(int8_t rssi);
    
    // Retourne l'icône de batterie correspondant au pourcentage
    const uint8_t* getBatteryIcon(uint8_t percent, bool charging);
    
public:
    // ============================================
    // CONSTRUCTEUR ET INITIALISATION
    // ============================================
    
    // Constructeur : initialise l'objet avec les dimensions de l'écran
    Display();
    
    // Initialisation du matériel I2C et de l'OLED
    // Paramètre : pointeur vers le handle I2C configuré par STM32Cube
    void init(I2C_HandleTypeDef* i2cHandle);
    
    // ============================================
    // CONTRÔLE DE L'ÉCRAN (allumage/extinction/luminosité)
    // ============================================
    
    // Allume l'écran (sort de veille)
    void powerOn(void);
    
    // Éteint l'écran (économie d'énergie)
    void powerOff(void);
    
    // Règle la luminosité (0 = éteint, 255 = maximum)
    void setBrightness(uint8_t level);
    
    // Efface tout l'écran (met tous les pixels à noir)
    void clear(void);
    
    // Rafraîchit l'affichage (envoie le buffer à l'écran)
    void refresh(void);
    
    // ============================================
    // BARRE D'ÉTAT (8 pixels en haut)
    // ============================================
    
    // Met à jour l'icône de signal selon la valeur RSSI
    // rssi : force du signal en dBm (ex: -85)
    void updateSignal(int8_t rssi);
    
    // Met à jour l'icône de batterie
    // percent : pourcentage restant (0-100)
    // charging : true si en charge
    void updateBattery(uint8_t percent, bool charging);
    
    // Affiche l'heure dans la barre d'état
    void updateTime(uint8_t hour, uint8_t minute);
    
    // Affiche/masque l'icône de notification
    void showMissedCallIcon(bool show);
    void showNewMessageIcon(bool show);
    void showSilentIcon(bool show);
    void showTorchIcon(bool show);
    
    // ============================================
    // ÉCRAN D'ACCUEIL
    // ============================================
    
    // Affiche l'écran d'accueil principal
    void showHomeScreen(void);
    
    // Affiche le menu d'accueil (4 icônes)
    // items : tableau des noms des options
    // count : nombre d'options
    // selected : index de l'option sélectionnée (0 = première)
    void showHomeMenu(const char* items[], uint8_t count, uint8_t selected);
    
    // ============================================
    // ÉCRAN COMPOSEUR (numérotation)
    // ============================================
    
    // Affiche le numéro en cours de composition
    void showDialerScreen(const char* number);
    
    // Affiche les suggestions de contacts pendant la frappe
    void showDialerSuggestions(const char* suggestions[], uint8_t count);
    
    // ============================================
    // ÉCRAN APPEL
    // ============================================
    
    // Appel sortant (on appelle quelqu'un)
    void showOutgoingCall(const char* name, const char* number);
    
    // Appel entrant (quelqu'un nous appelle)
    void showIncomingCall(const char* name, const char* number);
    
    // Appel en cours (communication active)
    // duration_sec : durée en secondes depuis le début
    // muted : true si le micro est coupé
    void showCallActive(const char* name, uint32_t duration_sec, bool muted);
    
    // Appel terminé (récapitulatif)
    void showCallEnded(const char* name, uint32_t duration_sec);
    
    // Met à jour la durée affichée pendant l'appel
    void updateCallDuration(uint32_t duration_sec);
    
    // ============================================
    // ÉCRAN MESSAGES (SMS)
    // ============================================
    
    // Éditeur de message
    // text : texte déjà saisi
    // mode : mode de saisie ("abc", "ABC", "123")
    void showMessageEditor(const char* text, const char* mode);
    
    // Affiche un caractère en prévisualisation (multi-tap)
    void showMessagePreview(char currentChar);
    
    // Liste des conversations
    // contacts : noms des correspondants
    // previews : aperçu du dernier message
    // count : nombre de conversations
    // selected : index sélectionné
    void showMessageList(const char* contacts[], const char* previews[], 
                        uint8_t count, uint8_t selected);
    
    // Confirmation d'envoi
    void showMessageSent(bool success);
    
    // ============================================
    // ÉCRAN CONTACTS
    // ============================================
    
    // Liste des contacts
    void showContactsList(const char* names[], uint8_t count, uint8_t selected);
    
    // Détail d'un contact
    void showContactDetails(const char* name, const char* number, bool favorite);
    
    // Éditeur de contact (ajout/modification)
    // field : 0 = édition du nom, 1 = édition du numéro
    void showContactEditor(const char* name, const char* number, uint8_t field);
    
    // ============================================
    // ÉCRAN RÉGLAGES
    // ============================================
    
    // Menu des réglages
    void showSettingsMenu(const char* items[], uint8_t count, uint8_t selected);
    
    // Option avec valeur
    void showSettingOption(const char* title, const char* value);
    
    // Option avec curseur (ex: volume, luminosité)
    void showSettingSlider(const char* title, uint8_t value, uint8_t max);
    
    // Saisie du code PIN
    void showPinInput(uint8_t digits);
    
    // Erreur de code PIN
    void showPinError(void);
    
    // ============================================
    // BOÎTES DE DIALOGUE
    // ============================================
    
    // Alerte simple
    void showAlert(const char* title, const char* message);
    
    // Confirmation Oui/Non
    void showConfirm(const char* title, const char* message);
    
    // Barre de progression
    void showProgress(const char* message, uint8_t percent);
    
    // Alerte batterie faible
    void showLowBattery(uint8_t percent);
    
    // ============================================
    // FONCTIONS DE DESSIN BAS NIVEAU
    // ============================================
    
    // Dessine du texte normal
    void drawText(uint8_t x, uint8_t y, const char* text, uint8_t size);
    
    // Dessine du texte inversé (fond blanc, texte noir)
    void drawInvertedText(uint8_t x, uint8_t y, const char* text, uint8_t size);
    
    // Dessine une ligne
    void drawLine(uint8_t x1, uint8_t y1, uint8_t x2, uint8_t y2);
    
    // Dessine un rectangle (plein ou vide)
    void drawRect(uint8_t x, uint8_t y, uint8_t w, uint8_t h, bool filled);
    
    // Dessine une barre de progression
    void drawProgressBar(uint8_t x, uint8_t y, uint8_t w, uint8_t h, uint8_t percent);
    
    // ============================================
    // GETTERS / SETTERS
    // ============================================
    
    // Retourne l'écran actuellement affiché
    ScreenType_t getCurrentScreen(void);
    
    // Change l'écran actuel
    void setScreen(ScreenType_t screen);
    
    // Vérifie si l'écran est allumé
    bool isScreenOn(void);
};

#endif // DISPLAY_H