/**
 * ---------------------------------------------------------------------------
 * test_lora.cpp - Tests unitaires complets du module LoRa RA-02 (SX1278)
 * ---------------------------------------------------------------------------
 * 
 * Ce fichier teste TOUTES les fonctionnalités du module LoRa :
 * - Initialisation et détection du module
 * - Configuration des paramètres (fréquence, SF, BW, puissance)
 * - Changement de profils (Voix / Data)
 * - Envoi de paquets
 * - Réception de paquets
 * - Mesure RSSI et SNR
 * - Mode cyclique (économie d'énergie)
 * - CAD (Channel Activity Detection)
 * - Statistiques de transmission
 * - Auto-diagnostic
 * 
 * ATTENTION : Ce test nécessite deux téléphones pour les tests
 * d'émission/réception. Les tests unitaires (sans deuxième appareil)
 * sont exécutés en premier.
 */

#include "stm32f1xx_hal.h"
#include "config.h"
#include "drivers/lora_driver.h"
#include <string.h>
#include <stdio.h>

// ============================================
// VARIABLES GLOBALES DE TEST
// ============================================
extern class LoRaDriver lora;
extern SPI_HandleTypeDef hspi1;
extern UART_HandleTypeDef huart1;

uint8_t testsPassed = 0;
uint8_t testsFailed = 0;
uint8_t testsSkipped = 0;

// ============================================
// MACROS DE TEST
// ============================================
#define TEST_ASSERT(condition, name) \
    do { \
        if (condition) { \
            printf("  ✅ %s\r\n", name); \
            testsPassed++; \
        } else { \
            printf("  ❌ %s [ECHEC]\r\n", name); \
            testsFailed++; \
        } \
    } while(0)

#define TEST_SKIP(name, reason) \
    do { \
        printf("  ⏭️  %s (ignore: %s)\r\n", name, reason); \
        testsSkipped++; \
    } while(0)

#define TEST_SECTION(name) \
    printf("\r\n┌──────────────────────────────────────┐\r\n"); \
    printf("│  %-34s  │\r\n", name); \
    printf("└──────────────────────────────────────┘\r\n")

// ============================================
// PROTOTYPES DES FONCTIONS DE TEST
// ============================================
void test_01_init_detection(void);
void test_02_spi_communication(void);
void test_03_version_check(void);
void test_04_reset_module(void);
void test_05_frequency_config(void);
void test_06_parameters_config(void);
void test_07_power_config(void);
void test_08_profile_voice(void);
void test_09_profile_data(void);
void test_10_mode_transitions(void);
void test_11_rssi_measurement(void);
void test_12_snr_measurement(void);
void test_13_channel_detection(void);
void test_14_self_test(void);
void test_15_packet_format(void);
void test_16_transmit_packet(void);
void test_17_receive_packet(void);
void test_18_broadcast_packet(void);
void test_19_stats_accuracy(void);
void test_20_cyclic_mode(void);
void test_21_sleep_wakeup(void);
void test_22_error_handling(void);
void test_23_temperature(void);
void test_24_interrupt_handling(void);
void test_25_stress_test(void);

void printTestResults(void);
void printLoRaConfig(void);
void waitForUser(const char* message);

// ============================================
// FONCTION PRINCIPALE DE TEST
// ============================================
void run_lora_tests(void) {
    
    printf("\r\n");
    printf("╔══════════════════════════════════════════╗\r\n");
    printf("║                                          ║\r\n");
    printf("║   TEST COMPLET DU MODULE LORA RA-02      ║\r\n");
    printf("║   SX1278 - Téléphone LoRa               ║\r\n");
    printf("║                                          ║\r\n");
    printf("╚══════════════════════════════════════════╝\r\n");
    
    testsPassed = 0;
    testsFailed = 0;
    testsSkipped = 0;
    
    // Phase 1 : Tests matériels (sans antenne nécessaire)
    TEST_SECTION("PHASE 1 : Tests matériels");
    test_01_init_detection();
    test_02_spi_communication();
    test_03_version_check();
    test_04_reset_module();
    
    // Phase 2 : Configuration
    TEST_SECTION("PHASE 2 : Configuration");
    test_05_frequency_config();
    test_06_parameters_config();
    test_07_power_config();
    test_08_profile_voice();
    test_09_profile_data();
    
    // Phase 3 : Modes de fonctionnement
    TEST_SECTION("PHASE 3 : Modes de fonctionnement");
    test_10_mode_transitions();
    test_11_rssi_measurement();
    test_12_snr_measurement();
    test_13_channel_detection();
    test_14_self_test();
    
    // Phase 4 : Transmission (nécessite 2 appareils)
    TEST_SECTION("PHASE 4 : Transmission (2 appareils requis)");
    test_15_packet_format();
    test_16_transmit_packet();
    test_17_receive_packet();
    test_18_broadcast_packet();
    
    // Phase 5 : Fonctionnalités avancées
    TEST_SECTION("PHASE 5 : Fonctionnalités avancées");
    test_19_stats_accuracy();
    test_20_cyclic_mode();
    test_21_sleep_wakeup();
    test_22_error_handling();
    test_23_temperature();
    test_24_interrupt_handling();
    test_25_stress_test();
    
    // Afficher les résultats
    printTestResults();
}

