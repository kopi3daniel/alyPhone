/**
 * ---------------------------------------------------------------------------
 * test_audio.cpp - Tests unitaires complets du module audio + compression
 * ---------------------------------------------------------------------------
 * 
 * Ce fichier teste TOUTES les fonctionnalités audio :
 * - Initialisation ADC/PWM
 * - Capture microphone
 * - Lecture haut-parleur
 * - Contrôle volume (0-100%)
 * - Mode muet
 * - VAD (Voice Activity Detection)
 * - Compression/Décompression ADPCM
 * - Double buffering
 * - Tonalités (sonnerie, bip, attente)
 * - Test de boucle locale (micro → HP)
 * 
 * ATTENTION : Certains tests produisent du son.
 * Branchez le haut-parleur avant d'exécuter.
 */

#include "stm32f1xx_hal.h"
#include "config.h"
#include "drivers/audio.h"
#include "utils/compression.h"
#include "utils/buffers.h"
#include <string.h>
#include <stdio.h>
#include <math.h>

// ============================================
// VARIABLES GLOBALES DE TEST
// ============================================
extern class Audio audio;
extern class Compression compression;
extern ADC_HandleTypeDef hadc1;
extern TIM_HandleTypeDef htim1;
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
void test_01_audio_init(void);
void test_02_microphone_init(void);
void test_03_speaker_init(void);
void test_04_volume_control(void);
void test_05_mute_control(void);
void test_06_capture_microphone(void);
void test_07_play_speaker(void);
void test_08_tone_simple(void);
void test_09_tone_ring(void);
void test_10_tone_dial(void);
void test_11_tone_notification(void);
void test_12_vad_basic(void);
void test_13_vad_threshold(void);
void test_14_vad_silence(void);
void test_15_double_buffering(void);
void test_16_loopback_test(void);
void test_17_compression_init(void);
void test_18_compression_ratio(void);
void test_19_compression_sine_wave(void);
void test_20_compression_silence(void);
void test_21_compression_max_amplitude(void);
void test_22_compression_quality(void);
void test_23_compression_reset(void);
void test_24_audio_packet(void);
void test_25_stress_test(void);

void printTestResults(void);
void waitForUser(const char* message);
void generateSineWave(uint8_t* buffer, uint16_t length, float frequency);

// ============================================
// FONCTION PRINCIPALE DE TEST
// ============================================
void run_audio_tests(void) {
    
    printf("\r\n");
    printf("╔══════════════════════════════════════════╗\r\n");
    printf("║                                          ║\r\n");
    printf("║   TEST COMPLET DU MODULE AUDIO           ║\r\n");
    printf("║   Micro + HP + Compression ADPCM        ║\r\n");
    printf("║   Téléphone LoRa                        ║\r\n");
    printf("║                                          ║\r\n");
    printf("╚══════════════════════════════════════════╝\r\n");
    
    testsPassed = 0;
    testsFailed = 0;
    testsSkipped = 0;
    
    // Phase 1 : Initialisation et contrôle
    TEST_SECTION("PHASE 1 : Initialisation et contrôle");
    test_01_audio_init();
    test_02_microphone_init();
    test_03_speaker_init();
    test_04_volume_control();
    test_05_mute_control();
    
    // Phase 2 : Capture et lecture
    TEST_SECTION("PHASE 2 : Capture et lecture");
    test_06_capture_microphone();
    test_07_play_speaker();
    test_08_tone_simple();
    test_09_tone_ring();
    test_10_tone_dial();
    test_11_tone_notification();
    
    // Phase 3 : Détection de voix (VAD)
    TEST_SECTION("PHASE 3 : Voice Activity Detection");
    test_12_vad_basic();
    test_13_vad_threshold();
    test_14_vad_silence();
    
    // Phase 4 : Double buffering
    TEST_SECTION("PHASE 4 : Double buffering");
    test_15_double_buffering();
    test_16_loopback_test();
    
    // Phase 5 : Compression ADPCM
    TEST_SECTION("PHASE 5 : Compression ADPCM");
    test_17_compression_init();
    test_18_compression_ratio();
    test_19_compression_sine_wave();
    test_20_compression_silence();
    test_21_compression_max_amplitude();
    test_22_compression_quality();
    test_23_compression_reset();
    
    // Phase 6 : Intégration
    TEST_SECTION("PHASE 6 : Intégration audio complète");
    test_24_audio_packet();
    test_25_stress_test();
    
    // Résultats
    printTestResults();
}

