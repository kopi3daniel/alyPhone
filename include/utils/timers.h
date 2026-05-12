/**
 * ---------------------------------------------------------------------------
 * timers.h - Gestion des timers logiciels pour le Téléphone LoRa
 * ---------------------------------------------------------------------------
 * 
 * Ce module fournit des timers logiciels (non bloquants) pour :
 * - Les timeouts (appel, saisie, veille...)
 * - Les délais périodiques
 * - Les mesures de durée
 * - L'horloge système (basée sur HAL_GetTick)
 * 
 * Les timers sont gérés en logiciel (pas de hardware timer)
 * pour économiser les ressources du STM32.
 */

#ifndef TIMERS_H
#define TIMERS_H

#include "stm32f1xx_hal.h"
#include "config.h"

// ============================================
// NOMBRE MAXIMUM DE TIMERS SIMULTANÉS
// ============================================
#define MAX_SOFT_TIMERS         10

// ============================================
// TYPES DE TIMERS
// ============================================
typedef enum {
    TIMER_TYPE_ONESHOT,         // Se déclenche une seule fois
    TIMER_TYPE_PERIODIC,        // Se déclenche périodiquement
    TIMER_TYPE_WATCHDOG         // Doit être réarmé avant timeout
} TimerType_t;

// ============================================
// ÉTATS D'UN TIMER
// ============================================
typedef enum {
    TIMER_STATE_IDLE,           // Inactif
    TIMER_STATE_RUNNING,        // En cours
    TIMER_STATE_EXPIRED,        // A expiré (pour ONESHOT)
    TIMER_STATE_PAUSED          // En pause
} TimerState_t;

// ============================================
// STRUCTURE D'UN TIMER LOGICIEL
// ============================================
typedef struct {
    uint8_t id;                 // Identifiant unique
    const char* name;           // Nom descriptif
    TimerType_t type;           // Type de timer
    TimerState_t state;         // État actuel
    uint32_t interval;          // Intervalle en millisecondes
    uint32_t startTime;         // Tick de démarrage
    uint32_t lastTrigger;       // Dernier déclenchement
    uint32_t remaining;         // Temps restant (si en pause)
    void (*callback)(void*);    // Fonction à appeler
    void* callbackParam;        // Paramètre pour le callback
    bool autoReload;            // Recharger automatiquement ?
    uint32_t triggerCount;      // Nombre de déclenchements
} SoftTimer_t;

// ============================================
// CLASSE TIMER MANAGER
// ============================================
class TimerManager {
    
private:
    // ============================================
    // TABLE DES TIMERS
    // ============================================
    SoftTimer_t timers[MAX_SOFT_TIMERS];
    uint8_t timerCount;
    uint8_t nextTimerId;
    
    // ============================================
    // HORLOGE SYSTÈME
    // ============================================
    uint32_t systemTick;            // Tick actuel
    uint32_t startupTick;           // Tick de démarrage
    uint64_t totalMilliseconds;     // Total ms depuis démarrage
    
    // ============================================
    // MÉTHODES PRIVÉES
    // ============================================
    
    // Trouve un timer par son ID
    int8_t findTimerById(uint8_t id);
    
    // Trouve un timer par son nom
    int8_t findTimerByName(const char* name);
    
    // Trouve un emplacement libre
    int8_t findFreeSlot(void);
    
public:
    // ============================================
    // CONSTRUCTEUR
    // ============================================
    TimerManager();
    
    // ============================================
    // INITIALISATION
    // ============================================
    void init(void);
    
    // ============================================
    // MISE À JOUR (appelée dans la boucle principale)
    // ============================================
    void update(void);
    
    // ============================================
    // CRÉATION DE TIMERS
    // ============================================
    
    // Crée un timer one-shot (déclenchement unique)
    uint8_t createOneShot(const char* name, uint32_t timeoutMs, 
                         void (*callback)(void*), void* param);
    
