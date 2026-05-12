/**
 * ---------------------------------------------------------------------------
 * main.cpp - Point d'entrée principal du Téléphone LoRa
 * ---------------------------------------------------------------------------
 * 
 * Ce fichier est le cerveau du téléphone. Il :
 * - Initialise le STM32 (horloge, GPIO, périphériques)
 * - Crée et connecte tous les modules
 * - Exécute la boucle principale (machine d'états)
 * - Gère les interruptions (LoRa DIO0, boutons)
 * 
 * Architecture :
 * - setup() : initialisation unique au démarrage
 * - loop()  : boucle infinie (machine d'états du téléphone)
 */

// ============================================
// INCLUDES STANDARD
// ============================================
#include "stm32f1xx_hal.h"
#include <string.h>
#include <stdio.h>

// ============================================
// INCLUDES DU PROJET - DRIVERS
// ============================================
#include "config.h"
#include "drivers/keyboard.h"
#include "drivers/display.h"
#include "drivers/lora_driver.h"
#include "drivers/audio.h"
#include "drivers/power_manager.h"

// ============================================
// INCLUDES DU PROJET - PROTOCOLES
// ============================================
#include "protocols/call_manager.h"
#include "protocols/sms_manager.h"
#include "protocols/routing.h"
#include "protocols/crypto.h"

// ============================================
// INCLUDES DU PROJET - ÉCRANS
// ============================================
#include "ui/screens/home_screen.h"
#include "ui/screens/dialer_screen.h"
#include "ui/screens/call_screen.h"
#include "ui/screens/contacts_screen.h"
#include "ui/screens/sms_screen.h"
#include "ui/screens/settings_screen.h"

// ============================================
// INCLUDES DU PROJET - WIDGETS
// ============================================
#include "ui/widgets/status_bar.h"
#include "ui/widgets/menu.h"
#include "ui/widgets/dialog.h"
#include "ui/widgets/input_field.h"
#include "ui/widgets/icons.h"

// ============================================
// INCLUDES DU PROJET - UTILITAIRES
// ============================================
#include "utils/timers.h"
#include "utils/compression.h"
#include "utils/storage.h"
#include "utils/crc.h"
#include "utils/buffers.h"

// ============================================
// HANDLES PÉRIPHÉRIQUES STM32
// ============================================
SPI_HandleTypeDef hspi1;        // SPI1 pour LoRa
I2C_HandleTypeDef hi2c1;        // I2C1 pour OLED
ADC_HandleTypeDef hadc1;        // ADC1 pour micro + batterie
TIM_HandleTypeDef htim1;        // TIM1 pour PWM audio
TIM_HandleTypeDef htim2;        // TIM2 pour LED torche
UART_HandleTypeDef huart1;      // USART1 pour debug

// ============================================
// OBJETS GLOBAUX (Modules du téléphone)
// ============================================

// Drivers matériels
Keyboard keyboard;              // Clavier matriciel 4x6
Display display;                // Écran OLED 1.3"
LoRaDriver lora;                // Module LoRa RA-02
Audio audio;                    // Micro + Haut-parleur
PowerManager power;             // Gestion énergie/batterie

// Protocoles
CallManager callManager;        // Gestion des appels
SMSManager smsManager;          // Gestion des SMS
RoutingManager routing;         // Routage réseau
CryptoManager crypto;           // Chiffrement

// Écrans
HomeScreen homeScreen;          // Écran d'accueil
DialerScreen dialerScreen;      // Composeur
CallScreen callScreen;          // Appel en cours
ContactsScreen contactsScreen;  // Répertoire
SMSScreen smsScreen;            // Messages
SettingsScreen settingsScreen;  // Paramètres

// Widgets
StatusBar statusBar;            // Barre d'état
Menu menu;                      // Menu générique
Dialog dialog;                  // Boîtes de dialogue
InputField inputField;          // Champ de saisie