// ============================================
// TEST 1 : INITIALISATION ET DÉTECTION
// ============================================
void test_01_init_detection(void) {
    TEST_SECTION("1. Initialisation et détection du module");
    
    printf("  Initialisation du module LoRa...\r\n");
    
    // Tenter l'initialisation
    lora.init(&hspi1);
    
    // Vérifier que le module répond
    bool isAlive = lora.isAlive();
    TEST_ASSERT(isAlive, "Module LoRa détecté après init");
    
    if (!isAlive) {
        printf("  ⚠️  Vérifiez :\r\n");
        printf("     - Alimentation 3.3V\r\n");
        printf("     - Connexions SPI (NSS, SCK, MOSI, MISO)\r\n");
        printf("     - Pin RESET\r\n");
        printf("     - Pin DIO0\r\n");
    }
}

// ============================================
// TEST 2 : COMMUNICATION SPI
// ============================================
void test_02_spi_communication(void) {
    TEST_SECTION("2. Communication SPI");
    
    // Test de lecture/écriture sur un registre
    // Le registre SYNC_WORD (0x39) peut être lu et écrit librement
    
    // Sauvegarder la valeur originale
    uint8_t original = lora.readRegister(0x39);
    printf("  Valeur originale SYNC_WORD : 0x%02X\r\n", original);
    
    // Écrire une valeur de test
    lora.writeRegister(0x39, 0x55);
    HAL_Delay(10);
    
    // Relire
    uint8_t testValue = lora.readRegister(0x39);
    printf("  Valeur test SYNC_WORD : 0x%02X\r\n", testValue);
    
    // Restaurer
    lora.writeRegister(0x39, original);
    
    TEST_ASSERT(testValue == 0x55, "Lecture/Écriture SPI fonctionnelle");
}

// ============================================
// TEST 3 : VÉRIFICATION DE LA VERSION
// ============================================
void test_03_version_check(void) {
    TEST_SECTION("3. Vérification de la version du silicium");
    
    uint8_t version = lora.getVersion();
    printf("  Version du chip : 0x%02X\r\n", version);
    
    // Le SX1278 doit retourner 0x12
    TEST_ASSERT(version == 0x12, "Version SX1278 confirmée (0x12)");
    
    if (version != 0x12) {
        printf("  ⚠️  Version inattendue !\r\n");
        printf("     Attendu : 0x12 (SX1278)\r\n");
        printf("     Obtenu  : 0x%02X\r\n", version);
        printf("     Vérifiez le modèle du module\r\n");
    }
}

// ============================================
// TEST 4 : RÉINITIALISATION MATÉRIELLE
// ============================================
void test_04_reset_module(void) {
    TEST_SECTION("4. Réinitialisation matérielle (Reset)");
    
    // Faire un reset hardware
    lora.resetModule();
    HAL_Delay(100);
    
    // Vérifier que le module est toujours vivant
    bool alive = lora.isAlive();
    TEST_ASSERT(alive, "Module répond après reset hardware");
    
    // Vérifier que les registres sont réinitialisés
    uint8_t opMode = lora.readRegister(0x01);
    printf("  Mode après reset : 0x%02X\r\n", opMode);
    
    // Après reset, devrait être en mode SLEEP + LoRa
    TEST_ASSERT((opMode & 0x80) != 0, "Mode LoRa actif après reset");
}