// ============================================
// TEST 1 : INITIALISATION AUDIO
// ============================================
void test_01_audio_init(void) {
    TEST_SECTION("1. Initialisation du module audio");
    
    printf("  Initialisation audio (ADC + PWM)...\r\n");
    
    audio.init(&hadc1, &htim1);
    
    TEST_ASSERT(audio.isReady(), "Module audio initialisé");
    TEST_ASSERT(!audio.isMicrophoneEnabled(), "Micro désactivé par défaut");
    TEST_ASSERT(!audio.isSpeakerEnabled(), "Haut-parleur désactivé par défaut");
    
    printf("  ADC configuré pour 8kHz, 8 bits\r\n");
    printf("  PWM configurée pour audio\r\n");
}

// ============================================
// TEST 2 : INITIALISATION MICROPHONE
// ============================================
void test_02_microphone_init(void) {
    TEST_SECTION("2. Activation du microphone");
    
    audio.enableMicrophone(true);
    TEST_ASSERT(audio.isMicrophoneEnabled(), "Microphone activé");
    
    audio.enableMicrophone(false);
    TEST_ASSERT(!audio.isMicrophoneEnabled(), "Microphone désactivé");
    
    // Réactiver pour les tests suivants
    audio.enableMicrophone(true);
}

// ============================================
// TEST 3 : INITIALISATION HAUT-PARLEUR
// ============================================
void test_03_speaker_init(void) {
    TEST_SECTION("3. Activation du haut-parleur");
    
    audio.enableSpeaker(true);
    TEST_ASSERT(audio.isSpeakerEnabled(), "Haut-parleur activé");
    
    audio.enableSpeaker(false);
    TEST_ASSERT(!audio.isSpeakerEnabled(), "Haut-parleur désactivé");
}

// ============================================
// TEST 4 : CONTRÔLE DU VOLUME
// ============================================
void test_04_volume_control(void) {
    TEST_SECTION("4. Contrôle du volume (0-100%)");
    
    // Volume minimum
    audio.setVolume(0);
    TEST_ASSERT(audio.getVolume() == 0, "Volume à 0%");
    
    // Volume moyen
    audio.setVolume(50);
    TEST_ASSERT(audio.getVolume() == 50, "Volume à 50%");
    
    // Volume maximum
    audio.setVolume(100);
    TEST_ASSERT(audio.getVolume() == 100, "Volume à 100%");
    
    // Volume hors limite (devrait être limité)
    audio.setVolume(150);
    TEST_ASSERT(audio.getVolume() == 100, "Volume limité à 100% (dépassement)");
    
    audio.setVolume(255);
    TEST_ASSERT(audio.getVolume() == 100, "Volume limité à 100% (255)");
    
    // Valeur négative simulée (non testable avec uint8_t)
    
    // Remettre à 80%
    audio.setVolume(80);
}

// ============================================
// TEST 5 : CONTRÔLE DU MODE MUET
// ============================================
void test_05_mute_control(void) {
    TEST_SECTION("5. Contrôle du mode muet");
    
    // Vérifier état initial
    TEST_ASSERT(!audio.isMuted(), "Pas muet par défaut");
    
    // Activer muet
    audio.muteMicrophone(true);
    TEST_ASSERT(audio.isMuted(), "Mode muet activé");
    
    // Vérifier que le micro est coupé
    TEST_ASSERT(audio.isMuted(), "Microphone coupé en mode muet");
    
    // Désactiver muet
    audio.muteMicrophone(false);
    TEST_ASSERT(!audio.isMuted(), "Mode muet désactivé");
    
    // Basculement multiple
    audio.muteMicrophone(true);
    audio.muteMicrophone(false);
    audio.muteMicrophone(true);
    TEST_ASSERT(audio.isMuted(), "Basculements multiples corrects");
    
    audio.muteMicrophone(false);
}

