/**
 * ---------------------------------------------------------------------------
 * timers.cpp - Implémentation des timers logiciels
 * ---------------------------------------------------------------------------
 */

#include "timers.h"
#include <string.h>
#include <stdio.h>

// ============================================
// CONSTRUCTEUR
// ============================================
TimerManager::TimerManager() {
    timerCount = 0;
    nextTimerId = 1;
    systemTick = 0;
    startupTick = 0;
    totalMilliseconds = 0;
    
    memset(timers, 0, sizeof(timers));
}

void TimerManager::init(void) {
    startupTick = HAL_GetTick();
    systemTick = startupTick;
    timerCount = 0;
    nextTimerId = 1;
}

// ============================================
// MISE À JOUR PRINCIPALE
// ============================================
void TimerManager::update(void) {
    // Mettre à jour le tick système
    systemTick = HAL_GetTick();
    totalMilliseconds = (uint64_t)(systemTick - startupTick);
    
    // Parcourir tous les timers
    for (uint8_t i = 0; i < MAX_SOFT_TIMERS; i++) {
        SoftTimer_t* timer = &timers[i];
        
        // Ignorer les timers inactifs ou en pause
        if (timer->state == TIMER_STATE_IDLE || 
            timer->state == TIMER_STATE_PAUSED ||
            timer->state == TIMER_STATE_EXPIRED) {
            continue;
        }
        
        // Calculer le temps écoulé
        uint32_t elapsed = systemTick - timer->startTime;
        
        // Vérifier si le timer a expiré
        if (elapsed >= timer->interval) {
            
            // Appeler le callback si défini
            if (timer->callback != NULL) {
                timer->callback(timer->callbackParam);
            }
            
            // Mettre à jour le compteur de déclenchements
            timer->triggerCount++;
            timer->lastTrigger = systemTick;
            
            // Gérer selon le type
            switch (timer->type) {
                case TIMER_TYPE_ONESHOT:
                    // One-shot : expiré définitivement
                    timer->state = TIMER_STATE_EXPIRED;
                    break;
                    
                case TIMER_TYPE_PERIODIC:
                    // Périodique : redémarrer
                    timer->startTime = systemTick;
                    timer->remaining = timer->interval;
                    break;
                    
                case TIMER_TYPE_WATCHDOG:
                    // Watchdog expiré = problème
                    timer->state = TIMER_STATE_EXPIRED;
                    break;
            }
        } else {
            // Mettre à jour le temps restant
            timer->remaining = timer->interval - elapsed;
        }
    }
}

// ============================================
// RECHERCHE DE TIMERS
// ============================================
int8_t TimerManager::findTimerById(uint8_t id) {
    for (uint8_t i = 0; i < MAX_SOFT_TIMERS; i++) {
        if (timers[i].id == id && timers[i].state != TIMER_STATE_IDLE) {
            return i;
        }
    }
    return -1;
}

int8_t TimerManager::findTimerByName(const char* name) {
    if (name == NULL) return -1;
    for (uint8_t i = 0; i < MAX_SOFT_TIMERS; i++) {
        if (timers[i].name != NULL && strcmp(timers[i].name, name) == 0) {
            return i;
        }
    }
    return -1;
}

int8_t TimerManager::findFreeSlot(void) {
    for (uint8_t i = 0; i < MAX_SOFT_TIMERS; i++) {
        if (timers[i].state == TIMER_STATE_IDLE) {
            return i;
        }
    }
    return -1;
}

// ============================================
// CRÉATION DE TIMERS
// ============================================
uint8_t TimerManager::createOneShot(const char* name, uint32_t timeoutMs,
                                   void (*callback)(void*), void* param) {
    int8_t slot = findFreeSlot();
    if (slot < 0) return 0;  // Plus de place
    
    SoftTimer_t* timer = &timers[slot];
    timer->id = nextTimerId++;
    timer->name = name;
    timer->type = TIMER_TYPE_ONESHOT;
    timer->state = TIMER_STATE_IDLE;
    timer->interval = timeoutMs;
    timer->startTime = 0;
    timer->lastTrigger = 0;
    timer->remaining = timeoutMs;
    timer->callback = callback;
    timer->callbackParam = param;
    timer->autoReload = false;
    timer->triggerCount = 0;
    
    timerCount++;
    return timer->id;
}

