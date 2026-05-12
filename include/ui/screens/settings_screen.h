/**
 * ---------------------------------------------------------------------------
 * settings_screen.h - Écran des paramètres du Téléphone LoRa
 * ---------------------------------------------------------------------------
 * 
 * Cet écran gère tous les réglages du téléphone :
 * - Son (volume, sonnerie, vibreur, mode silencieux)
 * - Écran (luminosité, timeout)
 * - Réseau (fréquence, puissance, ID)
 * - Sécurité (code PIN, chiffrement)
 * - Système (version, reset, à propos)
 * - Énergie (mode économie, statut batterie)
 */

#ifndef SETTINGS_SCREEN_H
#define SETTINGS_SCREEN_H

#include "stm32f1xx_hal.h"
#include "config.h"

// ============================================
// CATÉGORIES DE RÉGLAGES
// ============================================
typedef enum {
    SETTINGS_CATEGORY_SOUND,        // Son et vibrations
    SETTINGS_CATEGORY_DISPLAY,      // Affichage
    SETTINGS_CATEGORY_NETWORK,      // Réseau LoRa
    SETTINGS_CATEGORY_SECURITY,     // Sécurité
    SETTINGS_CATEGORY_POWER,        // Énergie
    SETTINGS_CATEGORY_SYSTEM,       // Système
    SETTINGS_CATEGORY_COUNT
} SettingsCategory_t;

// ============================================
// MODES DE L'ÉCRAN RÉGLAGES
// ============================================
typedef enum {
    SETTINGS_MODE_MAIN_MENU,        // Menu principal des catégories
    SETTINGS_MODE_SUB_MENU,         // Sous-menu d'une catégorie
    SETTINGS_MODE_SLIDER,           // Réglage par curseur
    SETTINGS_MODE_SELECT,           // Sélection dans une liste
    SETTINGS_MODE_PIN_ENTRY,        // Saisie du code PIN
    SETTINGS_MODE_CONFIRM           // Confirmation (reset, etc.)
} SettingsMode_t;

// ============================================
// OPTIONS DE CHAQUE CATÉGORIE
// ============================================
#define MAX_OPTIONS_PER_CATEGORY   8

typedef struct {
    const char* name;               // Nom de l'option
    uint8_t value;                  // Valeur actuelle
    uint8_t minValue;               // Valeur minimum
    uint8_t maxValue;               // Valeur maximum
    const char** choices;           // Choix possibles (pour SELECT)
    uint8_t choiceCount;            // Nombre de choix
} SettingOption_t;

// ============================================
// CLASSE SETTINGS SCREEN
// ============================================
class SettingsScreen {
    
private:
    // ============================================
    // ÉTAT DE L'ÉCRAN
    // ============================================
    SettingsMode_t mode;            // Mode actuel
    SettingsCategory_t category;    // Catégorie sélectionnée
    bool isActive;                  // Écran actif ?
    uint32_t lastUpdate;            // Dernière mise à jour
    
    // ============================================
    // NAVIGATION DANS LES MENUS
    // ============================================
    uint8_t selectedItem;           // Élément sélectionné
    uint8_t itemCount;              // Nombre d'éléments dans le menu
    uint8_t scrollOffset;           // Défilement
    uint8_t visibleCount;           // Nombre visible
    
    // ============================================
    // OPTIONS DE RÉGLAGE
    // ============================================
    SettingOption_t options[MAX_OPTIONS_PER_CATEGORY];
    uint8_t optionCount;
    
    // ============================================
    // VALEURS DES RÉGLAGES
    // ============================================
    
    // Son
    uint8_t ringVolume;             // Volume sonnerie (0-10)
    uint8_t ringTone;               // Sonnerie (0-9)
    bool vibrateEnabled;            // Vibreur activé ?
    bool silentMode;                // Mode silencieux ?
    
    // Écran
    uint8_t brightness;             // Luminosité (10-255)
    uint8_t screenTimeout;          // Extinction écran (10-300 sec)
    
    // Réseau
    uint8_t frequencyIndex;         // Index fréquence (0=868, 1=915, 2=433)
    uint8_t txPower;                // Puissance (2-20 dBm)
    uint16_t phoneId;               // ID du téléphone
    
    // Sécurité
    char pinCode[5];                // Code PIN (4 chiffres)
    bool lockEnabled;               // Verrouillage activé ?
    bool encryptionEnabled;         // Chiffrement activé ?
    
    // Énergie
    bool powerSavingEnabled;        // Mode économie ?
    uint8_t sleepTimeout;           // Délai veille (1-60 min)
    
    // ============================================
    // SAISIE PIN
    // ============================================
    char pinEntry[5];               // PIN en cours de saisie
    uint8_t pinEntryIndex;          // Position saisie
    bool pinConfirmMode;            // Mode confirmation (nouveau PIN)
    char pinNew[5];                 // Nouveau PIN temporaire
    
    // ============================================
    // MÉTHODES PRIVÉES
    // ============================================
    
    // Charge les réglages sauvegardés
    void loadSettings(void);
    
    // Sauvegarde les réglages
    void saveSettings(void);
    
    // Construit le menu pour une catégorie
    void buildCategoryMenu(SettingsCategory_t cat);
    
    // Dessin selon le mode
    void drawMainMenu(void);
    void drawSubMenu(void);
    void drawSlider(void);
    void drawSelectList(void);
    void drawPinEntry(void);
    void drawConfirm(void);
    
    // Dessine un élément de menu
    void drawMenuItem(uint8_t index, uint8_t y, bool selected);
    
    // Dessine un curseur de réglage
    void drawSliderBar(uint8_t y, uint8_t value, uint8_t maxValue);
    
    // Applique un réglage
    void applySetting(void);
    
public:
    // ============================================
    // CONSTRUCTEUR ET INITIALISATION
    // ============================================
    SettingsScreen();
    void init(void);
    
    // ============================================
    // CYCLE DE VIE
    // ============================================
    void onEnter(void);
    void onExit(void);
    void update(void);
    void draw(void);
    
    // ============================================
    // GESTION DES TOUCHES
    // ============================================
    uint8_t handleKeyPress(char key);
    
    // ============================================
    // ACCÈS AUX RÉGLAGES
    // ============================================
    uint8_t getVolume(void);
    uint8_t getBrightness(void);
    bool isSilentMode(void);
    bool isVibrateEnabled(void);
    uint8_t getFrequencyIndex(void);
    uint8_t getTxPower(void);
    bool isEncryptionEnabled(void);
    
    // ============================================
    // INFORMATIONS
    // ============================================
    bool isActiveScreen(void);
};

#endif // SETTINGS_SCREEN_H