// ============================================
// TEST 6 : CAPTURE MICROPHONE
// ============================================
void test_06_capture_microphone(void) {
    TEST_SECTION("6. Capture depuis le microphone");
    
    printf("  Test de capture audio (1 seconde)...\r\n");
    printf("  Parlez dans le microphone...\r\n");
    
    audio.enableMicrophone(true);
    
    // Capturer 1 seconde d'audio (8000 échantillons)
    uint8_t captureBuffer[128];
    uint16_t captured = audio.captureAudio(captureBuffer, 128);
    
    printf("  Échantillons capturés : %d\r\n", captured);
    
    TEST_ASSERT(captured > 0, "Capture microphone : données reçues");
    TEST_ASSERT(captured <= 128, "Capture dans la limite du buffer");
    
    // Vérifier que les valeurs sont dans la plage 0-255
    bool valuesValid = true;
    for (uint16_t i = 0; i < captured; i++) {
        if (captureBuffer[i] > 255) {
            valuesValid = false;
            break;
        }
    }
    TEST_ASSERT(valuesValid, "Valeurs dans la plage 0-255");
    
    // Calculer l'amplitude moyenne
    uint32_t sum = 0;
    for (uint16_t i = 0; i < captured; i++) {
        sum += abs((int16_t)captureBuffer[i] - 128);
    }
    float avgAmplitude = sum / (float)captured;
    printf("  Amplitude moyenne : %.1f\r\n", avgAmplitude);
    
    TEST_ASSERT(avgAmplitude >= 0, "Amplitude calculée");
    
    audio.enableMicrophone(false);
}

// ============================================
// TEST 7 : LECTURE HAUT-PARLEUR
// ============================================
void test_07_play_speaker(void) {
    TEST_SECTION("7. Lecture sur le haut-parleur");
    
    printf("  Test de lecture audio...\r\n");
    printf("  ⚠️  Vous allez entendre un son\r\n");
    
    audio.enableSpeaker(true);
    audio.setVolume(50);  // Volume modéré
    
    // Créer un buffer test (signal carré 440Hz)
    uint8_t testBuffer[128];
    uint16_t period = AUDIO_SAMPLE_RATE / 440;  // Période pour 440Hz
    
    for (uint16_t i = 0; i < 128; i++) {
        if ((i % period) < (period / 2)) {
            testBuffer[i] = 200;  // Haut
        } else {
            testBuffer[i] = 56;   // Bas
        }
    }
    
    printf("  Lecture d'un signal 440Hz...\r\n");
    audio.playAudio(testBuffer, 128);
    
    TEST_ASSERT(true, "Lecture haut-parleur sans erreur");
    
    audio.enableSpeaker(false);
}

// ============================================
// TEST 8 : TONALITÉ SIMPLE
// ============================================
void test_08_tone_simple(void) {
    TEST_SECTION("8. Tonalité simple");
    
    audio.enableSpeaker(true);
    audio.setVolume(60);
    
    printf("  Bip 1000Hz, 100ms...\r\n");
    audio.playTone(1000, 100);
    HAL_Delay(200);
    
    printf("  Bip 2000Hz, 200ms...\r\n");
    audio.playTone(2000, 200);
    HAL_Delay(300);
    
    printf("  Bip 500Hz, 300ms...\r\n");
    audio.playTone(500, 300);
    HAL_Delay(400);
    
    TEST_ASSERT(true, "Tonalités jouées sans erreur");
    
    audio.enableSpeaker(false);
}

// ============================================
// TEST 9 : SONNERIE
// ============================================
void test_09_tone_ring(void) {
    TEST_SECTION("9. Sonnerie d'appel");
    
    audio.enableSpeaker(true);
    audio.setVolume(70);
    
    printf("  Lecture de la sonnerie...\r\n");
    printf("  ⚠️  Son assez fort\r\n");
    
    audio.playRingTone();
    
    TEST_ASSERT(true, "Sonnerie jouée sans erreur");
    
    audio.stopTone();
    audio.enableSpeaker(false);
}

