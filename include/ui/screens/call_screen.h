/**
 * ---------------------------------------------------------------------------
 * call_screen.h - Écran d'appel en cours du Téléphone LoRa
 * ---------------------------------------------------------------------------
 * 
 * Cet écran gère l'affichage pendant un appel téléphonique.
 * Il montre :
 * - Le nom et numéro du correspondant
 * - La durée de l'appel en temps réel
 * - L'état de l'appel (sonnerie, connecté, terminé)
 * - Les options : muet, haut-parleur, raccrocher
 * - La qualité du signal pendant l'appel
 */

#ifndef CALL_SCREEN_H
#define CALL_SCREEN_H

#include "stm32f1xx_hal.h"
#include "config.h"

// ============================================
// TYPES D'ÉCRAN D'APPEL
// ============================================
typedef enum {
    CALL_SCREEN_OUTGOING,       // Appel sortant (sonnerie)
    CALL_SCREEN_INCOMING,       // Appel entrant (sonnerie)
    CALL_SCREEN_ACTIVE,         // Communication en cours
    CALL_SCREEN_ENDED,          // Appel terminé
    CALL_SCREEN_REJECTED,       // Appel refusé
    CALL_SCREEN_MISSED,         // Appel manqué
    CALL_SCREEN_BUSY            // Correspondant occupé
} CallScreenType_t;

// ============================================
// OPTIONS PENDANT L'APPEL
// ============================================
typedef enum {
    CALL_OPTION_MUTE,           // Couper/activer le micro
    CALL_OPTION_SPEAKER,        // Haut-parleur
    CALL_OPTION_HOLD,           // Mettre en attente
    CALL_OPTION_END,            // Raccrocher
    CALL_OPTION_ANSWER,         // Décrocher (appel entrant)
    CALL_OPTION_REJECT,         // Refuser (appel entrant)
    CALL_OPTION_COUNT
} CallOption_t;

// ============================================
// CLASSE CALL SCREEN
// ============================================
class CallScreen {
    
private:
    // ============================================
    // ÉTAT DE L'ÉCRAN
    // ============================================
    CallScreenType_t screenType;    // Type d'écran affiché
    bool isActive;                  // Écran actif ?
    uint32_t lastUpdate;            // Dernière mise à jour
    
    // ============================================
    // INFORMATIONS DE L'APPEL
    // ============================================
    char callerName[32];            // Nom du correspondant
    char callerNumber[16];          // Numéro du correspondant
    uint32_t callStartTime;         // Début de l'appel (pour durée)
    uint32_t callDuration;          // Durée en secondes
    bool isMuted;                   // Micro coupé ?
    bool isSpeakerOn;               // Haut-parleur actif ?
    int8_t signalQuality;           // Qualité du signal (0-4)
    
    // ============================================
    // ÉTAT DE LA SONNERIE (appel entrant)
    // ============================================
    uint32_t ringStartTime;         // Début de la sonnerie
    bool ringToggled;               // Alternance sonnerie (clignotement)
    
    // ============================================
    // ANIMATIONS
    // ============================================
    uint8_t animationFrame;         // Frame d'animation en cours
    uint32_t lastAnimationUpdate;   // Dernière mise à jour animation
    bool dotsVisible;               // Points de connexion visibles ?
    
    // ============================================
    // POSITIONS DES BOUTONS D'OPTION
    // ============================================
    static const uint8_t BUTTON_Y = 48;     // Position Y des boutons
    static const uint8_t BUTTON_HEIGHT = 14; // Hauteur des boutons
    
    struct OptionButton {
        uint8_t x;
        uint8_t w;
        const char* label;
        bool selected;
    };
    
    OptionButton optionButtons[4];   // 4 boutons d'option
    
    // ============================================
    // MÉTHODES PRIVÉES
    // ============================================
    
    // Dessine l'écran selon le type
    void drawOutgoingCall(void);
    void drawIncomingCall(void);
    void drawActiveCall(void);
    void drawEndedCall(void);
    
    // Dessine l'en-tête (nom, numéro)
    void drawCallerInfo(void);
    
    // Dessine la durée
    void drawDuration(void);
    
    // Dessine l'icône d'état (téléphone, horloge...)
    void drawStatusIcon(void);
    
    // Dessine les boutons d'option
    void drawOptionButtons(void);
    
    // Dessine la barre de qualité du signal
    void drawSignalQuality(void);
    
    // Formate la durée en MM:SS
    void formatDuration(char* buffer, uint32_t seconds);
    
    // Animation de connexion (points qui défilent)
    void drawConnectingAnimation(void);
    
    // Icône téléphone décroché (8x8)
    static const uint8_t icon_phone_active[8];
    
    // Icône téléphone raccroché
    static const uint8_t icon_phone_idle[8];
    
    // Icône micro coupé
    static const uint8_t icon_mute[8];
    
    // Icône haut-parleur
    static const uint8_t icon_speaker[8];
    
    // Icône horloge (durée)
    static const uint8_t icon_clock[8];
    
public:
    // ============================================
    // CONSTRUCTEUR ET INITIALISATION
    // ============================================
    CallScreen();
    void init(void);
    
    // ============================================
    // CYCLE DE VIE
    // ============================================
    void onEnter(void);
    void onExit(void);
    void update(void);
    void draw(void);
    
    // ============================================
    // CONFIGURATION DE L'AFFICHAGE
    // ============================================
    
    // Affiche un appel sortant
    void showOutgoingCall(const char* name, const char* number);
    
    // Affiche un appel entrant
    void showIncomingCall(const char* name, const char* number);
    
    // Affiche l'appel actif
    void showActiveCall(const char* name, const char* number);
    
    // Affiche la fin d'appel
    void showCallEnded(const char* name, uint32_t duration);
    
    // Affiche un appel refusé
    void showCallRejected(const char* name);
    
    // Affiche un appel manqué
    void showCallMissed(const char* name, const char* number);
    
    // Affiche "occupé"
    void showCallBusy(const char* name);
    
    // ============================================
    // MISE À JOUR EN TEMPS RÉEL
    // ============================================
    
    // Met à jour la durée
    void updateDuration(uint32_t duration);
    
    // Bascule l'état muet
    void toggleMute(void);
    
    // Bascule le haut-parleur
    void toggleSpeaker(void);
    
    // Met à jour la qualité du signal
    void updateSignalQuality(int8_t quality);
    
    // ============================================
    // GESTION DES TOUCHES
    // ============================================
    
    // Traite une touche
    // Retourne : CALL_OPTION_xxx
    uint8_t handleKeyPress(char key);
    
    // ============================================
    // INFORMATIONS
    // ============================================
    bool isActiveScreen(void);
    CallScreenType_t getType(void);
    bool isMuteActive(void);
    bool isSpeakerActive(void);
};

#endif // CALL_SCREEN_H