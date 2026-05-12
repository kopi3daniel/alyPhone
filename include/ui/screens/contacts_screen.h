/**
 * ---------------------------------------------------------------------------
 * contacts_screen.h - Écran du répertoire de contacts du Téléphone LoRa
 * ---------------------------------------------------------------------------
 * 
 * Cet écran gère l'affichage et la navigation dans le répertoire.
 * Fonctionnalités :
 * - Liste des contacts avec défilement
 * - Recherche rapide par nom
 * - Affichage détaillé d'un contact
 * - Ajout/Modification/Suppression de contact
 * - Appel direct depuis un contact
 * - Envoi de SMS depuis un contact
 * - Gestion des favoris
 */

#ifndef CONTACTS_SCREEN_H
#define CONTACTS_SCREEN_H

#include "stm32f1xx_hal.h"
#include "config.h"

// ============================================
// MODES DE L'ÉCRAN CONTACTS
// ============================================
typedef enum {
    CONTACTS_MODE_LIST,         // Liste des contacts
    CONTACTS_MODE_VIEW,         // Vue détaillée d'un contact
    CONTACTS_MODE_EDIT,         // Édition d'un contact
    CONTACTS_MODE_ADD,          // Ajout d'un nouveau contact
    CONTACTS_MODE_DELETE,       // Confirmation suppression
    CONTACTS_MODE_SEARCH        // Recherche par nom
} ContactsMode_t;

// ============================================
// CHAMP EN ÉDITION
// ============================================
typedef enum {
    EDIT_FIELD_NAME,            // Édition du nom
    EDIT_FIELD_NUMBER,          // Édition du numéro
    EDIT_FIELD_COUNT
} EditField_t;

// ============================================
// STRUCTURE D'UN CONTACT (COMPATIBLE AVEC PHONECONTACTS)
// ============================================
typedef struct {
    char name[32];              // Nom du contact
    char number[16];            // Numéro de téléphone
    bool isFavorite;            // Contact favori ?
    uint8_t index;              // Index dans la liste principale
} ContactInfo_t;

// ============================================
// NOMBRE MAX DE CONTACTS AFFICHABLES
// ============================================
#define MAX_CONTACTS_DISPLAY    100
#define CONTACTS_PER_PAGE       6       // Nombre visible sur l'écran

// ============================================
// CLASSE CONTACTS SCREEN
// ============================================
class ContactsScreen {
    
private:
    // ============================================
    // ÉTAT DE L'ÉCRAN
    // ============================================
    ContactsMode_t mode;            // Mode actuel
    bool isActive;                  // Écran actif ?
    uint32_t lastUpdate;            // Dernière mise à jour
    
    // ============================================
    // NAVIGATION DANS LA LISTE
    // ============================================
    ContactInfo_t contacts[MAX_CONTACTS_DISPLAY];  // Contacts chargés
    uint8_t contactCount;           // Nombre total de contacts
    uint8_t selectedIndex;          // Index sélectionné (0-based)
    uint8_t scrollOffset;           // Décalage de défilement
    uint8_t visibleCount;           // Nombre visible à l'écran
    
    // ============================================
    // CONTACT EN COURS D'ÉDITION
    // ============================================
    char editName[32];              // Nom en édition
    char editNumber[16];            // Numéro en édition
    uint8_t editNameIndex;          // Position curseur nom
    uint8_t editNumberIndex;        // Position curseur numéro
    EditField_t editField;          // Champ en cours d'édition
    bool editIsNew;                 // true = nouveau contact
    uint8_t editOriginalIndex;      // Index original (pour modification)
    
    // ============================================
    // RECHERCHE
    // ============================================
    char searchQuery[32];           // Texte de recherche
    uint8_t searchResults[MAX_CONTACTS_DISPLAY];  // Indices des résultats
    uint8_t searchCount;            // Nombre de résultats
    
    // ============================================
    // TOUCHE D'AIDE
    // ============================================
    char lastKeyPressed;            // Dernière touche (pour navigation rapide)
    uint32_t lastKeyTime;           // Temps de la dernière touche
    
    // ============================================
    // MÉTHODES PRIVÉES
    // ============================================
    
    // Charge les contacts depuis le stockage
    void loadContacts(void);
    
    // Sauvegarde les contacts
    void saveContacts(void);
    
    // Trie les contacts par ordre alphabétique
    void sortContacts(void);
    
    // Dessine selon le mode
    void drawListMode(void);
    void drawViewMode(void);
    void drawEditMode(void);
    void drawDeleteConfirm(void);
    void drawSearchMode(void);
    
    // Dessine un élément de la liste
    void drawContactItem(uint8_t index, uint8_t y, bool selected);
    
    // Dessine l'en-tête
    void drawHeader(const char* title);
    
    // Dessine les instructions en bas
    void drawListInstructions(void);
    void drawViewInstructions(void);
    void drawEditInstructions(void);
    
    // Navigation rapide par première lettre
    void quickNavigate(char key);
    
public:
    // ============================================
    // CONSTRUCTEUR ET INITIALISATION
    // ============================================
    ContactsScreen();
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
    
    // Traite une touche
    // Retourne :
    //   0 = l'écran gère
    //   1 = lancer appel (numéro dispo)
    //   2 = envoyer SMS
    //   255 = retour accueil
    uint8_t handleKeyPress(char key);
    
    // ============================================
    // ACTIONS SUR LES CONTACTS
    // ============================================
    
    // Ouvre le détail d'un contact
    void viewContact(uint8_t index);
    
    // Commence l'ajout d'un contact
    void addContact(void);
    
    // Commence l'édition d'un contact
    void editContact(uint8_t index);
    
    // Supprime un contact
    void deleteContact(uint8_t index);
    
    // Bascule l'état favori
    void toggleFavorite(uint8_t index);
    
    // Appelle le contact sélectionné
    const char* getSelectedNumber(void);
    const char* getSelectedName(void);
    
    // Recherche un contact
    void searchContacts(const char* query);
    
    // ============================================
    // INFORMATIONS
    // ============================================
    uint8_t getContactCount(void);
    bool isActiveScreen(void);
    ContactsMode_t getMode(void);
};

#endif // CONTACTS_SCREEN_H