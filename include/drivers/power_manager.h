/**
 * ---------------------------------------------------------------------------
 * power_manager.h - Gestion de l'énergie et de la batterie
 * ---------------------------------------------------------------------------
 * 
 * Ce fichier déclare la classe PowerManager qui gère :
 * - La mesure de la tension batterie via ADC
 * - Le calcul du pourcentage restant
 * - Les modes d'économie d'énergie (RUN, SLEEP, STOP, STANDBY)
 * - Les transitions automatiques selon l'inactivité
 * - L'estimation de l'autonomie restante
 * - La protection contre la décharge profonde
 */

#ifndef POWER_MANAGER_H
#define POWER_MANAGER_H

#include "stm32f1xx_hal.h"
#include "config.h"

// ============================================
// MODES D'ÉNERGIE DU SYSTÈME
// ============================================
typedef enum {
    POWER_MODE_ACTIVE,      // Tout allumé : CPU 72MHz, écran ON, LoRa RX
    POWER_MODE_SCREEN_OFF,  // Écran éteint, CPU normal, LoRa RX
    POWER_MODE_SLEEP,       // CPU ralenti 8MHz, écran OFF, LoRa cyclique
    POWER_MODE_STOP,        // CPU stoppé, RTC actif, LoRa rare
    POWER_MODE_STANDBY      // Tout éteint sauf wakeup pin
} PowerMode_t;

// ============================================
// ÉTATS DE LA BATTERIE
// ============================================
typedef enum {
    BATTERY_NORMAL,         // Niveau normal (> 20%)
    BATTERY_LOW,            // Batterie faible (10-20%)
    BATTERY_CRITICAL,       // Batterie critique (5-10%)
    BATTERY_EMERGENCY       // Extinction imminente (< 5%)
} BatteryState_t;

// ============================================
// STRUCTURE D'INFORMATION BATTERIE
// ============================================
typedef struct {
    uint16_t voltage_mV;        // Tension actuelle en millivolts
    uint8_t  percentage;        // Pourcentage restant (0-100)
    BatteryState_t state;       // État actuel
    bool     charging;          // En charge ?
    uint32_t lastMeasurement;   // Timestamp dernière mesure
} BatteryInfo_t;

// ============================================
// CLASSE PRINCIPALE
// ============================================
class PowerManager {
    
private:
    // ============================================
    // HANDLE ADC POUR LA BATTERIE
    // ============================================
    ADC_HandleTypeDef* hadc;
    
    // ============================================
    // ÉTAT ACTUEL
    // ============================================
    PowerMode_t currentMode;        // Mode d'énergie actuel
    BatteryInfo_t batteryInfo;      // Informations batterie
    uint32_t lastUserActivity;      // Dernière interaction utilisateur
    uint8_t  sleepAttempts;         // Tentatives de mise en veille
    
    // ============================================
    // PARAMÈTRES DE CONFIGURATION
    // ============================================
    uint32_t screenOffTimeout;      // Délai avant extinction écran (ms)
    uint32_t sleepTimeout;          // Délai avant mode SLEEP (ms)
    uint32_t stopTimeout;           // Délai avant mode STOP (ms)
    
    // ============================================
    // SUIVI DE LA CONSOMMATION
    // ============================================
    uint32_t totalUptime;           // Temps total de fonctionnement (secondes)
    uint32_t timeInActive;          // Temps passé en mode ACTIF
    uint32_t timeInSleep;           // Temps passé en SLEEP
    uint32_t timeInStop;            // Temps passé en STOP
    uint32_t lastModeChange;        // Dernier changement de mode
    
    // ============================================
    // MÉTHODES PRIVÉES
    // ============================================
    
    // Lit la tension batterie via ADC
    uint16_t readBatteryVoltage(void);
    
    // Calcule le pourcentage à partir de la tension
    uint8_t voltageToPercent(uint16_t mV);
    
    // Détermine l'état de la batterie
    BatteryState_t determineBatteryState(uint8_t percent);
    
    // Configure l'horloge système à 8MHz (mode SLEEP)
    void setClock8MHz(void);
    
    // Restaure l'horloge système à 72MHz
    void setClock72MHz(void);
    
    // Prépare le réveil par RTC
    void configureRTCWakeup(uint32_t seconds);
    
    // Désactive les périphériques inutiles
    void disableUnusedPeripherals(void);
    
    // Réactive tous les périphériques
    void enableAllPeripherals(void);
    
public:
    // ============================================
    // CONSTRUCTEUR ET INITIALISATION
    // ============================================
    PowerManager();
    
    // Initialise le gestionnaire d'énergie
    void init(ADC_HandleTypeDef* adcHandle);
    
    // ============================================
    // BOUCLE PRINCIPALE (à appeler régulièrement)
    // ============================================
    void process(void);
    
    // ============================================
    // CONTRÔLE DES MODES
    // ============================================
    
    // Passe en mode ACTIF (tout allumé)
    void enterActive(void);
    
    // Éteint seulement l'écran
    void enterScreenOff(void);
    
    // Passe en mode SLEEP (économie légère)
    void enterSleep(void);
    
    // Passe en mode STOP (économie profonde)
    void enterStop(void);
    
    // Passe en mode STANDBY (extinction quasi-totale)
    void enterStandby(void);
    
    // Réveil depuis SLEEP ou STOP
    void wakeUp(void);
    
    // ============================================
    // ACTIVITÉ UTILISATEUR
    // ============================================
    
    // Signale une activité utilisateur (reset les timeouts)
    void userActivity(void);
    
    // ============================================
    // INFORMATIONS BATTERIE
    // ============================================
    
    // Mesure et met à jour les infos batterie
    void updateBatteryInfo(void);
    
    // Retourne les infos batterie
    BatteryInfo_t getBatteryInfo(void);
    
    // Retourne le pourcentage (0-100)
    uint8_t getBatteryPercent(void);
    
    // Retourne la tension en mV
    uint16_t getBatteryVoltage(void);
    
    // Vérifie si la batterie est en charge
    bool isCharging(void);
    
    // ============================================
    // MODE ACTUEL
    // ============================================
    
    // Retourne le mode d'énergie actuel
    PowerMode_t getMode(void);
    
    // Retourne le nom du mode actuel (pour affichage)
    const char* getModeName(void);
    
    // ============================================
    // ESTIMATION AUTONOMIE
    // ============================================
    
    // Estime le temps restant en minutes selon le mode actuel
    uint32_t estimateRemainingTime(void);
    
    // Estime l'autonomie en heures pour un mode donné
    uint32_t estimateTimeForMode(PowerMode_t mode);
    
    // ============================================
    // STATISTIQUES
    // ============================================
    
    // Retourne le temps total de fonctionnement
    uint32_t getUptime(void);
    
    // Retourne la consommation moyenne estimée (mA)
    uint16_t getAverageConsumption(void);
    
    // ============================================
    // PROTECTION
    // ============================================
    
    // Vérifie si la batterie est trop faible pour fonctionner
    bool isBatteryTooLow(void);
    
    // Force l'extinction si batterie critique
    void emergencyShutdown(void);
};

#endif // POWER_MANAGER_H