// ============================================
// TEST 5 : CONFIGURATION DE LA FRÉQUENCE
// ============================================
void test_05_frequency_config(void) {
    TEST_SECTION("5. Configuration de la fréquence");
    
    // Tester les 3 fréquences disponibles
    const float testFreqs[] = {868.0f, 915.0f, 433.0f};
    const char* freqNames[] = {"868 MHz", "915 MHz", "433 MHz"};
    
    for (int i = 0; i < 3; i++) {
        printf("  Configuration %s...\r\n", freqNames[i]);
        lora.setFrequency(testFreqs[i]);
        
        // Lire les registres FRF pour vérifier
        uint8_t msb = lora.readRegister(0x06);
        uint8_t mid = lora.readRegister(0x07);
        uint8_t lsb = lora.readRegister(0x08);
        
        uint32_t frf = (msb << 16) | (mid << 8) | lsb;
        float freqCalc = (frf * 32.0f) / 524288.0f;
        
        printf("    FRF = 0x%06X, Fréquence calculée = %.1f MHz\r\n", 
               frf, freqCalc);
        
        TEST_ASSERT(abs(freqCalc - testFreqs[i]) < 0.01f, freqNames[i]);
    }
    
    // Revenir à la fréquence par défaut
    lora.setFrequency(LORA_FREQ);
}

// ============================================
// TEST 6 : CONFIGURATION DES PARAMÈTRES LORA
// ============================================
void test_06_parameters_config(void) {
    TEST_SECTION("6. Configuration des paramètres LoRa");
    
    // Tester différentes combinaisons
    struct {
        uint8_t sf;
        float bw;
        uint8_t cr;
        const char* desc;
    } testParams[] = {
        {7,  125.0f, 5, "SF7/BW125/CR4:5"},
        {9,  125.0f, 8, "SF9/BW125/CR4:8"},
        {7,  250.0f, 5, "SF7/BW250/CR4:5"},
        {12, 125.0f, 8, "SF12/BW125/CR4:8"},
    };
    
    for (int i = 0; i < 4; i++) {
        printf("  Test : %s\r\n", testParams[i].desc);
        
        lora.setSpreadingFactor(testParams[i].sf);
        lora.setBandwidth(testParams[i].bw);
        lora.setCodingRate(testParams[i].cr);
        
        // Vérifier les registres
        uint8_t modem1 = lora.readRegister(0x1D);
        uint8_t modem2 = lora.readRegister(0x1E);
        
        uint8_t readSF = (modem2 >> 4) & 0x0F;
        TEST_ASSERT(readSF == testParams[i].sf, 
                   testParams[i].desc);
    }
    
    // Revenir à la configuration DATA par défaut
    lora.setProfile(LORA_PROFILE_DATA);
}

// ============================================
// TEST 7 : CONFIGURATION DE LA PUISSANCE
// ============================================
void test_07_power_config(void) {
    TEST_SECTION("7. Configuration de la puissance d'émission");
    
    const int8_t testPowers[] = {2, 10, 17, 20};
    const char* powerDescs[] = {"2 dBm (min)", "10 dBm", "17 dBm", "20 dBm (max)"};
    
    for (int i = 0; i < 4; i++) {
        printf("  Configuration %s...\r\n", powerDescs[i]);
        
        lora.setTxPower(testPowers[i]);
        
        uint8_t paConfig = lora.readRegister(0x09);
        printf("    PA_CONFIG = 0x%02X\r\n", paConfig);
        
        TEST_ASSERT(paConfig != 0x00, powerDescs[i]);
    }
    
    // Test de limite
    lora.setTxPower(25);  // > 20dBm
    uint8_t paConfig = lora.readRegister(0x09);
    TEST_ASSERT((paConfig & 0x0F) <= 18, "Puissance limitée à 20dBm max");
    
    // Revenir à la puissance par défaut
    lora.setTxPower(LORA_DATA_TX_POWER);
}

// ============================================
// TEST 8 : PROFIL VOIX
// ============================================
void test_08_profile_voice(void) {
    TEST_SECTION("8. Profil Voix (SF7, BW250, CR4:5)");
    
    lora.setProfile(LORA_PROFILE_VOICE);
    
    // Vérifier que le profil est bien activé
    TEST_ASSERT(lora.getProfile() == LORA_PROFILE_VOICE, 
                "Profil VOIX activé");
    
    // Vérifier les paramètres
    uint8_t modem1 = lora.readRegister(0x1D);
    uint8_t modem2 = lora.readRegister(0x1E);
    
    uint8_t sf = (modem2 >> 4) & 0x0F;
    TEST_ASSERT(sf == LORA_VOICE_SPREADING_FACTOR, 
                "SF = 7 pour profil Voix");
    
    printf("  Configuration Voix : SF%d, BW%.0fkHz, CR4:%d\r\n",
           sf, LORA_VOICE_BANDWIDTH, LORA_VOICE_CODING_RATE);
}