uint8_t TimerManager::createPeriodic(const char* name, uint32_t intervalMs,
                                    void (*callback)(void*), void* param) {
    int8_t slot = findFreeSlot();
    if (slot < 0) return 0;
    
    SoftTimer_t* timer = &timers[slot];
    timer->id = nextTimerId++;
    timer->name = name;
    timer->type = TIMER_TYPE_PERIODIC;
    timer->state = TIMER_STATE_IDLE;
    timer->interval = intervalMs;
    timer->startTime = 0;
    timer->lastTrigger = 0;
    timer->remaining = intervalMs;
    timer->callback = callback;
    timer->callbackParam = param;
    timer->autoReload = true;
    timer->triggerCount = 0;
    
    timerCount++;
    return timer->id;
}

uint8_t TimerManager::createWatchdog(const char* name, uint32_t timeoutMs,
                                    void (*callback)(void*), void* param) {
    int8_t slot = findFreeSlot();
    if (slot < 0) return 0;
    
    SoftTimer_t* timer = &timers[slot];
    timer->id = nextTimerId++;
    timer->name = name;
    timer->type = TIMER_TYPE_WATCHDOG;
    timer->state = TIMER_STATE_IDLE;
    timer->interval = timeoutMs;
    timer->startTime = 0;
    timer->lastTrigger = 0;
    timer->remaining = timeoutMs;
    timer->callback = callback;
    timer->callbackParam = param;
    timer->autoReload = false;
    timer->triggerCount = 0;
    
    timerCount++;
    return timer->id;
}

// ============================================
// CONTRÔLE DES TIMERS
// ============================================
bool TimerManager::startTimer(uint8_t id) {
    int8_t index = findTimerById(id);
    if (index < 0) return false;
    
    SoftTimer_t* timer = &timers[index];
    timer->startTime = systemTick;
    timer->remaining = timer->interval;
    timer->state = TIMER_STATE_RUNNING;
    
    return true;
}

bool TimerManager::stopTimer(uint8_t id) {
    int8_t index = findTimerById(id);
    if (index < 0) return false;
    
    timers[index].state = TIMER_STATE_IDLE;
    timerCount--;
    
    return true;
}

bool TimerManager::pauseTimer(uint8_t id) {
    int8_t index = findTimerById(id);
    if (index < 0) return false;
    if (timers[index].state != TIMER_STATE_RUNNING) return false;
    
    // Sauvegarder le temps restant
    timers[index].remaining = timers[index].interval - 
                             (systemTick - timers[index].startTime);
    timers[index].state = TIMER_STATE_PAUSED;
    
    return true;
}

bool TimerManager::resumeTimer(uint8_t id) {
    int8_t index = findTimerById(id);
    if (index < 0) return false;
    if (timers[index].state != TIMER_STATE_PAUSED) return false;
    
    // Reprendre avec le temps restant sauvegardé
    timers[index].interval = timers[index].remaining;
    timers[index].startTime = systemTick;
    timers[index].state = TIMER_STATE_RUNNING;
    
    return true;
}

bool TimerManager::resetTimer(uint8_t id) {
    int8_t index = findTimerById(id);
    if (index < 0) return false;
    
    timers[index].startTime = systemTick;
    timers[index].remaining = timers[index].interval;
    timers[index].state = TIMER_STATE_RUNNING;
    
    return true;
}

bool TimerManager::deleteTimer(uint8_t id) {
    int8_t index = findTimerById(id);
    if (index < 0) return false;
    
    memset(&timers[index], 0, sizeof(SoftTimer_t));
    timers[index].state = TIMER_STATE_IDLE;
    timerCount--;
    
    return true;
}

// ============================================
// MODIFICATION
// ============================================
bool TimerManager::setTimerInterval(uint8_t id, uint32_t newInterval) {
    int8_t index = findTimerById(id);
    if (index < 0) return false;
    
    timers[index].interval = newInterval;
    return true;
}

