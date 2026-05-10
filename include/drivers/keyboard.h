/**
 * ---------------------------------------------------------------------------
 * keyboard.h - Gestion du clavier matriciel 4x6 pour Téléphone LoRa
 * ---------------------------------------------------------------------------
 * 
 * Ce fichier déclare la classe Keyboard qui gère :
 * - La lecture des touches physiques (matrice 6 lignes × 4 colonnes)
 * - L'anti-rebond pour éviter les fausses détections
 * - Le mode multi-tap pour saisir du texte comme un vieux Nokia
 *   (exemple : appuyer 1x sur '2' = 'a', 2x = 'b', 3x = 'c')
 * - Les différents modes de saisie : minuscules, majuscules, chiffres, symboles
 */

#ifndef KEYBOARD_H
#define KEYBOARD_H

// Inclusion de la HAL STM32 (Hardware Abstraction Layer)
// C'est la bibliothèque officielle STMicroelectronics pour piloter le matériel
#include "stm32f1xx_hal.h"

// Inclusion de notre fichier de configuration global
// Il contient toutes les définitions de broches (KEYPAD_ROW0_PIN, etc.)
#include "config.h"

// ============================================
// MODES DE SAISIE DISPONIBLES
// ============================================
// Cette énumération définit les différents modes du clavier
// Chaque mode change le comportement des touches pour la saisie
typedef enum {
    INPUT_MODE_LOWERCASE = 0,   // Mode minuscules : 'a', 'b', 'c'...
    INPUT_MODE_UPPERCASE,       // Mode majuscules : 'A', 'B', 'C'...
    INPUT_MODE_NUMBERS,         // Mode chiffres uniquement : '1', '2', '3'...
    INPUT_MODE_SYMBOLS          // Mode symboles : '.', ',', '!', '?'...
} InputMode_t;

// ============================================
// CLASSE PRINCIPALE : KEYBOARD
// ============================================
// Cette classe encapsule (regroupe) tout ce qui concerne le clavier
// Le mot-clé 'class' est comme un "plan" qui décrit l'objet clavier
class Keyboard {
    
// ============================================
// SECTION PRIVÉE (private)
// ============================================
// Tout ce qui est dans 'private' ne peut pas être utilisé
// depuis l'extérieur de la classe. C'est l'encapsulation :
// on cache les détails internes pour simplifier l'utilisation.
private:
    
    // --- PINS DU CLAVIER (tableaux) ---
    // On stocke les broches dans des tableaux pour pouvoir les parcourir
    // avec des boucles 'for' au lieu de répéter le code 24 fois
    
    // Tableau des ports GPIO pour les 6 LIGNES
    // Exemple : rowPorts[0] = GPIOB, rowPorts[1] = GPIOB, etc.
    GPIO_TypeDef* rowPorts[6];
    
    // Tableau des numéros de broches pour les 6 LIGNES
    // Exemple : rowPins[0] = GPIO_PIN_12, rowPins[1] = GPIO_PIN_13, etc.
    uint16_t rowPins[6];
    
    // Tableau des ports GPIO pour les 4 COLONNES
    GPIO_TypeDef* colPorts[4];
    
    // Tableau des numéros de broches pour les 4 COLONNES
    uint16_t colPins[4];
    