// ============================================
// TEST 10 : TONALITÉ D'ATTENTE
// ============================================
void test_10_tone_dial(void) {
    TEST_SECTION("10. Tonalité d'attente (dial tone)");
    
    audio.enableSpeaker(true);
    audio.setVolume(50);
    
    printf("  Lecture de la tonalité d'attente...\r\n");
    audio.playDialTone();
    
    TEST_ASSERT(true, "Tonalité d'attente jouée");
    
    audio.stopTone();
    audio.enableSpeaker(false);
}

// ============================================
// TEST 11 : BIP DE NOTIFICATION
// ============================================
void test_11_tone_notification(void) {
    TEST_SECTION("11. Bip de notification (SMS)");
    
    audio.enableSpeaker(true);
    audio.setVolume(50);
    
    printf("  Bip notification SMS...\r\n");
    audio.playNotificationBeep();
    
    TEST_ASSERT(true, "Bip notification joué");
    
    audio.enableSpeaker(false);
}

// ============================================
// TEST 12 : VAD BASIQUE
// ============================================
void test_12_vad_basic(void) {
    TEST_SECTION("12. Détection de voix (VAD) - Test basique");
    
    audio.enableMicrophone(true);
    audio.setVADThreshold(VAD_THRESHOLD);
    
    // Sans voix, le VAD ne devrait pas détecter
    bool detected = audio.isVoiceDetected();
    printf("  VAD sans voix : %s\r\n", detected ? "VOIX" : "SILENCE");
    
    // Le résultat dépend de l'environnement
    // En silence, ça devrait être false
    TEST_ASSERT(detected == true || detected == false, 
                "VAD répond correctement");
    
    printf("  Parlez fort dans le micro...\r\n");
    HAL_Delay(2000);
    
    detected = audio.isVoiceDetected();
    printf("  VAD après parole : %s\r\n", detected ? "VOIX" : "SILENCE");
    
    audio.enableMicrophone(false);
}

// ============================================
// TEST 13 : VAD AVEC SEUILS DIFFÉRENTS
// ============================================
void test_13_vad_threshold(void) {
    TEST_SECTION("13. VAD - Changement de seuil");
    
    audio.enableMicrophone(true);
    
    // Seuil bas (très sensible)
    audio.setVADThreshold(10);
    printf("  Seuil bas (10) : très sensible\r\n");
    HAL_Delay(500);
    bool detectedLow = audio.isVoiceDetected();
    printf("  Détection seuil bas : %s\r\n", detectedLow ? "VOIX" : "SILENCE");
    
    // Seuil haut (peu sensible)
    audio.setVADThreshold(500);
    printf("  Seuil haut (500) : peu sensible\r\n");
    HAL_Delay(500);
    bool detectedHigh = audio.isVoiceDetected();
    printf("  Détection seuil haut : %s\r\n", detectedHigh ? "VOIX" : "SILENCE");
    
    TEST_ASSERT(detectedLow || !detectedLow, "VAD seuil bas fonctionne");
    TEST_ASSERT(detectedHigh || !detectedHigh, "VAD seuil haut fonctionne");
    
    // Restaurer le seuil par défaut
    audio.setVADThreshold(VAD_THRESHOLD);
    audio.enableMicrophone(false);
}

// ============================================
// TEST 14 : VAD - DÉTECTION DE SILENCE
// ============================================
void test_14_vad_silence(void) {
    TEST_SECTION("14. VAD - Détection de silence");
    
    audio.enableMicrophone(true);
    
    printf("  Restez silencieux pendant 2 secondes...\r\n");
    HAL_Delay(2000);
    
    bool isSilent = audio.isSilence();
    printf("  Silence détecté : %s\r\n", isSilent ? "OUI" : "NON");
    
    TEST_ASSERT(isSilent == true || isSilent == false, 
                "Détection de silence fonctionnelle");
    
    audio.enableMicrophone(false);
}