    // Crée un timer périodique
    uint8_t createPeriodic(const char* name, uint32_t intervalMs,
                          void (*callback)(void*), void* param);
    
    // Crée un watchdog (doit être réarmé)
    uint8_t createWatchdog(const char* name, uint32_t timeoutMs,
                          void (*callback)(void*), void* param);
    
    // ============================================
    // CONTRÔLE DES TIMERS
    // ============================================
    
    // Démarre un timer
    bool startTimer(uint8_t id);
    
    // Arrête un timer
    bool stopTimer(uint8_t id);
    
    // Met en pause un timer
    bool pauseTimer(uint8_t id);
    
    // Reprend un timer en pause
    bool resumeTimer(uint8_t id);
    
    // Réarme un timer (remet le compteur à zéro)
    bool resetTimer(uint8_t id);
    
    // Supprime un timer
    bool deleteTimer(uint8_t id);
    
    // ============================================
    // CHANGEMENT D'INTERVALLE
    // ============================================
    
    // Modifie l'intervalle d'un timer existant
    bool setTimerInterval(uint8_t id, uint32_t newInterval);
    
    // Modifie le callback d'un timer
    bool setTimerCallback(uint8_t id, void (*callback)(void*), void* param);
    
    // ============================================
    // INFORMATIONS
    // ============================================
    
    // Vérifie si un timer a expiré (pour ONESHOT)
    bool hasExpired(uint8_t id);
    
    // Retourne le temps écoulé depuis le début
    uint32_t getElapsedTime(uint8_t id);
    
    // Retourne le temps restant
    uint32_t getRemainingTime(uint8_t id);
    
    // Retourne l'état d'un timer
    TimerState_t getTimerState(uint8_t id);
    
    // Retourne le nombre de déclenchements
    uint32_t getTriggerCount(uint8_t id);
    
    // Retourne le nombre de timers actifs
    uint8_t getActiveTimerCount(void);
    
    // ============================================
    // HORLOGE SYSTÈME
    // ============================================
    
    // Retourne le tick actuel (ms)
    uint32_t getTick(void);
    
    // Retourne le temps depuis le démarrage (ms)
    uint64_t getUptimeMs(void);
    
    // Retourne le temps depuis le démarrage (secondes)
    uint32_t getUptimeSec(void);
    
    // Convertit des ms en ticks
    uint32_t msToTicks(uint32_t ms);
    
    // Convertit des secondes en ms
    uint32_t secToMs(uint32_t sec);
    
    // ============================================
    // FONCTIONS DE DÉLAI NON-BLOQUANT
    // ============================================
    
    // Vérifie si un délai est écoulé (sans bloquer)
    bool delayElapsed(uint32_t startTick, uint32_t delayMs);
    
    // Attente active avec timeout
    bool waitForCondition(bool (*condition)(void*), void* param, uint32_t timeoutMs);
    
    // ============================================
    // DÉBOGAGE
    // ============================================
    
    // Affiche l'état de tous les timers (debug)
    void debugPrintAll(void);
    
    // Retourne le nom d'un timer
    const char* getTimerName(uint8_t id);
};

// ============================================
// TIMERS PRÉDÉFINIS POUR LE TÉLÉPHONE
// ============================================
#define TIMER_CALL_RING         1   // Sonnerie d'appel (30s)
#define TIMER_SCREEN_OFF        2   // Extinction écran (30s)
#define TIMER_SLEEP_MODE        3   // Mode veille (5min)
#define TIMER_VOICE_TIMEOUT     4   // Silence avant basculement RX (100ms)
#define TIMER_SMS_TIMEOUT       5   // Timeout envoi SMS (10s)
#define TIMER_PRESENCE          6   // Annonce présence (30s)
#define TIMER_BATTERY_CHECK     7   // Vérification batterie (60s)
#define TIMER_CURSOR_BLINK      8   // Clignotement curseur (500ms)
#define TIMER_DIALOG_TIMEOUT    9   // Timeout dialogue (3s)

#endif // TIMERS_H