    // ============================================
    // LAYOUT DU CLAVIER (disposition des touches)
    // ============================================
    // Tableau à 2 dimensions [6 lignes][4 colonnes]
    // Chaque case contient le caractère de la touche correspondante
    // 
    // Disposition physique :
    // ┌─────┬─────┬─────┬─────┐
    // │ '1' │ '2' │ '3' │ 'A' │  ← Ligne 0
    // ├─────┼─────┼─────┼─────┤
    // │ '4' │ '5' │ '6' │ 'B' │  ← Ligne 1
    // ├─────┼─────┼─────┼─────┤
    // │ '7' │ '8' │ '9' │ 'C' │  ← Ligne 2
    // ├─────┼─────┼─────┼─────┤
    // │ '*' │ '0' │ '#' │ 'D' │  ← Ligne 3
    // ├─────┼─────┼─────┼─────┤
    // │ 'E' │ 'F' │ 'G' │ 'H' │  ← Ligne 4
    // ├─────┼─────┼─────┼─────┤
    // │ 'I' │ 'J' │ 'K' │ 'L' │  ← Ligne 5
    // └─────┴─────┴─────┴─────┘
    //
    // Signification des touches spéciales :
    // A = Bouton APPEL (vert)    B = Bouton RETOUR (rouge)
    // C = Contacts               D = Messages
    // E,F,G,H,I,J,K,L = Touches programmables
    const char keyLayout[6][4] = {
        {'1', '2', '3', 'A'},
        {'4', '5', '6', 'B'},
        {'7', '8', '9', 'C'},
        {'*', '0', '#', 'D'},
        {'E', 'F', 'G', 'H'},
        {'I', 'J', 'K', 'L'}
    };
    
    // ============================================
    // TABLE DE MAPPAGE MULTI-TAP (T9)
    // ============================================
    // Pour chaque touche numérique (0-9), on définit 
    // les caractères accessibles selon le mode.
    //
    // Structure du tableau :
    // t9Map[numéro_touche][mode][index_du_caractère]
    //
    // Exemple pour la touche '2' :
    // t9Map[2][LOWERCASE] = {'a', 'b', 'c'}   → 1 appui='a', 2='b', 3='c'
    // t9Map[2][UPPERCASE] = {'A', 'B', 'C'}   → 1 appui='A', 2='B', 3='C'
    // t9Map[2][NUMBERS]   = {'2'}             → la touche donne juste '2'
    // t9Map[2][SYMBOLS]   = {'à', 'â', 'æ'}   → caractères spéciaux
    
    // On définit d'abord une structure pour organiser les caractères
    struct KeyMapping {
        const char* lowercase;   // Caractères en mode minuscule
        const char* uppercase;   // Caractères en mode majuscule  
        const char* numbers;     // Caractères en mode chiffres
        const char* symbols;     // Caractères en mode symboles
        uint8_t count_lower;     // Nombre de caractères minuscules
        uint8_t count_upper;     // Nombre de caractères majuscules
        uint8_t count_num;       // Nombre de chiffres
        uint8_t count_sym;       // Nombre de symboles
    };
    
    // Table complète pour les 10 touches numériques (0 à 9)
    KeyMapping keyMap[10];
    
    // ============================================
    // ÉTAT DU MULTI-TAP (gestion des appuis multiples)
    // ============================================
    // Ces variables gardent en mémoire l'état du multi-tap
    
    uint32_t lastKeyTime;       // Horodatage du dernier appui (en millisecondes)
                                // Permet de savoir si l'utilisateur appuie vite
                                // (pour continuer le multi-tap) ou lentement
                                // (pour valider le caractère)
    
    char lastKey;               // Dernière touche pressée
                                // Si la même touche est pressée rapidement,
                                // on continue le multi-tap (2→a, 22→b, 222→c)
                                // Si une touche différente est pressée,
                                // on valide le caractère précédent
    
    uint8_t tapCount;           // Nombre d'appuis consécutifs sur la même touche
                                // Exemple : 1='a', 2='b', 3='c'
                                // Se réinitialise après le timeout
    
    // Constante : temps maximum entre deux appuis (en millisecondes) 
    // pour être considéré comme un multi-tap
    // 800ms = 0.8 seconde, c'est le standard des vieux téléphones Nokia
    static const uint32_t TAP_TIMEOUT_MS = 800;
    
    // ============================================
    // MODE DE SAISIE ACTUEL
    // ============================================
    InputMode_t currentMode;    // Mode actuel : LOWERCASE, UPPERCASE, NUMBERS, SYMBOLS
    bool capsLock;              // Verrouillage majuscule activé ?
                                // Si true : reste en majuscules même après un caractère
                                // Si false : revient en minuscules après un caractère
    