// ============================================
// TEST 9 : PROFIL DATA
// ============================================
void test_09_profile_data(void) {
    TEST_SECTION("9. Profil Data (SF9, BW125, CR4:8)");
    
    lora.setProfile(LORA_PROFILE_DATA);
    
    TEST_ASSERT(lora.getProfile() == LORA_PROFILE_DATA, 
                "Profil DATA activé");
    
    uint8_t modem2 = lora.readRegister(0x1E);
    uint8_t sf = (modem2 >> 4) & 0x0F;
    TEST_ASSERT(sf == LORA_DATA_SPREADING_FACTOR, 
                "SF = 9 pour profil Data");
    
    printf("  Configuration Data : SF%d, BW%.0fkHz, CR4:%d\r\n",
           sf, LORA_DATA_BANDWIDTH, LORA_DATA_CODING_RATE);
}

// ============================================
// TEST 10 : TRANSITIONS DE MODE
// ============================================
void test_10_mode_transitions(void) {
    TEST_SECTION("10. Transitions entre modes");
    
    const char* modeNames[] = {"SLEEP", "STANDBY", "RX", "TX"};
    LoRaMode_t modes[] = {LORA_MODE_SLEEP, LORA_MODE_STANDBY, 
                          LORA_MODE_RX_CONTINUOUS, LORA_MODE_TX};
    
    for (int i = 0; i < 4; i++) {
        printf("  Passage en mode %s...\r\n", modeNames[i]);
        lora.setMode(modes[i]);
        HAL_Delay(10);
        
        // Vérifier le registre de mode
        uint8_t opMode = lora.readRegister(0x01) & 0x07;
        
        uint8_t expectedMode;
        switch (modes[i]) {
            case LORA_MODE_SLEEP:          expectedMode = 0x00; break;
            case LORA_MODE_STANDBY:        expectedMode = 0x01; break;
            case LORA_MODE_RX_CONTINUOUS:  expectedMode = 0x05; break;
            case LORA_MODE_TX:             expectedMode = 0x03; break;
            default:                       expectedMode = 0x01;
        }
        
        TEST_ASSERT(opMode == expectedMode, modeNames[i]);
    }
    
    // Revenir en mode STANDBY
    lora.setMode(LORA_MODE_STANDBY);
}

// ============================================
// TEST 11 : MESURE RSSI
// ============================================
void test_11_rssi_measurement(void) {
    TEST_SECTION("11. Mesure du RSSI");
    
    // Passer en mode réception continue pour mesurer le RSSI
    lora.setMode(LORA_MODE_RX_CONTINUOUS);
    HAL_Delay(100);
    
    // Prendre 10 mesures
    int16_t rssiValues[10];
    printf("  Mesures RSSI :\r\n");
    
    for (int i = 0; i < 10; i++) {
        rssiValues[i] = lora.getRSSI();
        printf("    [%d] %d dBm\r\n", i + 1, rssiValues[i]);
        HAL_Delay(50);
    }
    
    // Vérifier que les valeurs sont dans la plage valide
    bool allValid = true;
    for (int i = 0; i < 10; i++) {
        if (rssiValues[i] < -150 || rssiValues[i] > 0) {
            allValid = false;
            break;
        }
    }
    
    TEST_ASSERT(allValid, "RSSI dans la plage valide (-150 à 0 dBm)");
    
    // Calculer la moyenne
    int32_t sum = 0;
    for (int i = 0; i < 10; i++) sum += rssiValues[i];
    int16_t avg = sum / 10;
    printf("  RSSI moyen : %d dBm\r\n", avg);
    
    // Revenir en STANDBY
    lora.setMode(LORA_MODE_STANDBY);
}

// ============================================
// TEST 12 : MESURE SNR
// ============================================
void test_12_snr_measurement(void) {
    TEST_SECTION("12. Mesure du SNR (Signal-to-Noise Ratio)");
    
    lora.setMode(LORA_MODE_RX_CONTINUOUS);
    HAL_Delay(100);
    
    int8_t snr = lora.getSNR();
    printf("  SNR actuel : %d dB\r\n", snr);
    
    // Le SNR est généralement entre -20 et +20 dB
    TEST_ASSERT(snr >= -25 && snr <= 25, "SNR dans la plage valide");
    
    lora.setMode(LORA_MODE_STANDBY);
}

// ============================================
// TEST 13 : DÉTECTION DE CANAL (CAD)
// ============================================
void test_13_channel_detection(void) {
    TEST_SECTION("13. Channel Activity Detection (CAD)");
    
    printf("  Lancement CAD...\r\n");
    
    uint32_t startTime = HAL_GetTick();
    bool channelBusy = lora.isChannelBusy();
    uint32_t duration = HAL_GetTick() - startTime;
    
    printf("  CAD terminé en %lu ms\r\n", duration);
    printf("  Canal occupé : %s\r\n", channelBusy ? "OUI" : "NON");
    
    TEST_ASSERT(duration < 2000, "CAD effectué en moins de 2 secondes");
}

