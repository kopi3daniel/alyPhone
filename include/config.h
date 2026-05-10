/**
 * config.h - Configuration globale du Téléphone LoRa
 * 
 * Ce fichier contient TOUTES les définitions du projet :
 * - Brochage STM32F103C8T6
 * - Paramètres LoRa
 * - Paramètres audio
 * - Paramètres énergie
 * - Protocoles
 * - Interface utilisateur
 */

#ifndef CONFIG_H
#define CONFIG_H

#include "stm32f1xx_hal.h"
#include <string.h>
#include <stdlib.h>
#include <stdio.h>

// ============================================
// 1. IDENTITÉ DU TÉLÉPHONE
// ============================================
// CHANGER CES VALEURS POUR CHAQUE TÉLÉPHONE !
#define PHONE_ID                    0x0001
#define PHONE_NUMBER                "0001"
#define PHONE_NAME                  "LoRaPhone_V1"

// ============================================
// 2. BROCHAGE STM32F103C8T6 (Blue Pill)
// ============================================

// --- Module LoRa RA-02 (SPI1) ---
#define LORA_SPI                    SPI1
#define LORA_SPI_CLK_ENABLE         __HAL_RCC_SPI1_CLK_ENABLE
#define LORA_NSS_PORT               GPIOA
#define LORA_NSS_PIN                GPIO_PIN_4
#define LORA_SCK_PORT               GPIOA
#define LORA_SCK_PIN                GPIO_PIN_5
#define LORA_MISO_PORT              GPIOA
#define LORA_MISO_PIN               GPIO_PIN_6
#define LORA_MOSI_PORT              GPIOA
#define LORA_MOSI_PIN               GPIO_PIN_7
#define LORA_DIO0_PORT              GPIOA
#define LORA_DIO0_PIN               GPIO_PIN_0
#define LORA_DIO0_IRQn              EXTI0_IRQn
#define LORA_RST_PORT               GPIOA
#define LORA_RST_PIN                GPIO_PIN_2

// --- Écran OLED 1.3" (I2C1) ---
#define OLED_I2C                    I2C1
#define OLED_I2C_CLK_ENABLE         __HAL_RCC_I2C1_CLK_ENABLE
#define OLED_SDA_PORT               GPIOB
#define OLED_SDA_PIN                GPIO_PIN_7
#define OLED_SCL_PORT               GPIOB
#define OLED_SCL_PIN                GPIO_PIN_6
#define OLED_ADDRESS                0x3C
#define OLED_WIDTH                  128
#define OLED_HEIGHT                 64

// --- Clavier 4x6 (10 pins GPIO) ---
#define KEYPAD_ROWS                 6
#define KEYPAD_COLS                 4

// Lignes (Output) : PB12, PB13, PB14, PB15, PA8, PA9
#define KEYPAD_ROW_PORT             GPIOB
#define KEYPAD_ROW0_PIN             GPIO_PIN_12
#define KEYPAD_ROW1_PIN             GPIO_PIN_13
#define KEYPAD_ROW2_PIN             GPIO_PIN_14
#define KEYPAD_ROW3_PIN             GPIO_PIN_15
// Les 2 dernières lignes sur GPIOA
#define KEYPAD_ROW4_PORT            GPIOA
#define KEYPAD_ROW4_PIN             GPIO_PIN_8
#define KEYPAD_ROW5_PORT            GPIOA
#define KEYPAD_ROW5_PIN             GPIO_PIN_9

// Colonnes (Input) : PB3, PB4, PB5, PA10
#define KEYPAD_COL_PORT             GPIOB
#define KEYPAD_COL0_PIN             GPIO_PIN_3
#define KEYPAD_COL1_PIN             GPIO_PIN_4
#define KEYPAD_COL2_PIN             GPIO_PIN_5
#define KEYPAD_COL3_PORT            GPIOA
#define KEYPAD_COL3_PIN             GPIO_PIN_10

// --- Audio ---
#define AUDIO_ADC                   ADC1
#define AUDIO_ADC_CLK_ENABLE        __HAL_RCC_ADC1_CLK_ENABLE
#define AUDIO_ADC_CHANNEL           ADC_CHANNEL_1
#define AUDIO_MIC_PORT              GPIOA
#define AUDIO_MIC_PIN               GPIO_PIN_1

#define AUDIO_SPK_TIM               TIM1
#define AUDIO_SPK_TIM_CLK_ENABLE    __HAL_RCC_TIM1_CLK_ENABLE
#define AUDIO_SPK_CHANNEL           TIM_CHANNEL_1
#define AUDIO_SPK_PORT              GPIOA
#define AUDIO_SPK_PIN               GPIO_PIN_8