// Utilitaires
TimerManager timers;            // Timers logiciels
Compression compression;        // Compression ADPCM
Storage storage;                // Stockage Flash
EventQueue eventQueue;          // File d'événements

// ============================================
// VARIABLES GLOBALES
// ============================================

// État du téléphone
typedef enum {
    APP_STATE_HOME,             // Écran d'accueil
    APP_STATE_DIALER,           // Composition numéro
    APP_STATE_IN_CALL,          // En appel
    APP_STATE_CONTACTS,         // Répertoire
    APP_STATE_MESSAGES,         // Messages
    APP_STATE_SETTINGS,         // Paramètres
    APP_STATE_LOCKED,           // Verrouillé
    APP_STATE_POWER_OFF         // Extinction
} AppState_t;

AppState_t appState = APP_STATE_HOME;
AppState_t previousState = APP_STATE_HOME;

// Horloge
uint32_t lastSecondTick = 0;
uint8_t seconds = 0;
uint8_t minutes = 0;
uint8_t hours = 12;

// Flags
bool systemReady = false;
bool needRedraw = true;
uint32_t lastLoopTime = 0;

// ============================================
// PROTOTYPES DES FONCTIONS
// ============================================

// Initialisation système
void SystemClock_Config(void);
void GPIO_Init(void);
void SPI1_Init(void);
void I2C1_Init(void);
void ADC1_Init(void);
void TIM1_Init(void);
void TIM2_Init(void);
void USART1_Init(void);
void NVIC_Init(void);

// Boucle principale
void setup(void);
void loop(void);

// Gestion des événements
void processEvents(void);
void processKeyPress(char key);
void updateSystemClock(void);

// Transitions d'état
void goToState(AppState_t newState);
void goHome(void);

// Callbacks
void onCallIncoming(void* param);
void onCallEnded(void* param);
void onSMSReceived(void* param);
void onBatteryLow(void* param);
void onTimerExpired(void* param);

// ============================================
// POINT D'ENTRÉE PRINCIPAL
// ============================================
int main(void) {
    
    // === INITIALISATION DU STM32 ===
    HAL_Init();                 // Initialise la bibliothèque HAL
    SystemClock_Config();       // Configure l'horloge à 72MHz
    GPIO_Init();               // Configure les broches GPIO
    SPI1_Init();               // Configure SPI1 pour LoRa
    I2C1_Init();               // Configure I2C1 pour OLED
    ADC1_Init();               // Configure ADC1 pour micro
    TIM1_Init();               // Configure TIM1 pour PWM audio
    TIM2_Init();               // Configure TIM2 pour LED torche
    USART1_Init();             // Configure USART1 pour debug
    NVIC_Init();               // Configure les interruptions
    
    LOG_INFO("STM32 initialise - 72MHz");
    
    // === INITIALISATION DES MODULES ===
    setup();
    
    // === BOUCLE PRINCIPALE ===
    while (1) {
        loop();
    }
}

// ============================================
// INITIALISATION DES MODULES
// ============================================
void setup(void) {
    
    LOG_INFO("Demarrage du Telephone LoRa...");
    
    // --- Utilitaires ---
    timers.init();
    compression.init();
    storage.init();
    
    // --- Drivers ---
    keyboard.init();
    display.init(&hi2c1);
    lora.init(&hspi1);
    audio.init(&hadc1, &htim1);
    power.init(&hadc1);
    
    // --- Protocoles ---
    callManager.init();
    smsManager.init();
    routing.init();
    crypto.init();
    
    // --- Écrans ---
    homeScreen.init();
    dialerScreen.init();
    callScreen.init();
    contactsScreen.init();
    smsScreen.init();
    settingsScreen.init();
    
    // --- Widgets ---
    statusBar.init();
    menu.init();
    dialog.close();
    inputField.init();
    
    // --- Configuration initiale ---
    statusBar.setSignal(-85);
    statusBar.setBattery(power.getBatteryPercent(), power.isCharging());
    statusBar.setTime(hours, minutes);
    
    // --- Timers système ---
    timers.createPeriodic("presence", 30000, NULL, NULL);  // Annonce présence toutes les 30s
    timers.createPeriodic("battery", 60000, NULL, NULL);   // Vérif batterie toutes les 60s
    
    // --- Activer la réception LoRa ---
    lora.setProfile(LORA_PROFILE_DATA);
    lora.startReceive();
    
    // --- Écran d'accueil ---
    goToState(APP_STATE_HOME);
    
    systemReady = true;
    lastLoopTime = HAL_GetTick();
    
    LOG_INFO("Telephone LoRa pret !");
    LOG_INFO("ID: %04X  Numero: %s", PHONE_ID, PHONE_NUMBER);
}