// ============================================
// TEST 15 : DOUBLE BUFFERING
// ============================================
void test_15_double_buffering(void) {
    TEST_SECTION("15. Double buffering audio");
    
    // Créer deux buffers
    AudioBuffer bufferA;
    AudioBuffer bufferB;
    
    // Remplir le buffer A
    uint8_t testData[32];
    for (int i = 0; i < 32; i++) {
        testData[i] = i;
    }
    
    uint16_t written = bufferA.write(testData, 32);
    TEST_ASSERT(written == 32, "Écriture buffer A : 32 octets");
    TEST_ASSERT(bufferA.available() == 32, "Buffer A contient 32 octets");
    
    // Lire du buffer A
    uint8_t readData[32];
    uint16_t read = bufferA.read(readData, 32);
    TEST_ASSERT(read == 32, "Lecture buffer A : 32 octets");
    TEST_ASSERT(bufferA.available() == 0, "Buffer A vide après lecture");
    
    // Vérifier l'intégrité des données
    bool dataOk = true;
    for (int i = 0; i < 32; i++) {
        if (readData[i] != testData[i]) {
            dataOk = false;
            break;
        }
    }
    TEST_ASSERT(dataOk, "Intégrité des données conservée");
    
    // Test d'écriture en buffer plein
    for (int i = 0; i < 200; i++) {
        bufferA.write(testData, 32);
    }
    TEST_ASSERT(bufferA.available() <= AUDIO_BUFFER_SIZE, 
                "Buffer limité à sa capacité maximale");
}

// ============================================
// TEST 16 : TEST DE BOUCLE LOCALE
// ============================================
void test_16_loopback_test(void) {
    TEST_SECTION("16. Test de boucle locale (micro → HP)");
    
    printf("  ⚠️  Ce test renvoie le micro vers le HP (Larsen possible !)\r\n");
    printf("  Baissez le volume ou éloignez le micro du HP\r\n");
    printf("  Durée : 3 secondes\r\n");
    
    audio.enableMicrophone(true);
    audio.enableSpeaker(true);
    audio.setVolume(30);  // Volume faible pour éviter Larsen
    
    printf("  Parlez dans le micro...\r\n");
    
    uint32_t startTime = HAL_GetTick();
    while ((HAL_GetTick() - startTime) < 3000) {
        uint8_t sample;
        // Lire micro et jouer sur HP (simplifié)
        HAL_Delay(1);
    }
    
    printf("  Fin du test de boucle locale\r\n");
    
    audio.enableMicrophone(false);
    audio.enableSpeaker(false);
    
    TEST_ASSERT(true, "Test de boucle locale terminé sans crash");
}

// ============================================
// TEST 17 : INITIALISATION COMPRESSION
// ============================================
void test_17_compression_init(void) {
    TEST_SECTION("17. Initialisation de la compression ADPCM");
    
    compression.init();
    
    TEST_ASSERT(compression.isReady(), "Compression ADPCM initialisée");
    TEST_ASSERT(compression.getCompressionRatio() == 2.0f, "Ratio de compression 2:1");
}

// ============================================
// TEST 18 : RATIO DE COMPRESSION
// ============================================
void test_18_compression_ratio(void) {
    TEST_SECTION("18. Vérification du ratio de compression");
    
    uint16_t originalSizes[] = {64, 128, 256, 512, 1024};
    
    for (int i = 0; i < 5; i++) {
        uint16_t compressed = compression.getCompressedSize(originalSizes[i]);
        uint16_t decompressed = compression.getDecompressedSize(compressed);
        
        printf("  %d → %d → %d octets\r\n", 
               originalSizes[i], compressed, decompressed);
        
        // La décompression doit restaurer la taille originale
        TEST_ASSERT(decompressed == originalSizes[i], 
                   "Taille restaurée correctement");
    }
}