bool TimerManager::setTimerCallback(uint8_t id, void (*callback)(void*), void* param) {
    int8_t index = findTimerById(id);
    if (index < 0) return false;
    
    timers[index].callback = callback;
    timers[index].callbackParam = param;
    return true;
}

// ============================================
// INFORMATIONS
// ============================================
bool TimerManager::hasExpired(uint8_t id) {
    int8_t index = findTimerById(id);
    if (index < 0) return true;  // Non trouvé = expiré
    
    return (timers[index].state == TIMER_STATE_EXPIRED);
}

uint32_t TimerManager::getElapsedTime(uint8_t id) {
    int8_t index = findTimerById(id);
    if (index < 0) return 0;
    if (timers[index].state != TIMER_STATE_RUNNING) return 0;
    
    return systemTick - timers[index].startTime;
}

uint32_t TimerManager::getRemainingTime(uint8_t id) {
    int8_t index = findTimerById(id);
    if (index < 0) return 0;
    
    if (timers[index].state == TIMER_STATE_RUNNING) {
        uint32_t elapsed = systemTick - timers[index].startTime;
        return (elapsed >= timers[index].interval) ? 0 : timers[index].interval - elapsed;
    }
    return timers[index].remaining;
}

TimerState_t TimerManager::getTimerState(uint8_t id) {
    int8_t index = findTimerById(id);
    if (index < 0) return TIMER_STATE_IDLE;
    return timers[index].state;
}

uint32_t TimerManager::getTriggerCount(uint8_t id) {
    int8_t index = findTimerById(id);
    if (index < 0) return 0;
    return timers[index].triggerCount;
}

uint8_t TimerManager::getActiveTimerCount(void) { return timerCount; }

// ============================================
// HORLOGE SYSTÈME
// ============================================
uint32_t TimerManager::getTick(void) { return systemTick; }

uint64_t TimerManager::getUptimeMs(void) { return totalMilliseconds; }

uint32_t TimerManager::getUptimeSec(void) { return (uint32_t)(totalMilliseconds / 1000); }

uint32_t TimerManager::msToTicks(uint32_t ms) { return ms; }

uint32_t TimerManager::secToMs(uint32_t sec) { return sec * 1000; }

// ============================================
// DÉLAI NON-BLOQUANT
// ============================================
bool TimerManager::delayElapsed(uint32_t startTick, uint32_t delayMs) {
    return (systemTick - startTick) >= delayMs;
}

bool TimerManager::waitForCondition(bool (*condition)(void*), void* param, uint32_t timeoutMs) {
    uint32_t start = systemTick;
    
    while (!delayElapsed(start, timeoutMs)) {
        if (condition != NULL && condition(param)) {
            return true;
        }
        // Laisser le CPU respirer
        __WFI();  // Wait For Interrupt (économie énergie)
    }
    
    return false;
}

// ============================================
// DÉBOGAGE
// ============================================
void TimerManager::debugPrintAll(void) {
    printf("=== TIMERS ===\r\n");
    for (uint8_t i = 0; i < MAX_SOFT_TIMERS; i++) {
        if (timers[i].state != TIMER_STATE_IDLE) {
            printf("  [%d] %s : ", timers[i].id, timers[i].name ? timers[i].name : "?");
            switch (timers[i].state) {
                case TIMER_STATE_RUNNING:  printf("RUNNING"); break;
                case TIMER_STATE_EXPIRED:  printf("EXPIRED"); break;
                case TIMER_STATE_PAUSED:   printf("PAUSED");  break;
                default:                   printf("???");     break;
            }
            printf(" (%lu/%lums)\r\n", 
                   getElapsedTime(timers[i].id), 
                   timers[i].interval);
        }
    }
    printf("==============\r\n");
}

const char* TimerManager::getTimerName(uint8_t id) {
    int8_t index = findTimerById(id);
    if (index < 0) return NULL;
    return timers[index].name;
}

// ============================================
// FIN DU FICHIER timers.cpp
// ============================================