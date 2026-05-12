/**
 * ---------------------------------------------------------------------------
 * input_field.h - Champ de saisie de texte pour le Téléphone LoRa
 * ---------------------------------------------------------------------------
 * 
 * Ce widget gère un champ de saisie de texte avec :
 * - Curseur clignotant
 * - Affichage du texte saisi
 * - Indicateur de mode (abc/ABC/123)
 * - Caractère en cours de prévisualisation (multi-tap)
 * - Limite de caractères
 * - Compteur de caractères restants
 */

#ifndef INPUT_FIELD_H
#define INPUT_FIELD_H

#include "stm32f1xx_hal.h"
#include "config.h"

// ============================================
// CONFIGURATION DU CHAMP
// ============================================
#define INPUT_MAX_LENGTH        160     // Longueur max par défaut
#define INPUT_CURSOR_BLINK_MS   500     // Clignotement curseur (ms)
#define INPUT_PREVIEW_TIMEOUT_MS 800    // Timeout prévisualisation

// ============================================
// CLASSE INPUT FIELD
// ============================================
class InputField {
    
private:
    // ============================================
    // DONNÉES DU CHAMP
    // ============================================
    char text[INPUT_MAX_LENGTH + 1];    // Texte saisi (+1 pour '\0')
    uint8_t textLength;                  // Longueur actuelle
    uint8_t maxLength;                   // Longueur maximale
    uint8_t cursorPos;                   // Position du curseur
    
    // ============================================
    // POSITION ET TAILLE
    // ============================================
    uint8_t fieldX;                      // Position X
    uint8_t fieldY;                      // Position Y
    uint8_t fieldWidth;                  // Largeur en pixels
    uint8_t fieldHeight;                 // Hauteur en pixels
    
    // ============================================
    // ÉTAT DU CURSEUR
    // ============================================
    bool cursorVisible;                  // Curseur visible ?
    uint32_t lastCursorToggle;           // Dernier clignotement
    bool needsRedraw;                    // Redessiner ?
    
    // ============================================
    // PRÉVISUALISATION MULTI-TAP
    // ============================================
    char previewChar;                    // Caractère en prévisualisation
    uint32_t previewStartTime;           // Début prévisualisation
    bool previewActive;                  // Prévisualisation active ?
    
    // ============================================
    // MODE DE SAISIE
    // ============================================
    char modeIndicator[4];               // "abc", "ABC", "123"
    
    // ============================================
    // OPTIONS D'AFFICHAGE
    // ============================================
    bool showBorder;                     // Afficher la bordure ?
    bool showCounter;                    // Afficher le compteur ?
    bool showMode;                       // Afficher le mode ?
    bool isActive;                       // Champ actif ?
    
    // ============================================
    // SCROLL HORIZONTAL
    // ============================================
    uint8_t scrollOffset;                // Décalage pour texte long
    uint8_t visibleChars;                // Caractères visibles
    
    // ============================================
    // MÉTHODES PRIVÉES
    // ============================================
    
    // Dessine le curseur
    void drawCursor(void);
    
    // Dessine le texte visible
    void drawVisibleText(void);
    
    // Dessine le compteur de caractères
    void drawCounter(void);
    
    // Dessine l'indicateur de mode
    void drawModeIndicator(void);
    
    // Calcule le nombre de caractères visibles
    uint8_t calculateVisibleChars(void);
    
    // Ajuste le scroll pour que le curseur soit visible
    void adjustScroll(void);
    
public:
    // ============================================
    // CONSTRUCTEUR
    // ============================================
    InputField();
    
    // ============================================
    // INITIALISATION
    // ============================================
    void init(void);
    
    // ============================================
    // CONFIGURATION
    // ============================================
    
    // Définit la position et taille
    void setBounds(uint8_t x, uint8_t y, uint8_t width, uint8_t height);
    
    // Définit la longueur maximale
    void setMaxLength(uint8_t max);
    
    // Affiche/masque la bordure
    void showFieldBorder(bool show);
    
    // Affiche/masque le compteur
    void showCharCounter(bool show);
    
    // Affiche/masque le mode
    void showModeDisplay(bool show);
    
    // Définit le mode de saisie
    void setMode(const char* mode);
    
    // ============================================
    // ÉDITION DU TEXTE
    // ============================================
    
    // Ajoute un caractère à la position du curseur
    void addChar(char c);
    
    // Supprime le caractère avant le curseur
    void deleteChar(void);
    
    // Supprime le caractère après le curseur
    void deleteCharForward(void);
    
    // Efface tout le texte
    void clear(void);
    
    // Déplace le curseur à gauche
    void cursorLeft(void);
    
    // Déplace le curseur à droite
    void cursorRight(void);
    
    // Déplace le curseur au début
    void cursorHome(void);
    
    // Déplace le curseur à la fin
    void cursorEnd(void);
    
    // ============================================
    // PRÉVISUALISATION MULTI-TAP
    // ============================================
    
    // Affiche un caractère en prévisualisation
    void showPreview(char c);
    
    // Confirme le caractère prévisualisé
    void confirmPreview(void);
    
    // Annule la prévisualisation
    void cancelPreview(void);
    
    // ============================================
    // CONTENU
    // ============================================
    
    // Retourne le texte saisi
    const char* getText(void);
    
    // Retourne la longueur du texte
    uint8_t getLength(void);
    
    // Retourne le nombre de caractères restants
    uint8_t getRemainingChars(void);
    
    // Définit le texte (pré-remplissage)
    void setText(const char* newText);
    
    // ============================================
    // ÉTAT
    // ============================================
    
    // Active/désactive le champ
    void setActive(bool active);
    
    // Vérifie si le champ est actif
    bool isActiveField(void);
    
    // Vérifie si le champ est vide
    bool isEmpty(void);
    
    // Vérifie si le champ est plein
    bool isFull(void);
    
    // ============================================
    // MISE À JOUR ET AFFICHAGE
    // ============================================
    
    // Mise à jour périodique (curseur, prévisualisation)
    void update(void);
    
    // Dessine le champ complet
    void draw(void);
    
    // Force le redessin
    void forceRedraw(void);
};

#endif // INPUT_FIELD_H