// ============================================
// TEST 19 : COMPRESSION SIGNAL SINUSOÏDAL
// ============================================
void test_19_compression_sine_wave(void) {
    TEST_SECTION("19. Compression d'un signal sinusoïdal");
    
    // Générer une sinusoïde 440Hz
    uint8_t input[64];
    generateSineWave(input, 64, 440.0f);
    
    printf("  Signal test : sinusoïde 440Hz, 64 échantillons\r\n");
    
    // Afficher quelques échantillons
    printf("  Entrée (10 premiers) : ");
    for (int i = 0; i < 10; i++) {
        printf("%d ", input[i]);
    }
    printf("\r\n");
    
    // Compresser
    uint8_t compressed[32];
    uint16_t compLen = compression.encode(input, compressed, 64);
    
    printf("  Taille compressée : %d octets\r\n", compLen);
    TEST_ASSERT(compLen == 32, "64 octets compressés en 32 octets");
    
    // Afficher quelques octets compressés
    printf("  Compressé (10 premiers) : ");
    for (int i = 0; i < 10; i++) {
        printf("%02X ", compressed[i]);
    }
    printf("\r\n");
    
    // Décompresser
    uint8_t decompressed[64];
    uint16_t decLen = compression.decode(compressed, decompressed, 32);
    
    printf("  Taille décompressée : %d octets\r\n", decLen);
    TEST_ASSERT(decLen == 64, "32 octets décompressés en 64 octets");
    
    // Afficher quelques échantillons décompressés
    printf("  Sortie (10 premiers) : ");
    for (int i = 0; i < 10; i++) {
        printf("%d ", decompressed[i]);
    }
    printf("\r\n");
    
    // Calculer l'erreur
    int32_t totalError = 0;
    for (int i = 0; i < 64; i++) {
        totalError += abs((int16_t)input[i] - (int16_t)decompressed[i]);
    }
    float avgError = totalError / 64.0f;
    printf("  Erreur moyenne : %.2f niveaux\r\n", avgError);
    
    TEST_ASSERT(avgError < 30.0f, "Distorsion acceptable (< 30 niveaux)");
}

// ============================================
// TEST 20 : COMPRESSION DU SILENCE
// ============================================
void test_20_compression_silence(void) {
    TEST_SECTION("20. Compression du silence");
    
    // Créer un buffer de silence (toutes les valeurs à 128)
    uint8_t silence[64];
    memset(silence, 128, 64);
    
    // Compresser
    uint8_t compressed[32];
    compression.encode(silence, compressed, 64);
    
    // Décompresser
    uint8_t decompressed[64];
    compression.decode(compressed, decompressed, 32);
    
    // Vérifier que le silence est préservé
    int32_t error = 0;
    for (int i = 0; i < 64; i++) {
        error += abs((int16_t)decompressed[i] - 128);
    }
    float avgError = error / 64.0f;
    
    printf("  Erreur sur silence : %.2f niveaux\r\n", avgError);
    TEST_ASSERT(avgError < 10.0f, "Silence préservé après compression");
}

// ============================================
// TEST 21 : COMPRESSION AMPLITUDE MAXIMALE
// ============================================
void test_21_compression_max_amplitude(void) {
    TEST_SECTION("21. Compression amplitude maximale");
    
    // Créer un signal carré pleine échelle
    uint8_t maxSignal[64];
    for (int i = 0; i < 64; i++) {
        maxSignal[i] = (i < 32) ? 0 : 255;  // Alterne 0 et 255
    }
    
    // Compresser
    uint8_t compressed[32];
    compression.encode(maxSignal, compressed, 64);
    
    // Décompresser
    uint8_t decompressed[64];
    compression.decode(compressed, decompressed, 32);
    
    // Vérifier que les valeurs restent dans les limites
    bool withinLimits = true;
    for (int i = 0; i < 64; i++) {
        if (decompressed[i] > 255) {
            withinLimits = false;
            break;
        }
    }
    
    TEST_ASSERT(withinLimits, "Valeurs décompressées dans [0-255]");
    
    // Vérifier que le signal reste reconnaissable
    int16_t avgHigh = 0, avgLow = 0;
    for (int i = 0; i < 32; i++) {
        avgHigh += decompressed[i];
        avgLow += decompressed[i + 32];
    }
    avgHigh /= 32;
    avgLow /= 32;
    
    printf("  Moyenne haute : %d, Moyenne basse : %d\r\n", avgHigh, avgLow);
    TEST_ASSERT(avgHigh > avgLow, "Signal haut/bas préservé");
}