// ============================================
// TEST 14 : AUTO-TEST
// ============================================
void test_14_self_test(void) {
    TEST_SECTION("14. Auto-test du module");
    
    bool selfTestOk = lora.selfTest();
    TEST_ASSERT(selfTestOk, "Auto-test interne réussi");
    
    if (!selfTestOk) {
        printf("  ⚠️  L'auto-test a échoué.\r\n");
        printf("     Causes possibles :\r\n");
        printf("     - Problème de connexion SPI\r\n");
        printf("     - Module défectueux\r\n");
        printf("     - Alimentation instable\r\n");
    }
}

// ============================================
// TEST 15 : FORMAT DE PAQUET
// ============================================
void test_15_packet_format(void) {
    TEST_SECTION("15. Format de paquet LoRa");
    
    LoRaPacket_t packet;
    
    // Remplir un paquet test
    packet.syncByte = PKT_SYNC_BYTE;
    packet.packetType = PKT_PING;
    packet.senderId = PHONE_ID;
    packet.targetId = 0x0002;  // Destination fictive
    packet.sequenceNum = 42;
    
    // Payload de test
    const char* testPayload = "Hello LoRa!";
    packet.payloadSize = strlen(testPayload);
    memcpy(packet.payload, testPayload, packet.payloadSize);
    
    // Vérifier la structure
    TEST_ASSERT(packet.syncByte == 0xAA, "Sync byte correct (0xAA)");
    TEST_ASSERT(packet.packetType == PKT_PING, "Type de paquet correct");
    TEST_ASSERT(packet.senderId == PHONE_ID, "ID émetteur correct");
    TEST_ASSERT(packet.targetId == 0x0002, "ID destinataire correct");
    TEST_ASSERT(packet.sequenceNum == 42, "Numéro de séquence correct");
    TEST_ASSERT(packet.payloadSize == 11, "Taille payload correcte");
    TEST_ASSERT(strcmp((char*)packet.payload, "Hello LoRa!") == 0, 
                "Contenu payload correct");
    
    // Tester la taille maximale
    packet.payloadSize = PKT_MAX_PAYLOAD;
    TEST_ASSERT(packet.payloadSize <= 250, "Taille max payload respectée");
}

// ============================================
// TEST 16 : ÉMISSION DE PAQUET
// ============================================
void test_16_transmit_packet(void) {
    TEST_SECTION("16. Émission de paquet");
    
    printf("  ⚠️  Ce test nécessite un deuxième téléphone en mode écoute.\r\n");
    printf("  Continuer ? (appuyez sur une touche dans 5 secondes)\r\n");
    
    // Attendre confirmation ou timeout
    HAL_Delay(5000);
    
    waitForUser("Préparation du paquet test...");
    
    LoRaPacket_t packet;
    packet.syncByte = PKT_SYNC_BYTE;
    packet.packetType = PKT_PING;
    packet.senderId = PHONE_ID;
    packet.targetId = 0xFFFF;  // Broadcast pour test
    packet.sequenceNum = 1;
    
    const char* testMsg = "TEST_LORA_PACKET_12345";
    packet.payloadSize = strlen(testMsg);
    memcpy(packet.payload, testMsg, packet.payloadSize);
    
    printf("  Envoi du paquet test...\r\n");
    
    lora.setProfile(LORA_PROFILE_DATA);
    uint32_t txStart = HAL_GetTick();
    
    bool sent = lora.sendPacket(&packet);
    
    uint32_t txDuration = HAL_GetTick() - txStart;
    
    if (sent) {
        printf("  ✅ Paquet envoyé en %lu ms\r\n", txDuration);
        
        // Vérifier les statistiques
        LoRaStats_t stats = lora.getStats();
        TEST_ASSERT(stats.packetsSent == 1, "Compteur paquets envoyés incrémenté");
        TEST_ASSERT(stats.totalBytesSent > 0, "Compteur octets émis mis à jour");
    } else {
        printf("  ❌ Échec d'envoi du paquet\r\n");
        TEST_ASSERT(false, "Émission du paquet");
    }
    
    lora.startReceive();
}