// --- LED Torche (PWM) ---
#define TORCH_TIM                   TIM2
#define TORCH_TIM_CLK_ENABLE        __HAL_RCC_TIM2_CLK_ENABLE
#define TORCH_CHANNEL               TIM_CHANNEL_2
#define TORCH_PORT                  GPIOC
#define TORCH_PIN                   GPIO_PIN_13

// --- Boutons physiques ---
#define BTN_CALL_PORT               GPIOB      // VERT = Appeler/Décrocher
#define BTN_CALL_PIN                GPIO_PIN_8
#define BTN_END_PORT                GPIOB      // ROUGE = Raccrocher
#define BTN_END_PIN                 GPIO_PIN_9

// --- Buzzer et Vibreur ---
#define BUZZER_PORT                 GPIOC
#define BUZZER_PIN                  GPIO_PIN_15
#define VIBRATOR_PORT               GPIOC
#define VIBRATOR_PIN                GPIO_PIN_14

// --- Mesure batterie ---
#define BATTERY_ADC                 ADC1
#define BATTERY_ADC_CHANNEL         ADC_CHANNEL_0
#define BATTERY_ADC_PORT            GPIOA
#define BATTERY_ADC_PIN             GPIO_PIN_0

// --- Debug UART ---
#define DEBUG_UART                  USART1
#define DEBUG_UART_CLK_ENABLE       __HAL_RCC_USART1_CLK_ENABLE
#define DEBUG_TX_PORT               GPIOA
#define DEBUG_TX_PIN                GPIO_PIN_9
#define DEBUG_RX_PORT               GPIOA
#define DEBUG_RX_PIN                GPIO_PIN_10
#define DEBUG_BAUDRATE              115200

// ============================================
// 3. PARAMÈTRES LORA
// ============================================

// Fréquence (décommenter selon région)
#define LORA_FREQ                   868.0f    // Europe
//#define LORA_FREQ                 915.0f    // Amériques
//#define LORA_FREQ                 433.0f    // Afrique/Asie

// Mode Voix (privilégie vitesse pour faible latence)
#define LORA_VOICE_BANDWIDTH        250.0f
#define LORA_VOICE_SPREADING_FACTOR 7
#define LORA_VOICE_CODING_RATE      5
#define LORA_VOICE_TX_POWER         17
#define LORA_VOICE_PREAMBLE_LENGTH  8
#define LORA_VOICE_CRC_ENABLED      false

// Mode Data/SMS (privilégie fiabilité)
#define LORA_DATA_BANDWIDTH         125.0f
#define LORA_DATA_SPREADING_FACTOR  9
#define LORA_DATA_CODING_RATE       8
#define LORA_DATA_TX_POWER          17
#define LORA_DATA_PREAMBLE_LENGTH   12
#define LORA_DATA_CRC_ENABLED       true

// ============================================
// 4. PARAMÈTRES AUDIO
// ============================================

#define AUDIO_SAMPLE_RATE           8000    // 8 kHz (qualité téléphonique)
#define AUDIO_BITS_PER_SAMPLE       8       // 8 bits
#define AUDIO_BUFFER_SIZE           64      // Nombre d'échantillons par paquet
#define AUDIO_PACKET_TIME_MS        8       // (64/8000)*1000 = 8ms

// Compression ADPCM
#define ADPCM_ENABLED               true
#define ADPCM_INPUT_SIZE            64      // Entrée : 64 octets
#define ADPCM_OUTPUT_SIZE           32      // Sortie : 32 octets (ratio 2:1)

// VAD (Voice Activity Detection)
#define VAD_THRESHOLD               500     // Seuil amplitude pour détection
#define VAD_HOLD_TIME_MS            100     // Maintien transmission après silence
#define SILENCE_TIMEOUT_MS          50      // Délai avant basculement réception

// ============================================
// 5. PARAMÈTRES ÉNERGIE
// ============================================

// Seuils batterie en mV
#define BATTERY_FULL_MV             4200
#define BATTERY_75_MV               3900
#define BATTERY_50_MV               3700
#define BATTERY_25_MV               3500
#define BATTERY_LOW_MV              3400    // 15% - Avertissement
#define BATTERY_CRITICAL_MV         3200    // 5%  - Extinction imminente

// Timeouts transitions
#define TIMEOUT_SCREEN_OFF_MS       30000   // 30 secondes
#define TIMEOUT_SLEEP_MS            300000  // 5 minutes
#define TIMEOUT_STOP_MS             3600000 // 1 heure