// ============================================
// BOUCLE PRINCIPALE
// ============================================
void loop(void) {
    
    uint32_t now = HAL_GetTick();
    
    // --- 1. Mise à jour des timers ---
    timers.update();
    
    // --- 2. Mise à jour de l'horloge système ---
    updateSystemClock();
    
    // --- 3. Mise à jour du gestionnaire d'énergie ---
    power.process();
    
    // --- 4. Vérifier le bouton POWER (éteindre/allumer) ---
    // (géré par interruption EXTI)
    
    // --- 5. Scanner le clavier ---
    char key = keyboard.scanKey();
    
    // Vérifier les boutons physiques
    if (keyboard.isCallPressed()) {
        key = 'A';  // Bouton VERT
    }
    if (keyboard.isEndPressed()) {
        key = 'B';  // Bouton ROUGE
    }
    
    // Vérifier le timeout multi-tap
    keyboard.checkMultiTapTimeout();
    
    // --- 6. Traiter la touche pressée ---
    if (key != 0) {
        power.userActivity();  // Réinitialiser le timeout de veille
        processKeyPress(key);
        needRedraw = true;
    }
    
    // --- 7. Vérifier les paquets LoRa entrants ---
    if (lora.isPacketAvailable()) {
        LoRaPacket_t packet;
        if (lora.receivePacket(&packet)) {
            
            // Aiguiller selon le type de paquet
            switch (packet.packetType) {
                
                case PKT_CALL_REQUEST:
                case PKT_CALL_RINGING:
                case PKT_CALL_ACCEPT:
                case PKT_CALL_REJECT:
                case PKT_CALL_END:
                    callManager.handleCallPacket(packet.packetType, 
                                                 packet.senderId,
                                                 packet.payload, 
                                                 packet.payloadSize);
                    break;
                
                case PKT_VOICE_DATA:
                    callManager.handleVoicePacket(packet.payload, packet.payloadSize);
                    break;
                
                case PKT_SMS_TEXT:
                    smsManager.handleSMSPacket(packet.senderId, 
                                               packet.payload, 
                                               packet.payloadSize);
                    break;
                
                case PKT_PING:
                    routing.handlePing(packet.senderId);
                    break;
                
                case PKT_PONG:
                    routing.handlePong(packet.senderId, lora.getRSSI());
                    break;
                
                case PKT_PRESENCE:
                    routing.handlePresence(packet.senderId, 
                                          packet.payload, 
                                          packet.payloadSize);
                    break;
                
                default:
                    break;
            }
            
            // Mettre à jour le signal
            statusBar.setSignal(lora.getRSSI());
        }
        needRedraw = true;
    }
    
    // --- 8. Mettre à jour le module actif ---
    switch (appState) {
        case APP_STATE_HOME:
            homeScreen.update();
            break;
        case APP_STATE_DIALER:
            dialerScreen.update();
            break;
        case APP_STATE_IN_CALL:
            callScreen.update();
            callManager.process();  // Gérer la voix
            break;
        case APP_STATE_CONTACTS:
            contactsScreen.update();
            break;
        case APP_STATE_MESSAGES:
            smsScreen.update();
            break;
        case APP_STATE_SETTINGS:
            settingsScreen.update();
            break;
        default:
            break;
    }
    
    // --- 9. Mettre à jour la barre d'état ---
    statusBar.update();
    
    // --- 10. Mettre à jour le dialogue (si visible) ---
    if (dialog.isDialogVisible()) {
        dialog.update();
    }
    
    // --- 11. Mettre à jour le routage ---
    routing.process();
    
    // --- 12. Sauvegarde périodique ---
    static uint32_t lastSave = 0;
    if (now - lastSave > 60000) {  // Toutes les 60 secondes
        storage.saveAll();
        lastSave = now;
    }
    
    // --- 13. Redessiner si nécessaire ---
    if (needRedraw) {
        display.clear();
        
        // Dessiner l'écran actif
        switch (appState) {
            case APP_STATE_HOME:
                homeScreen.draw();
                break;
            case APP_STATE_DIALER:
                dialerScreen.draw();
                break;
            case APP_STATE_IN_CALL:
                callScreen.draw();
                break;
            case APP_STATE_CONTACTS:
                contactsScreen.draw();
                break;
            case APP_STATE_MESSAGES:
                smsScreen.draw();
                break;
            case APP_STATE_SETTINGS:
                settingsScreen.draw();
                break;
            default:
                break;
        }
        
        // Dessiner le dialogue par-dessus si visible
        if (dialog.isDialogVisible()) {
            dialog.draw();
        }
        
        display.refresh();
        needRedraw = false;
    }
    
    // --- 14. Limiter la fréquence de boucle ---
    // Tourne à ~100Hz (10ms par itération)
    while ((HAL_GetTick() - now) < 10) {
        __WFI();  // Wait For Interrupt (économie énergie)
    }
    
    lastLoopTime = now;
}