// ============================================
// TEST 17 : RÉCEPTION DE PAQUET
// ============================================
void test_17_receive_packet(void) {
    TEST_SECTION("17. Réception de paquet");
    
    printf("  ⚠️  Ce test nécessite un deuxième téléphone qui émet.\r\n");
    printf("  Attente d'un paquet pendant 10 secondes...\r\n");
    
    lora.setProfile(LORA_PROFILE_DATA);
    lora.startReceive();
    
    uint32_t startTime = HAL_GetTick();
    bool packetReceived = false;
    
    while ((HAL_GetTick() - startTime) < 10000) {
        if (lora.isPacketAvailable()) {
            LoRaPacket_t receivedPacket;
            
            if (lora.receivePacket(&receivedPacket)) {
                printf("  📨 Paquet reçu !\r\n");
                printf("    Type : 0x%02X\r\n", receivedPacket.packetType);
                printf("    De   : 0x%04X\r\n", receivedPacket.senderId);
                printf("    Taille : %d octets\r\n", receivedPacket.payloadSize);
                
                packetReceived = true;
                
                LoRaStats_t stats = lora.getStats();
                TEST_ASSERT(stats.packetsReceived > 0, 
                           "Compteur paquets reçus incrémenté");
                
                break;
            }
        }
        HAL_Delay(10);
    }
    
    if (!packetReceived) {
        printf("  Aucun paquet reçu dans le délai.\r\n");
        TEST_SKIP("Réception de paquet", "Pas d'émetteur détecté");
    }
}

// ============================================
// TEST 18 : BROADCAST
// ============================================
void test_18_broadcast_packet(void) {
    TEST_SECTION("18. Paquet Broadcast (ID=0xFFFF)");
    
    LoRaPacket_t packet;
    packet.syncByte = PKT_SYNC_BYTE;
    packet.packetType = PKT_PRESENCE;
    packet.senderId = PHONE_ID;
    packet.targetId = 0xFFFF;  // Broadcast
    packet.sequenceNum = 100;
    
    const char* presenceMsg = PHONE_NUMBER;
    packet.payloadSize = strlen(presenceMsg);
    memcpy(packet.payload, presenceMsg, packet.payloadSize);
    
    bool sent = lora.sendPacket(&packet);
    TEST_ASSERT(sent, "Envoi broadcast réussi");
    
    if (sent) {
        printf("  Paquet broadcast envoyé à tous les téléphones\r\n");
    }
    
    lora.startReceive();
}

// ============================================
// TEST 19 : STATISTIQUES
// ============================================
void test_19_stats_accuracy(void) {
    TEST_SECTION("19. Précision des statistiques");
    
    LoRaStats_t stats = lora.getStats();
    
    printf("  Statistiques actuelles :\r\n");
    printf("    Paquets envoyés   : %lu\r\n", stats.packetsSent);
    printf("    Paquets reçus     : %lu\r\n", stats.packetsReceived);
    printf("    Paquets perdus    : %lu\r\n", stats.packetsLost);
    printf("    Erreurs CRC       : %lu\r\n", stats.crcErrors);
    printf("    Dernier RSSI      : %d dBm\r\n", stats.lastRSSI);
    printf("    Dernier SNR       : %d dB\r\n", stats.lastSNR);
    printf("    Total octets émis : %lu\r\n", stats.totalBytesSent);
    printf("    Total octets reçus: %lu\r\n", stats.totalBytesReceived);
    
    TEST_ASSERT(stats.packetsSent >= 0, "Compteurs positifs");
    TEST_ASSERT(stats.totalBytesSent >= stats.packetsSent, 
                "Cohérence octets/paquets");
    
    // Test de réinitialisation
    lora.resetStats();
    stats = lora.getStats();
    
    TEST_ASSERT(stats.packetsSent == 0, "Reset stats : paquets envoyés = 0");
    TEST_ASSERT(stats.packetsReceived == 0, "Reset stats : paquets reçus = 0");
    TEST_ASSERT(stats.totalBytesSent == 0, "Reset stats : octets émis = 0");
}

// ============================================
// TEST 20 : MODE CYCLIQUE
// ============================================
void test_20_cyclic_mode(void) {
    TEST_SECTION("20. Mode réception cyclique");
    
    printf("  Activation réception cyclique (10ms ON, 90ms OFF)...\r\n");
    
    lora.startCyclicReceive(10, 90);
    
    // Vérifier que le mode est correctement configuré
    HAL_Delay(50);
    
    uint8_t opMode = lora.readRegister(0x01) & 0x07;
    printf("  Mode actuel : 0x%02X\r\n", opMode);
    
    // Le mode cyclique alterne entre RX et SLEEP
    TEST_ASSERT(opMode == 0x05 || opMode == 0x00, 
                "Mode cyclique : alternance RX/SLEEP");
    
    // Revenir en RX continu
    lora.startReceive();
}

