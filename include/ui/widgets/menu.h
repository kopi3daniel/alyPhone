/**
 * ---------------------------------------------------------------------------
 * menu.h - Widget de menu pour le Téléphone LoRa
 * ---------------------------------------------------------------------------
 * 
 * Ce widget gère l'affichage et la navigation dans les menus.
 * Il est utilisé par tous les écrans qui ont besoin d'une liste
 * d'options à faire défiler et à sélectionner.
 * 
 * Fonctionnalités :
 * - Liste d'options avec défilement vertical
 * - Surbrillance de l'option sélectionnée
 * - Icônes optionnelles à gauche
 * - Valeurs/indicateurs à droite
 * - Barre de défilement
 * - Gestion des sous-menus
 */

#ifndef MENU_H
#define MENU_H

#include "stm32f1xx_hal.h"
#include "config.h"

// ============================================
// TYPES D'ÉLÉMENTS DE MENU
// ============================================
typedef enum {
    MENU_ITEM_NORMAL,           // Élément normal (texte simple)
    MENU_ITEM_TOGGLE,           // Élément avec interrupteur ON/OFF
    MENU_ITEM_SLIDER,           // Élément avec barre de valeur
    MENU_ITEM_SUBMENU,          // Élément menant à un sous-menu
    MENU_ITEM_ACTION,           // Élément qui déclenche une action
    MENU_ITEM_SEPARATOR         // Ligne de séparation
} MenuItemType_t;

// ============================================
// STRUCTURE D'UN ÉLÉMENT DE MENU
// ============================================
typedef struct {
    const char* label;          // Texte principal
    const char* sublabel;       // Texte secondaire (optionnel)
    const char* value;          // Valeur affichée à droite
    MenuItemType_t type;        // Type d'élément
    uint8_t iconIndex;          // Index de l'icône (0 = pas d'icône)
    bool enabled;               // Élément activé ?
    bool toggleState;           // État ON/OFF (pour TOGGLE)
    uint8_t sliderValue;        // Valeur du curseur (pour SLIDER)
    uint8_t sliderMax;          // Valeur max du curseur
    void (*action)(void);       // Fonction à exécuter (pour ACTION)
} MenuItem_t;

// ============================================
// CONFIGURATION DU MENU
// ============================================
#define MENU_MAX_ITEMS          20      // Nombre max d'éléments
#define MENU_VISIBLE_ITEMS      5       // Éléments visibles à l'écran
#define MENU_ITEM_HEIGHT        10      // Hauteur d'un élément (pixels)
#define MENU_SCROLLBAR_WIDTH    2       // Largeur barre de défilement

// ============================================
// CLASSE MENU
// ============================================
class Menu {
    
private:
    // ============================================
    // ÉLÉMENTS DU MENU
    // ============================================
    MenuItem_t items[MENU_MAX_ITEMS];   // Tableau des éléments
    uint8_t itemCount;                   // Nombre d'éléments
    uint8_t selectedIndex;               // Index sélectionné
    uint8_t scrollOffset;                // Décalage de défilement
    uint8_t visibleCount;                // Nombre visible
    
    // ============================================
    // CONFIGURATION VISUELLE
    // ============================================
    uint8_t menuX;                       // Position X du menu
    uint8_t menuY;                       // Position Y du début
    uint8_t menuWidth;                   // Largeur du menu
    uint8_t menuHeight;                  // Hauteur totale visible
    
    char title[32];                      // Titre du menu
    bool showTitle;                      // Afficher le titre ?
    bool showScrollbar;                  // Afficher la barre de défilement ?
    
    // ============================================
    // ÉTAT
    // ============================================
    bool isActive;                       // Menu actif ?
    bool needsRedraw;                    // Doit être redessiné ?
    
    // ============================================
    // MÉTHODES PRIVÉES
    // ============================================
    
    // Dessine un élément du menu
    void drawItem(uint8_t index, uint8_t y, bool selected);
    
    // Dessine la barre de titre
    void drawTitle(void);
    
    // Dessine la barre de défilement
    void drawScrollbar(void);
    
    // Dessine une icône pour un élément
    void drawItemIcon(uint8_t index, uint8_t x, uint8_t y);
    
    // Dessine la valeur d'un élément (droite)
    void drawItemValue(uint8_t index, uint8_t x, uint8_t y);
    
    // Dessine un interrupteur ON/OFF
    void drawToggle(uint8_t x, uint8_t y, bool state);
    
    // Dessine un curseur de valeur
    void drawSlider(uint8_t x, uint8_t y, uint8_t value, uint8_t max);
    
public:
    // ============================================
    // CONSTRUCTEUR ET INITIALISATION
    // ============================================
    Menu();
    void init(void);
    
    // ============================================
    // CONFIGURATION
    // ============================================
    
    // Définit la position et taille du menu
    void setBounds(uint8_t x, uint8_t y, uint8_t width, uint8_t height);
    
    // Définit le titre
    void setTitle(const char* menuTitle);
    
    // Affiche/masque le titre
    void showTitleBar(bool show);
    
    // Affiche/masque la barre de défilement
    void showScrollBar(bool show);
    
    // ============================================
    // GESTION DES ÉLÉMENTS
    // ============================================
    
    // Ajoute un élément simple
    void addItem(const char* label, MenuItemType_t type);
    
    // Ajoute un élément avec sous-texte
    void addItemWithSub(const char* label, const char* sublabel);
    
    // Ajoute un élément avec valeur
    void addItemWithValue(const char* label, const char* value);
    
    // Ajoute un élément toggle
    void addToggle(const char* label, bool initialState);
    
    // Ajoute un élément slider
    void addSlider(const char* label, uint8_t value, uint8_t max);
    
    // Ajoute un élément action
    void addAction(const char* label, void (*action)(void));
    
    // Ajoute un séparateur
    void addSeparator(void);
    
    // Supprime tous les éléments
    void clearAll(void);
    
    // Retourne le nombre d'éléments
    uint8_t getItemCount(void);
    
    // ============================================
    // NAVIGATION
    // ============================================
    
    // Déplace la sélection vers le haut
    void moveUp(void);
    
    // Déplace la sélection vers le bas
    void moveDown(void);
    
    // Sélectionne un élément par index
    void selectItem(uint8_t index);
    
    // Active l'élément sélectionné (exécute l'action si ACTION)
    void activateSelected(void);
    
    // Retourne l'index sélectionné
    uint8_t getSelectedIndex(void);
    
    // Retourne le type de l'élément sélectionné
    MenuItemType_t getSelectedType(void);
    
    // ============================================
    // MANIPULATION DES ÉLÉMENTS
    // ============================================
    
    // Active/désactive un élément
    void setItemEnabled(uint8_t index, bool enabled);
    
    // Modifie le label d'un élément
    void setItemLabel(uint8_t index, const char* label);
    
    // Modifie la valeur d'un élément
    void setItemValue(uint8_t index, const char* value);
    
    // Bascule un élément toggle
    void toggleItem(uint8_t index);
    
    // Modifie la valeur d'un slider
    void setSliderValue(uint8_t index, uint8_t value);
    
    // Retourne l'état d'un toggle
    bool getToggleState(uint8_t index);
    
    // Retourne la valeur d'un slider
    uint8_t getSliderValue(uint8_t index);
    
    // ============================================
    // AFFICHAGE
    // ============================================
    
    // Dessine le menu complet
    void draw(void);
    
    // Active/désactive le menu
    void setActive(bool active);
    
    // Force le redessin
    void forceRedraw(void);
    
    // Vérifie si le menu est actif
    bool isActiveMenu(void);
};

#endif // MENU_H