    // ============================================
    // MÉTHODES PRIVÉES (fonctions internes)
    // ============================================
    // Ces fonctions ne sont utilisées qu'à l'intérieur de la classe
    // Elles aident à organiser le code
    
    // Initialise la table de mapping multi-tap pour une touche spécifique
    // Paramètres :
    //   digit : le chiffre de la touche (0-9)
    //   lower : chaîne de caractères minuscules
    //   upper : chaîne de caractères majuscules
    //   num   : chaîne de caractères chiffres
    //   sym   : chaîne de caractères symboles
    void initKeyMap(uint8_t digit, const char* lower, const char* upper, 
                   const char* num, const char* sym);
    
    // Obtient un caractère selon la touche, le mode et le nombre d'appuis
    // Paramètres :
    //   key     : la touche pressée (ex: '2')
    //   tapIdx  : le nombre d'appuis (0=1er appui, 1=2ème, etc.)
    // Retourne : le caractère correspondant
    char getCharFromTap(char key, uint8_t tapIdx);
    
    // Réinitialise l'état du multi-tap (remet tout à zéro)
    void resetMultiTapState(void);
    
public:  // ← Tout ce qui suit est PUBLIC (utilisable depuis l'extérieur)
    
    // ============================================
    // CONSTRUCTEUR
    // ============================================
    // Le constructeur est appelé automatiquement quand on crée l'objet
    // Il initialise toutes les variables de la classe
    Keyboard();
    
    // ============================================
    // MÉTHODE D'INITIALISATION
    // ============================================
    // Configure les broches GPIO en entrée/sortie
    // Doit être appelée une fois au démarrage, avant d'utiliser le clavier
    void init(void);
    
    // ============================================
    // SCAN DU CLAVIER
    // ============================================
    // Parcourt la matrice pour détecter quelle touche est pressée
    // 
    // Fonctionnement :
    // 1. Active une ligne à la fois (met la broche à 0)
    // 2. Lit les 4 colonnes
    // 3. Si une colonne est à 0, la touche à l'intersection est pressée
    // 4. Passe à la ligne suivante
    //
    // Retourne : le caractère de la touche pressée, ou 0 si aucune touche
    char scanKey(void);
    
    // ============================================
    // GESTION MULTI-TAP
    // ============================================
    // Fonction principale de saisie multi-tap
    // À appeler quand une touche est pressée
    // 
    // Paramètre : key - la touche pressée (ex: '2')
    // Retourne : le caractère à afficher en prévisualisation
    //            (peut changer si l'utilisateur appuie plusieurs fois)
    char multiTapInput(char key);
    
    // Confirme le caractère après un timeout (l'utilisateur a fini d'appuyer)
    // Retourne : le caractère final validé
    char confirmMultiTap(void);
    
    // Vérifie si le timeout multi-tap est dépassé
    // À appeler régulièrement dans la boucle principale
    void checkMultiTapTimeout(void);
    
    // ============================================
    // GESTION DES MODES
    // ============================================
    // Bascule entre les modes : LOWERCASE → UPPERCASE → NUMBERS → LOWERCASE
    void toggleMode(void);
    
    // Active/désactive le verrouillage majuscule
    void toggleShift(void);
    
    // Définit un mode spécifique
    void setMode(InputMode_t mode);
    
    // Retourne le mode actuel
    InputMode_t getMode(void);
    
    // Retourne si le verrouillage majuscule est actif
    bool isShiftActive(void);
    
    // ============================================
    // TOUCHES SPÉCIALES
    // ============================================
    // Vérifie si une touche spéciale est pressée
    bool isCallPressed(void);       // Bouton VERT (Appeler/Décrocher)
    bool isEndPressed(void);        // Bouton ROUGE (Raccrocher)
    bool isUpPressed(void);         // Navigation haut (touche '2' en mode menu)
    bool isDownPressed(void);       // Navigation bas (touche '8' en mode menu)
};

#endif // KEYBOARD_H