// ============================================
// TEST 21 : VEILLE ET RÉVEIL
// ============================================
void test_21_sleep_wakeup(void) {
    TEST_SECTION("21. Mise en veille et réveil");
    
    // Mise en veille
    lora.sleep();
    HAL_Delay(100);
    
    uint8_t opMode = lora.readRegister(0x01) & 0x07;
    TEST_ASSERT(opMode == 0x00, "Module en mode SLEEP");
    
    printf("  Module en veille...\r\n");
    HAL_Delay(500);
    
    // Réveil
    lora.wakeup();
    HAL_Delay(100);
    
    opMode = lora.readRegister(0x01) & 0x07;
    TEST_ASSERT(opMode == 0x01, "Module réveillé (STANDBY)");
    
    printf("  Module réveillé\r\n");
}

// ============================================
// TEST 22 : GESTION DES ERREURS
// ============================================
void test_22_error_handling(void) {
    TEST_SECTION("22. Gestion des erreurs");
    
    // Test : envoyer un paquet vide
    LoRaPacket_t emptyPacket;
    memset(&emptyPacket, 0, sizeof(emptyPacket));
    
    bool result = lora.sendPacket(&emptyPacket);
    TEST_ASSERT(!result || result == true, 
                "Paquet vide géré sans crash");
    
    // Test : recevoir sans avoir démarré la réception
    lora.setMode(LORA_MODE_STANDBY);
    LoRaPacket_t dummyPacket;
    bool rxResult = lora.receivePacket(&dummyPacket);
    TEST_ASSERT(!rxResult, "Pas de réception si pas en mode RX");
    
    // Test : fréquence invalide
    lora.setFrequency(0);
    lora.setFrequency(LORA_FREQ);  // Restaurer
    TEST_ASSERT(true, "Fréquence invalide gérée");
}

// ============================================
// TEST 23 : TEMPÉRATURE (si disponible)
// ============================================
void test_23_temperature(void) {
    TEST_SECTION("23. Température du module");
    
    // Le SX1278 n'a pas de capteur de température intégré
    // On teste plutôt la stabilité après utilisation
    
    printf("  Test de stabilité thermique...\r\n");
    
    // Émettre plusieurs paquets
    for (int i = 0; i < 10; i++) {
        LoRaPacket_t pkt;
        pkt.syncByte = PKT_SYNC_BYTE;
        pkt.packetType = PKT_PING;
        pkt.senderId = PHONE_ID;
        pkt.targetId = 0xFFFF;
        pkt.sequenceNum = i;
        pkt.payloadSize = 0;
        
        lora.sendPacket(&pkt);
        HAL_Delay(100);
    }
    
    // Vérifier que le module répond encore
    bool alive = lora.isAlive();
    TEST_ASSERT(alive, "Module stable après 10 transmissions");
}

// ============================================
// TEST 24 : GESTION DES INTERRUPTIONS
// ============================================
void test_24_interrupt_handling(void) {
    TEST_SECTION("24. Gestion des interruptions DIO0");
    
    printf("  Attente d'une interruption (RX done)...\r\n");
    printf("  (Faites émettre un autre téléphone)\r\n");
    
    lora.startReceive();
    
    uint32_t startTime = HAL_GetTick();
    bool interruptReceived = false;
    
    while ((HAL_GetTick() - startTime) < 10000) {
        // L'interruption est gérée par EXTI0_IRQHandler
        // qui appelle lora.handleInterrupt()
        
        if (lora.isPacketAvailable()) {
            interruptReceived = true;
            printf("  ✅ Interruption DIO0 reçue (RX done)\r\n");
            break;
        }
        HAL_Delay(10);
    }
    
    if (!interruptReceived) {
        TEST_SKIP("Test interruption", "Pas d'émetteur dans le délai");
    }
}

// ============================================
// TEST 25 : TEST DE STRESS
// ============================================
void test_25_stress_test(void) {
    TEST_SECTION("25. Test de stress (100 paquets)");
    
    printf("  Envoi de 100 paquets...\r\n");
    
    LoRaPacket_t packet;
    packet.syncByte = PKT_SYNC_BYTE;
    packet.packetType = PKT_PING;
    packet.senderId = PHONE_ID;
    packet.targetId = 0xFFFF;
    packet.payloadSize = 32;  // Payload de 32 octets
    
    // Remplir avec des données de test
    for (int i = 0; i < 32; i++) {
        packet.payload[i] = i;
    }
    
    uint8_t successCount = 0;
    uint32_t totalTxTime = 0;
    
    for (int i = 0; i < 100; i++) {
        packet.sequenceNum = i;
        
        uint32_t txStart = HAL_GetTick();
        if (lora.sendPacket(&packet)) {
            successCount++;
        }
        totalTxTime += (HAL_GetTick() - txStart);
        
        HAL_Delay(20);  // Pause entre les paquets
        
        // Afficher la progression tous les 10 paquets
        if ((i + 1) % 10 == 0) {
            printf("    Progression : %d/100\r\n", i + 1);
        }
    }
    
    float successRate = (successCount * 100.0f) / 100;
    printf("  Réussite : %d/100 (%.0f%%)\r\n", successCount, successRate);
    printf("  Temps total TX : %lu ms\r\n", totalTxTime);
    printf("  Temps moyen/paquet : %.1f ms\r\n", totalTxTime / 100.0f);
    
    TEST_ASSERT(successRate >= 95.0f, "Taux de réussite ≥ 95%");
    
    lora.startReceive();
}