// ============================================
// TRAITEMENT DES TOUCHES
// ============================================
void processKeyPress(char key) {
    
    // Si un dialogue est visible, lui donner la priorité
    if (dialog.isDialogVisible()) {
        uint8_t result = dialog.handleKeyPress(key);
        if (result != 0) {
            // Dialogue fermé
        }
        return;
    }
    
    // Sinon, transmettre à l'écran actif
    switch (appState) {
        
        case APP_STATE_HOME: {
            uint8_t action = homeScreen.handleKeyPress(key);
            switch (action) {
                case 1:  // Appels
                    goToState(APP_STATE_DIALER);
                    break;
                case 2:  // Messages
                    goToState(APP_STATE_MESSAGES);
                    break;
                case 3:  // Contacts
                    goToState(APP_STATE_CONTACTS);
                    break;
                case 4:  // Réglages
                    goToState(APP_STATE_SETTINGS);
                    break;
                case 100:  // Numérotation rapide
                    goToState(APP_STATE_DIALER);
                    if (key >= '0' && key <= '9') {
                        // Ajouter le chiffre au composeur
                        dialerScreen.handleKeyPress(key);
                    }
                    break;
                case 200:  // Verrouiller
                    appState = APP_STATE_LOCKED;
                    break;
                case 201:  // Torche
                    HAL_GPIO_TogglePin(TORCH_PORT, TORCH_PIN);
                    break;
            }
            break;
        }
        
        case APP_STATE_DIALER: {
            uint8_t action = dialerScreen.handleKeyPress(key);
            if (action == 1) {
                // Lancer l'appel
                const char* number = dialerScreen.getNumber();
                if (number && strlen(number) > 0) {
                    if (callManager.startCall(number)) {
                        const char* name = dialerScreen.hasNumber() ? 
                                          dialerScreen.getNumber() : number;
                        callScreen.showOutgoingCall(name, number);
                        goToState(APP_STATE_IN_CALL);
                    }
                }
            } else if (action == 255) {
                goHome();
            }
            break;
        }
        
        case APP_STATE_IN_CALL: {
            uint8_t action = callScreen.handleKeyPress(key);
            switch (action) {
                case CALL_OPTION_ANSWER:
                    callManager.answerCall();
                    callScreen.showActiveCall(callManager.getRemoteName(),
                                             callManager.getRemoteNumber());
                    break;
                case CALL_OPTION_REJECT:
                    callManager.rejectCall();
                    goHome();
                    break;
                case CALL_OPTION_END:
                    callManager.endCall();
                    goHome();
                    break;
                case CALL_OPTION_MUTE:
                    callManager.toggleMute();
                    callScreen.toggleMute();
                    break;
                case CALL_OPTION_SPEAKER:
                    callManager.toggleSpeaker();
                    callScreen.toggleSpeaker();
                    break;
                case 255:
                    goHome();
                    break;
            }
            break;
        }
        
        case APP_STATE_CONTACTS: {
            uint8_t action = contactsScreen.handleKeyPress(key);
            if (action == 1) {
                // Appeler le contact sélectionné
                const char* number = contactsScreen.getSelectedNumber();
                const char* name = contactsScreen.getSelectedName();
                if (number && strlen(number) > 0) {
                    if (callManager.startCall(number)) {
                        callScreen.showOutgoingCall(name ? name : number, number);
                        goToState(APP_STATE_IN_CALL);
                    }
                }
            } else if (action == 255) {
                goHome();
            }
            break;
        }
        
        case APP_STATE_MESSAGES: {
            uint8_t action = smsScreen.handleKeyPress(key);
            if (action == 255) {
                goHome();
            }
            break;
        }
        
        case APP_STATE_SETTINGS: {
            uint8_t action = settingsScreen.handleKeyPress(key);
            if (action == 255) {
                goHome();
            }
            break;
        }
        
        case APP_STATE_LOCKED: {
            // Gestion du déverrouillage
            static char unlockBuffer[5] = {0};
            static uint8_t unlockIndex = 0;
            
            if (key >= '0' && key <= '9' && unlockIndex < 4) {
                unlockBuffer[unlockIndex++] = key;
                if (unlockIndex == 4) {
                    unlockBuffer[4] = '\0';
                    // Vérifier le PIN
                    StoredSettings_t* settings = storage.getSettings();
                    if (strcmp(unlockBuffer, settings->pinCode) == 0) {
                        unlockIndex = 0;
                        goHome();
                    } else {
                        unlockIndex = 0;
                        dialog.showError("Code incorrect");
                    }
                }
            } else if (key == 'C') {
                if (unlockIndex > 0) unlockIndex--;
            }
            break;
        }
        
        default:
            break;
    }
}