// Modes de consommation (valeurs indicatives)
#define POWER_ACTIVE_MA             120
#define POWER_SLEEP_MA              15
#define POWER_STOP_MA               2
#define POWER_STANDBY_UA            5

// ============================================
// 6. PROTOCOLES
// ============================================

// Byte de synchronisation
#define PKT_SYNC_BYTE               0xAA

// Types de paquets
#define PKT_CALL_REQUEST            0x10
#define PKT_CALL_RINGING            0x11
#define PKT_CALL_ACCEPT             0x12
#define PKT_CALL_REJECT             0x13
#define PKT_CALL_END                0x14
#define PKT_CALL_BUSY               0x15
#define PKT_VOICE_DATA              0x20
#define PKT_SMS_TEXT                0x30
#define PKT_SMS_ACK                 0x31
#define PKT_SMS_DELIVERY            0x32
#define PKT_PING                    0x40
#define PKT_PONG                    0x41
#define PKT_PRESENCE                0x50
#define PKT_CONTACT_REQUEST         0x60
#define PKT_CONTACT_SEND            0x61

// Structure paquet standard
#define PKT_HEADER_SIZE             7       // sync+type+src_id_l+src_id_h+dst_id_l+dst_id_h+seq
#define PKT_MAX_PAYLOAD             250     // Maximum LoRa payload

// SMS
#define SMS_MAX_LENGTH              160     // Caractères max par SMS
#define SMS_MAX_CONVERSATIONS       20
#define SMS_MAX_PER_CONVERSATION    50

// ============================================
// 7. PARAMÈTRES INTERFACE
// ============================================

// Zones de l'écran OLED
#define SCREEN_WIDTH                128
#define SCREEN_HEIGHT               64
#define STATUS_BAR_Y                0
#define STATUS_BAR_HEIGHT           8
#define TITLE_BAR_Y                 10
#define TITLE_BAR_HEIGHT            10
#define CONTENT_START_Y             20
#define CONTENT_END_Y               52
#define BOTTOM_BAR_Y                54
#define BOTTOM_BAR_HEIGHT           10

// Polices (Adafruit GFX)
#define FONT_SMALL                  1
#define FONT_NORMAL                 2

// Sons (fréquence, durée ms)
#define TONE_KEY_CLICK              2000, 20
#define TONE_KEY_ERROR              200,  100
#define TONE_CALL_RING              2000, 200
#define TONE_SMS_RECEIVED           1500, 100
#define TONE_CALL_START             1000, 100
#define TONE_CALL_END               800,  200
#define TONE_LOW_BATTERY            400,  500
#define TONE_POWER_ON               1000, 50
#define TONE_POWER_OFF              500,  100

// ============================================
// 8. SÉCURITÉ
// ============================================

#define AES_ENABLED                 false   // Chiffrement optionnel
#define AES_KEY_SIZE                16      // 128 bits

// Clé par défaut (CHANGER absolument si AES activé)
#define AES_DEFAULT_KEY             {0x00,0x01,0x02,0x03,0x04,0x05,0x06,0x07,\
                                     0x08,0x09,0x0A,0x0B,0x0C,0x0D,0x0E,0x0F}

// Code PIN par défaut
#define DEFAULT_PIN                 "0000"
#define PIN_LENGTH                  4

// ============================================
// 9. DÉBOGAGE
// ============================================

#define DEBUG_ENABLED               true

#if DEBUG_ENABLED
    #define LOG_INFO(msg, ...)      printf("[INFO] " msg "\r\n", ##__VA_ARGS__)
    #define LOG_WARN(msg, ...)      printf("[WARN] " msg "\r\n", ##__VA_ARGS__)
    #define LOG_ERROR(msg, ...)     printf("[ERROR] " msg "\r\n", ##__VA_ARGS__)
    #define LOG_DEBUG(msg, ...)     printf("[DEBUG] " msg "\r\n", ##__VA_ARGS__)
#else
    #define LOG_INFO(msg, ...)
    #define LOG_WARN(msg, ...)
    #define LOG_ERROR(msg, ...)
    #define LOG_DEBUG(msg, ...)
#endif

// ============================================
// 10. MACROS UTILES
// ============================================

#define ARRAY_SIZE(arr)             (sizeof(arr) / sizeof(arr[0]))
#define MIN(a, b)                   ((a) < (b) ? (a) : (b))
#define MAX(a, b)                   ((a) > (b) ? (a) : (b))
#define CLAMP(x, min, max)          (MIN(MAX(x, min), max))

#endif // CONFIG_H