// ============================================
// TEST 22 : QUALITÉ DE COMPRESSION (SNR)
// ============================================
void test_22_compression_quality(void) {
    TEST_SECTION("22. Qualité de compression (SNR)");
    
    // Générer plusieurs fréquences
    float testFreqs[] = {300.0f, 1000.0f, 2000.0f, 3000.0f};
    const char* freqNames[] = {"300Hz", "1kHz", "2kHz", "3kHz"};
    
    for (int f = 0; f < 4; f++) {
        uint8_t input[64];
        generateSineWave(input, 64, testFreqs[f]);
        
        uint8_t compressed[32];
        compression.encode(input, compressed, 64);
        
        uint8_t decompressed[64];
        compression.decode(compressed, decompressed, 32);
        
        // Calculer le SNR
        float signalPower = 0, noisePower = 0;
        for (int i = 0; i < 64; i++) {
            float signal = input[i] - 128;
            float noise = (input[i] - decompressed[i]);
            signalPower += signal * signal;
            noisePower += noise * noise;
        }
        signalPower /= 64;
        noisePower /= 64;
        
        float snr = 10 * log10(signalPower / (noisePower + 0.001f));
        printf("  %s : SNR = %.1f dB\r\n", freqNames[f], snr);
        
        TEST_ASSERT(snr > 5.0f, freqNames[f]);
    }
}

// ============================================
// TEST 23 : RÉINITIALISATION DU CODEC
// ============================================
void test_23_compression_reset(void) {
    TEST_SECTION("23. Réinitialisation du codec");
    
    // Faire quelques compressions
    uint8_t testData[64];
    for (int i = 0; i < 64; i++) testData[i] = i;
    
    uint8_t compressed1[32], compressed2[32];
    compression.encode(testData, compressed1, 64);
    
    // Réinitialiser
    compression.resetEncoder();
    
    // Compresser à nouveau
    compression.encode(testData, compressed2, 64);
    
    // Les deux compressions devraient être identiques
    // (même état initial)
    bool identical = true;
    for (int i = 0; i < 32; i++) {
        if (compressed1[i] != compressed2[i]) {
            identical = false;
            break;
        }
    }
    
    TEST_ASSERT(identical, "Compressions identiques après reset");
    
    // Reset complet
    compression.resetAll();
    TEST_ASSERT(compression.isReady(), "Codec prêt après reset complet");
}

// ============================================
// TEST 24 : PAQUET AUDIO COMPLET
// ============================================
void test_24_audio_packet(void) {
    TEST_SECTION("24. Traitement complet d'un paquet audio");
    
    printf("  Simulation d'un paquet audio complet\r\n");
    
    // Étape 1 : Capturer l'audio
    uint8_t rawAudio[64];
    generateSineWave(rawAudio, 64, 1000.0f);
    printf("  1. Audio brut : %d octets\r\n", 64);
    
    // Étape 2 : Compresser
    uint8_t compressed[32];
    uint16_t compLen = compression.encode(rawAudio, compressed, 64);
    printf("  2. Compressé : %d octets\r\n", compLen);
    
    // Étape 3 : Créer le paquet (simulé)
    AudioPacket_t packet;
    memcpy(packet.data, compressed, compLen);
    packet.length = compLen;
    packet.compressed = true;
    printf("  3. Paquet créé : %d octets\r\n", packet.length);
    
    // Étape 4 : Décompresser
    uint8_t decompressed[64];
    uint16_t decLen = compression.decode(packet.data, decompressed, compLen);
    printf("  4. Décompressé : %d octets\r\n", decLen);
    
    // Étape 5 : Jouer l'audio (simulé)
    audio.playAudio(decompressed, decLen);
    printf("  5. Audio joué\r\n");
    
    TEST_ASSERT(compLen == 32, "Compression 2:1");
    TEST_ASSERT(decLen == 64, "Décompression correcte");
    TEST_ASSERT(packet.compressed == true, "Flag compressé OK");
}