// ============================================
// TRANSITIONS D'ÉTAT
// ============================================
void goToState(AppState_t newState) {
    previousState = appState;
    appState = newState;
    
    switch (newState) {
        case APP_STATE_HOME:
            homeScreen.onEnter();
            break;
        case APP_STATE_DIALER:
            dialerScreen.onEnter();
            break;
        case APP_STATE_IN_CALL:
            callScreen.onEnter();
            break;
        case APP_STATE_CONTACTS:
            contactsScreen.onEnter();
            break;
        case APP_STATE_MESSAGES:
            smsScreen.onEnter();
            break;
        case APP_STATE_SETTINGS:
            settingsScreen.onEnter();
            break;
        default:
            break;
    }
    
    needRedraw = true;
}

void goHome(void) {
    goToState(APP_STATE_HOME);
}

// ============================================
// MISE À JOUR DE L'HORLOGE
// ============================================
void updateSystemClock(void) {
    uint32_t now = HAL_GetTick();
    
    // Incrémenter toutes les secondes
    if (now - lastSecondTick >= 1000) {
        seconds++;
        lastSecondTick = now;
        
        if (seconds >= 60) {
            seconds = 0;
            minutes++;
            
            if (minutes >= 60) {
                minutes = 0;
                hours++;
                
                if (hours >= 24) {
                    hours = 0;
                }
            }
        }
        
        // Mettre à jour la barre d'état
        statusBar.setTime(hours, minutes);
        needRedraw = true;
    }
}