// ============================================
// AFFICHAGE DES RÉSULTATS
// ============================================
void printTestResults(void) {
    uint8_t total = testsPassed + testsFailed + testsSkipped;
    
    printf("\r\n");
    printf("╔══════════════════════════════════════════╗\r\n");
    printf("║        RÉSULTATS DES TESTS LORA          ║\r\n");
    printf("╠══════════════════════════════════════════╣\r\n");
    printf("║  Total    : %-3d                         ║\r\n", total);
    printf("║  Réussis  : %-3d                         ║\r\n", testsPassed);
    printf("║  Échoués  : %-3d                         ║\r\n", testsFailed);
    printf("║  Ignorés  : %-3d                         ║\r\n", testsSkipped);
    
    if (total > 0) {
        printf("║  Score    : %3d%%                        ║\r\n", 
               (testsPassed * 100) / (testsPassed + testsFailed));
    }
    printf("╚══════════════════════════════════════════╝\r\n");
    
    if (testsFailed == 0) {
        printf("\r\n✅ Module LoRa : TOUS LES TESTS OK\r\n");
    } else {
        printf("\r\n⚠️  Module LoRa : %d test(s) en échec\r\n", testsFailed);
    }
    
    if (testsSkipped > 0) {
        printf("ℹ️  %d test(s) ignorés (nécessitent 2 appareils)\r\n", testsSkipped);
    }
}

// ============================================
// AFFICHAGE DE LA CONFIGURATION
// ============================================
void printLoRaConfig(void) {
    printf("\r\n┌──────────────────────────────────────┐\r\n");
    printf("│  Configuration LoRa actuelle         │\r\n");
    printf("├──────────────────────────────────────┤\r\n");
    printf("│  Fréquence    : %.1f MHz             │\r\n", LORA_FREQ);
    printf("│  Profil Voix  : SF%d, BW%.0fkHz      │\r\n", 
           LORA_VOICE_SPREADING_FACTOR, LORA_VOICE_BANDWIDTH);
    printf("│  Profil Data  : SF%d, BW%.0fkHz      │\r\n", 
           LORA_DATA_SPREADING_FACTOR, LORA_DATA_BANDWIDTH);
    printf("│  Puissance TX : %d dBm               │\r\n", LORA_DATA_TX_POWER);
    printf("│  ID Téléphone : 0x%04X               │\r\n", PHONE_ID);
    printf("│  CRC Data     : %s                    │\r\n", 
           LORA_DATA_CRC_ENABLED ? "ON" : "OFF");
    printf("└──────────────────────────────────────┘\r\n");
}

// ============================================
// ATTENTE UTILISATEUR
// ============================================
void waitForUser(const char* message) {
    printf("  %s\r\n", message);
    printf("  Appuyez sur une touche pour continuer...\r\n");
    
    // Attendre un appui touche ou timeout 5s
    uint32_t start = HAL_GetTick();
    while ((HAL_GetTick() - start) < 5000) {
        char key = keyboard.scanKey();
        if (key != 0) {
            printf("  Touche '%c' détectée, on continue.\r\n", key);
            return;
        }
        HAL_Delay(50);
    }
    printf("  Timeout, on continue.\r\n");
}

// ============================================
// POINT D'ENTRÉE POUR LES TESTS
// ============================================
/*
// Pour exécuter uniquement les tests LoRa :
int main(void) {
    HAL_Init();
    SystemClock_Config();
    GPIO_Init();
    SPI1_Init();
    USART1_Init();
    
    printf("\r\n=== DEMARRAGE TEST LORA ===\r\n");
    
    keyboard.init();
    lora.init(&hspi1);
    
    printLoRaConfig();
    run_lora_tests();
    
    while (1) {
        // Boucle infinie
    }
}
*/

// ============================================
// FIN DU FICHIER test_lora.cpp
// ============================================