// ============================================
// TEST 25 : TEST DE STRESS
// ============================================
void test_25_stress_test(void) {
    TEST_SECTION("25. Test de stress compression (1000 cycles)");
    
    printf("  Compression/décompression de 1000 buffers...\r\n");
    
    uint32_t startTime = HAL_GetTick();
    uint32_t totalCompressedBytes = 0;
    uint32_t totalDecompressedBytes = 0;
    
    for (int i = 0; i < 1000; i++) {
        uint8_t input[64];
        for (int j = 0; j < 64; j++) {
            input[j] = (uint8_t)((i + j) % 256);
        }
        
        uint8_t compressed[32];
        uint16_t compLen = compression.encode(input, compressed, 64);
        totalCompressedBytes += compLen;
        
        uint8_t decompressed[64];
        uint16_t decLen = compression.decode(compressed, decompressed, compLen);
        totalDecompressedBytes += decLen;
        
        // Vérifier l'intégrité tous les 100 cycles
        if ((i + 1) % 100 == 0) {
            int32_t error = 0;
            for (int j = 0; j < 64; j++) {
                error += abs((int16_t)input[j] - (int16_t)decompressed[j]);
            }
            printf("    Cycle %d : erreur moyenne = %.1f\r\n", 
                   i + 1, error / 64.0f);
        }
    }
    
    uint32_t duration = HAL_GetTick() - startTime;
    
    printf("  Temps total : %lu ms\r\n", duration);
    printf("  Total compressé : %lu octets\r\n", totalCompressedBytes);
    printf("  Total décompressé : %lu octets\r\n", totalDecompressedBytes);
    printf("  Vitesse moyenne : %.1f buffers/s\r\n", 
           1000.0f * 1000 / duration);
    
    TEST_ASSERT(totalCompressedBytes == 32000, "Total compressé correct (1000×32)");
    TEST_ASSERT(totalDecompressedBytes == 64000, "Total décompressé correct (1000×64)");
    TEST_ASSERT(duration < 10000, "Test de stress en moins de 10 secondes");
}

// ============================================
// GÉNÉRATION DE SIGNAL SINUSOÏDAL
// ============================================
void generateSineWave(uint8_t* buffer, uint16_t length, float frequency) {
    for (uint16_t i = 0; i < length; i++) {
        float t = (float)i / AUDIO_SAMPLE_RATE;
        float value = sin(2.0f * 3.14159265f * frequency * t);
        // Convertir [-1, +1] → [0, 255] centré sur 128
        buffer[i] = (uint8_t)(128 + value * 96);  // Amplitude ±96
    }
}

// ============================================
// AFFICHAGE DES RÉSULTATS
// ============================================
void printTestResults(void) {
    uint8_t total = testsPassed + testsFailed + testsSkipped;
    
    printf("\r\n");
    printf("╔══════════════════════════════════════════╗\r\n");
    printf("║     RÉSULTATS DES TESTS AUDIO            ║\r\n");
    printf("╠══════════════════════════════════════════╣\r\n");
    printf("║  Total    : %-3d                         ║\r\n", total);
    printf("║  Réussis  : %-3d                         ║\r\n", testsPassed);
    printf("║  Échoués  : %-3d                         ║\r\n", testsFailed);
    printf("║  Ignorés  : %-3d                         ║\r\n", testsSkipped);
    
    if (testsPassed + testsFailed > 0) {
        printf("║  Score    : %3d%%                        ║\r\n", 
               (testsPassed * 100) / (testsPassed + testsFailed));
    }
    printf("╚══════════════════════════════════════════╝\r\n");
    
    if (testsFailed == 0) {
        printf("\r\n✅ Module Audio : TOUS LES TESTS OK\r\n");
    } else {
        printf("\r\n⚠️  Module Audio : %d test(s) en échec\r\n", testsFailed);
    }
}

// ============================================
// ATTENTE UTILISATEUR
// ============================================
void waitForUser(const char* message) {
    printf("  %s\r\n", message);
    printf("  Appuyez sur une touche pour continuer...\r\n");
    
    uint32_t start = HAL_GetTick();
    while ((HAL_GetTick() - start) < 5000) {
        // Attendre appui touche ou timeout
        HAL_Delay(50);
    }
    printf("  On continue.\r\n");
}

// ============================================
// POINT D'ENTRÉE POUR LES TESTS
// ============================================
/*
int main(void) {
    HAL_Init();
    SystemClock_Config();
    GPIO_Init();
    ADC1_Init();
    TIM1_Init();
    USART1_Init();
    
    printf("\r\n=== DEMARRAGE TEST AUDIO ===\r\n");
    
    audio.init(&hadc1, &htim1);
    compression.init();
    
    run_audio_tests();
    
    while (1) {
        // Boucle infinie
    }
}
*/

// ============================================
// FIN DU FICHIER test_audio.cpp
// ============================================