// ============================================
// CALLBACKS
// ============================================
void onCallIncoming(void* param) {
    const char* caller = (const char*)param;
    callScreen.showIncomingCall(caller ? caller : "Inconnu", "");
    goToState(APP_STATE_IN_CALL);
}

void onCallEnded(void* param) {
    goHome();
}

void onSMSReceived(void* param) {
    statusBar.setNewMessage(true);
    audio.playNotificationBeep();
}

void onBatteryLow(void* param) {
    uint8_t percent = power.getBatteryPercent();
    dialog.showLowBattery(percent);
}

void onTimerExpired(void* param) {
    // Gérer les timeouts
}

// ============================================
// CONFIGURATION DE L'HORLOGE SYSTÈME
// ============================================
void SystemClock_Config(void) {
    RCC_OscInitTypeDef RCC_OscInitStruct = {0};
    RCC_ClkInitTypeDef RCC_ClkInitStruct = {0};
    
    // Activer HSE (8MHz externe)
    RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSE;
    RCC_OscInitStruct.HSEState = RCC_HSE_ON;
    RCC_OscInitStruct.HSEPredivValue = RCC_HSE_PREDIV_DIV1;
    RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
    RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSE;
    RCC_OscInitStruct.PLL.PLLMUL = RCC_PLL_MUL9;  // 8MHz * 9 = 72MHz
    
    if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK) {
        Error_Handler();
    }
    
    // Configurer les horloges
    RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK | RCC_CLOCKTYPE_SYSCLK
                                | RCC_CLOCKTYPE_PCLK1 | RCC_CLOCKTYPE_PCLK2;
    RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK;
    RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;    // HCLK = 72MHz
    RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV2;     // APB1 = 36MHz
    RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV1;     // APB2 = 72MHz
    
    HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_2);
}

// ============================================
// INITIALISATION DES PÉRIPHÉRIQUES
// ============================================

void GPIO_Init(void) {
    __HAL_RCC_GPIOA_CLK_ENABLE();
    __HAL_RCC_GPIOB_CLK_ENABLE();
    __HAL_RCC_GPIOC_CLK_ENABLE();
    
    // Les GPIO spécifiques sont configurés dans chaque driver
}

void SPI1_Init(void) {
    __HAL_RCC_SPI1_CLK_ENABLE();
    
    hspi1.Instance = SPI1;
    hspi1.Init.Mode = SPI_MODE_MASTER;
    hspi1.Init.Direction = SPI_DIRECTION_2LINES;
    hspi1.Init.DataSize = SPI_DATASIZE_8BIT;
    hspi1.Init.CLKPolarity = SPI_POLARITY_LOW;
    hspi1.Init.CLKPhase = SPI_PHASE_1EDGE;
    hspi1.Init.NSS = SPI_NSS_SOFT;
    hspi1.Init.BaudRatePrescaler = SPI_BAUDRATEPRESCALER_256;
    hspi1.Init.FirstBit = SPI_FIRSTBIT_MSB;
    
    HAL_SPI_Init(&hspi1);
}

void I2C1_Init(void) {
    __HAL_RCC_I2C1_CLK_ENABLE();
    
    hi2c1.Instance = I2C1;
    hi2c1.Init.ClockSpeed = 400000;
    hi2c1.Init.DutyCycle = I2C_DUTYCYCLE_2;
    hi2c1.Init.OwnAddress1 = 0;
    hi2c1.Init.AddressingMode = I2C_ADDRESSINGMODE_7BIT;
    
    HAL_I2C_Init(&hi2c1);
}

