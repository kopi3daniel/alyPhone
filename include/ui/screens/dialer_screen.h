/**
 * ---------------------------------------------------------------------------
 * dialer_screen.h - Écran de numérotation du Téléphone LoRa
 * ---------------------------------------------------------------------------
 * 
 * Cet écran gère la composition des numéros de téléphone.
 * Fonctionnalités :
 * - Affichage du numéro composé en temps réel
 * - Saisie des chiffres (0-9, *, #, +)
 * - Correction (effacer le dernier chiffre)
 * - Suggestion de contacts pendant la frappe
 * - Lancement d'appel (bouton VERT)
 * - Retour à l'accueil (bouton ROUGE)
 * - Affichage du contact si le numéro est reconnu
 */

#ifndef DIALER_SCREEN_H
#define DIALER_SCREEN_H

#include "stm32f1xx_hal.h"
#include "config.h"

// ============================================
// ÉTATS DU COMPOSEUR
// ============================================
typedef enum {
    DIALER_STATE_IDLE,          // Attente saisie
    DIALER_STATE_TYPING,        // Saisie en cours
    DIALER_STATE_SUGGESTING,    // Suggestions affichées
    DIALER_STATE_CALLING,       // Appel lancé
    DIALER_STATE_ERROR          // Erreur (numéro invalide)
} DialerState_t;

// ============================================
// NOMBRE MAX DE SUGGESTIONS
// ============================================
#define MAX_SUGGESTIONS     5       // Nombre max de suggestions affichées

// ============================================
// CLASSE DIALER SCREEN
// ============================================
class DialerScreen {
    
private:
    // ============================================
    // ÉTAT DU COMPOSEUR
    // ============================================
    DialerState_t state;            // État actuel
    bool isActive;                  // Écran actif ?
    uint32_t lastUpdate;            // Dernière mise à jour
    
    // ============================================
    // NUMÉRO EN COURS
    // ============================================
    char dialNumber[16];            // Numéro composé (max 15 chiffres + \0)
    uint8_t dialIndex;              // Position actuelle dans le numéro
    bool cursorVisible;             // Curseur clignotant visible ?
    uint32_t lastCursorToggle;      // Dernier clignotement du curseur
    
    // ============================================
    // SUGGESTIONS DE CONTACTS
    // ============================================
    struct Suggestion {
        char name[32];              // Nom du contact
        char number[16];            // Numéro du contact
        bool isFavorite;            // Contact favori ?
    };
    
    Suggestion suggestions[MAX_SUGGESTIONS];  // Liste des suggestions
    uint8_t suggestionCount;                  // Nombre de suggestions
    uint8_t selectedSuggestion;               // Suggestion sélectionnée
    
    // ============================================
    // INFORMATIONS DU CONTACT RECONNU
    // ============================================
    char recognizedName[32];        // Nom si le numéro complet est reconnu
    bool isRecognized;              // Numéro reconnu dans les contacts ?
    
    // ============================================
    // MÉTHODES PRIVÉES
    // ============================================
    
    // Dessine l'écran complet
    void draw(void);
    
    // Dessine la zone du numéro
    void drawNumber(void);
    
    // Dessine les suggestions
    void drawSuggestions(void);
    
    // Dessine le nom du contact reconnu
    void drawRecognizedName(void);
    
    // Dessine la barre d'instructions
    void drawInstructions(void);
    
    // Dessine le curseur clignotant
    void drawCursor(void);
    
    // Ajoute un chiffre au numéro
    bool addDigit(char digit);
    
    // Efface le dernier chiffre
    void deleteDigit(void);
    
    // Efface tout le numéro (appui long)
    void clearAll(void);
    
    // Cherche des suggestions de contacts
    void findSuggestions(void);
    
    // Vérifie si le numéro complet correspond à un contact
    void checkRecognizedNumber(void);
    
    // Formate le numéro pour l'affichage (espaces)
    void formatNumberForDisplay(char* output, const char* input);
    
public:
    // ============================================
    // CONSTRUCTEUR ET INITIALISATION
    // ============================================
    DialerScreen();
    void init(void);
    
    // ============================================
    // CYCLE DE VIE DE L'ÉCRAN
    // ============================================
    void onEnter(void);
    void onExit(void);
    void update(void);
    
    // ============================================
    // GESTION DES TOUCHES
    // ============================================
    
    // Traite une touche pressée
    // Retourne :
    //   0 = l'écran gère la touche
    //   1 = lancer l'appel (numéro dans getNumber())
    //   255 = retour à l'accueil
    uint8_t handleKeyPress(char key);
    
    // ============================================
    // INFORMATIONS
    // ============================================
    
    // Retourne le numéro composé
    const char* getNumber(void);
    
    // Retourne la longueur du numéro
    uint8_t getNumberLength(void);
    
    // Vérifie si un numéro est en cours de saisie
    bool hasNumber(void);
    
    // Retourne l'état actuel
    DialerState_t getState(void);
    
    // Vérifie si l'écran est actif
    bool isActiveScreen(void);
    
    // ============================================
    // ACTIONS EXTERNES
    // ============================================
    
    // Affiche une erreur (numéro invalide, pas de réseau...)
    void showError(const char* message);
    
    // Réinitialise le composeur
    void reset(void);
    
    // Pré-remplit un numéro (rappel depuis journal)
    void setNumber(const char* number);
};

#endif // DIALER_SCREEN_H