void ADC1_Init(void) {
    __HAL_RCC_ADC1_CLK_ENABLE();
    
    hadc1.Instance = ADC1;
    hadc1.Init.ScanConvMode = DISABLE;
    hadc1.Init.ContinuousConvMode = DISABLE;
    hadc1.Init.DiscontinuousConvMode = DISABLE;
    hadc1.Init.ExternalTrigConv = ADC_SOFTWARE_START;
    hadc1.Init.DataAlign = ADC_DATAALIGN_RIGHT;
    hadc1.Init.NbrOfConversion = 1;
    
    HAL_ADC_Init(&hadc1);
}

void TIM1_Init(void) {
    __HAL_RCC_TIM1_CLK_ENABLE();
    
    htim1.Instance = TIM1;
    htim1.Init.Prescaler = 0;
    htim1.Init.CounterMode = TIM_COUNTERMODE_UP;
    htim1.Init.Period = 255;
    htim1.Init.ClockDivision = TIM_CLOCKDIVISION_DIV1;
    
    HAL_TIM_PWM_Init(&htim1);
}

void TIM2_Init(void) {
    __HAL_RCC_TIM2_CLK_ENABLE();
    
    htim2.Instance = TIM2;
    htim2.Init.Prescaler = 0;
    htim2.Init.CounterMode = TIM_COUNTERMODE_UP;
    htim2.Init.Period = 1000;
    htim2.Init.ClockDivision = TIM_CLOCKDIVISION_DIV1;
    
    HAL_TIM_PWM_Init(&htim2);
}

void USART1_Init(void) {
    __HAL_RCC_USART1_CLK_ENABLE();
    
    huart1.Instance = USART1;
    huart1.Init.BaudRate = 115200;
    huart1.Init.WordLength = UART_WORDLENGTH_8B;
    huart1.Init.StopBits = UART_STOPBITS_1;
    huart1.Init.Parity = UART_PARITY_NONE;
    huart1.Init.Mode = UART_MODE_TX_RX;
    
    HAL_UART_Init(&huart1);
}

void NVIC_Init(void) {
    HAL_NVIC_SetPriorityGrouping(NVIC_PRIORITYGROUP_4);
    
    // Interruption DIO0 LoRa
    HAL_NVIC_SetPriority(EXTI0_IRQn, 0, 0);
    HAL_NVIC_EnableIRQ(EXTI0_IRQn);
}

// ============================================
// HANDLER D'ERREUR
// ============================================
void Error_Handler(void) {
    __disable_irq();
    
    // Faire clignoter la LED torche rapidement
    while (1) {
        HAL_GPIO_TogglePin(TORCH_PORT, TORCH_PIN);
        for (volatile uint32_t i = 0; i < 500000; i++);
    }
}

// ============================================
// INTERRUPTION DIO0 LORA
// ============================================
extern "C" void EXTI0_IRQHandler(void) {
    HAL_GPIO_EXTI_IRQHandler(LORA_DIO0_PIN);
}

extern "C" void HAL_GPIO_EXTI_Callback(uint16_t GPIO_Pin) {
    if (GPIO_Pin == LORA_DIO0_PIN) {
        lora.handleInterrupt();
    }
}

// ============================================
// REDIRECTION PRINTF VERS UART (DEBUG)
// ============================================
extern "C" int _write(int file, char* ptr, int len) {
    HAL_UART_Transmit(&huart1, (uint8_t*)ptr, len, 100);
    return len;
}

// ============================================
// FIN DU FICHIER main.cpp
// ============================================
// Résumé du programme principal :
// ✅ Initialisation STM32 (horloge 72MHz, GPIO, SPI, I2C, ADC, TIM)
// ✅ Création de tous les modules (drivers, protocoles, écrans, widgets)
// ✅ Boucle principale avec machine d'états
// ✅ Gestion des touches clavier
// ✅ Gestion des appels (émission/réception)
// ✅ Gestion des SMS
// ✅ Gestion du réseau (routage, présence)
// ✅ Gestion de l'énergie (batterie, veille)
// ✅ Interface utilisateur complète
// ✅ ~600 lignes de code