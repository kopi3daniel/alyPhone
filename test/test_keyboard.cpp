/**
 * ---------------------------------------------------------------------------
 * test_keyboard.cpp - Tests unitaires du module clavier
 * ---------------------------------------------------------------------------
 * 
 * Ce fichier teste TOUTES les fonctionnalités du clavier :
 * - Détection des touches (scanKey)
 * - Anti-rebond
 * - Multi-tap (2→a, 22→b, 222→c)
 * - Modes de saisie (abc, ABC, 123, symboles)
 * - Touches spéciales (Appel, Raccrocher)
 * - Timeout multi-tap (800ms)
 * - Gestion du Caps Lock
 * 
 * Exécution : lancer ce test sur le STM32 avec un moniteur série
 * Résultat : OK ou FAIL pour chaque test
 */

#include "stm32f1xx_hal.h"
#include "config.h"
#include "drivers/keyboard.h"
#include <string.h>
#include <stdio.h>

// ============================================
// VARIABLES GLOBALES DE TEST
// ============================================
extern class Keyboard keyboard;
extern UART_HandleTypeDef huart1;

uint8_t testsPassed = 0;
uint8_t testsFailed = 0;

// ============================================
// MACROS DE TEST
// ============================================
#define TEST_ASSERT(condition, testName) \
    do { \
        if (condition) { \
            printf("  ✅ %s : OK\r\n", testName); \
            testsPassed++; \
        } else { \
            printf("  ❌ %s : FAIL\r\n", testName); \
            testsFailed++; \
        } \
    } while(0)

#define TEST_SECTION(name) \
    printf("\r\n=== %s ===\r\n", name)

// ============================================
// PROTOTYPES DES FONCTIONS DE TEST
// ============================================
void test_init(void);
void test_scanKey(void);
void test_debounce(void);
void test_multiTap_basic(void);
void test_multiTap_timeout(void);
void test_multiTap_differentKey(void);
void test_multiTap_boundary(void);
void test_modes(void);
void test_capsLock(void);
void test_specialKeys(void);
void test_noKeyPressed(void);
void test_rapidTyping(void);
void test_fullWord(void);
void printTestResults(void);

// ============================================
// TEST PRINCIPAL
// ============================================
void run_keyboard_tests(void) {
    
    printf("\r\n");
    printf("╔══════════════════════════════════╗\r\n");
    printf("║   TEST DU MODULE CLAVIER 4x6     ║\r\n");
    printf("║   Telephone LoRa                ║\r\n");
    printf("╚══════════════════════════════════╝\r\n");
    
    testsPassed = 0;
    testsFailed = 0;
    
    // Exécuter tous les tests
    test_init();
    test_scanKey();
    test_debounce();
    test_multiTap_basic();
    test_multiTap_timeout();
    test_multiTap_differentKey();
    test_multiTap_boundary();
    test_modes();
    test_capsLock();
    test_specialKeys();
    test_noKeyPressed();
    test_rapidTyping();
    test_fullWord();
    
    // Afficher le résumé
    printTestResults();
}

// ============================================
// TEST 1 : INITIALISATION
// ============================================
void test_init(void) {
    TEST_SECTION("1. Initialisation du clavier");
    
    keyboard.init();
    TEST_ASSERT(keyboard.getMode() == INPUT_MODE_LOWERCASE, 
                "Mode par defaut = minuscules");
    TEST_ASSERT(keyboard.isShiftActive() == false, 
                "Caps Lock desactive au demarrage");
}

// ============================================
// TEST 2 : DÉTECTION DES TOUCHES
// ============================================
void test_scanKey(void) {
    TEST_SECTION("2. Detection des touches (scanKey)");
    
    printf("  Appuyez sur la touche '5' dans les 3 secondes...\r\n");
    HAL_Delay(3000);
    
    char key = keyboard.scanKey();
    TEST_ASSERT(key == '5', "Detection de la touche '5'");
    
    printf("  Appuyez sur la touche 'A' (VERT/Appel)...\r\n");
    HAL_Delay(3000);
    key = keyboard.scanKey();
    TEST_ASSERT(key == 'A', "Detection de la touche 'A'");
    
    printf("  Appuyez sur la touche '#'...\r\n");
    HAL_Delay(3000);
    key = keyboard.scanKey();
    TEST_ASSERT(key == '#', "Detection de la touche '#'");
}

// ============================================
// TEST 3 : ANTI-REBOND
// ============================================
void test_debounce(void) {
    TEST_SECTION("3. Anti-rebond");
    
    printf("  Appuyez et relachez rapidement la touche '1'\r\n");
    HAL_Delay(3000);
    
    // Un seul appui ne devrait retourner qu'un seul caractère
    char firstKey = keyboard.scanKey();
    HAL_Delay(50);
    char secondKey = keyboard.scanKey();
    
    TEST_ASSERT(firstKey == '1', "Premier appui detecte");
    TEST_ASSERT(secondKey == 0, "Pas de double detection (anti-rebond OK)");
}

// ============================================
// TEST 4 : MULTI-TAP BASIQUE (2→a, 22→b, 222→c)
// ============================================
void test_multiTap_basic(void) {
    TEST_SECTION("4. Multi-tap basique (2→a, 22→b, 222→c)");
    
    keyboard.setMode(INPUT_MODE_LOWERCASE);
    printf("  Appuyez 1 fois sur '2' rapidement...\r\n");
    HAL_Delay(2000);
    
    char c = keyboard.multiTapInput('2');
    TEST_ASSERT(c == 'a', "1 appui sur '2' = 'a'");
    
    HAL_Delay(200);
    
    printf("  Appuyez 2 fois sur '2' rapidement...\r\n");
    HAL_Delay(2000);
    
    c = keyboard.multiTapInput('2');
    TEST_ASSERT(c == 'a', "1er appui = 'a'");
    HAL_Delay(100);
    c = keyboard.multiTapInput('2');
    TEST_ASSERT(c == 'b', "2eme appui = 'b'");
    
    HAL_Delay(200);
    keyboard.confirmMultiTap();
    
    printf("  Appuyez 3 fois sur '2' rapidement...\r\n");
    HAL_Delay(2000);
    
    c = keyboard.multiTapInput('2');
    TEST_ASSERT(c == 'a', "1er appui = 'a'");
    HAL_Delay(100);
    c = keyboard.multiTapInput('2');
    TEST_ASSERT(c == 'b', "2eme appui = 'b'");
    HAL_Delay(100);
    c = keyboard.multiTapInput('2');
    TEST_ASSERT(c == 'c', "3eme appui = 'c'");
}

// ============================================
// TEST 5 : TIMEOUT MULTI-TAP (800ms)
// ============================================
void test_multiTap_timeout(void) {
    TEST_SECTION("5. Timeout multi-tap (800ms)");
    
    printf("  Appuyez 1 fois sur '3', puis attendez 1 seconde...\r\n");
    HAL_Delay(2000);
    
    keyboard.multiTapInput('3');  // 1er appui
    printf("  ⏳ Attente 900ms...\r\n");
    HAL_Delay(900);
    
    keyboard.checkMultiTapTimeout();
    char confirmed = keyboard.confirmMultiTap();
    TEST_ASSERT(confirmed == 'd', "Timeout : le caractere 'd' est valide");
    
    // Après timeout, un nouvel appui devrait commencer un nouveau cycle
    printf("  Appuyez 2 fois sur '3' apres timeout...\r\n");
    HAL_Delay(2000);
    
    char c = keyboard.multiTapInput('3');
    HAL_Delay(100);
    c = keyboard.multiTapInput('3');
    TEST_ASSERT(c == 'e', "Nouveau cycle apres timeout : 2x '3' = 'e'");
}

// ============================================
// TEST 6 : CHANGEMENT DE TOUCHE
// ============================================
void test_multiTap_differentKey(void) {
    TEST_SECTION("6. Validation lors d'un changement de touche");
    
    keyboard.setMode(INPUT_MODE_LOWERCASE);
    printf("  Appuyez 2 fois sur '4' puis 1 fois sur '5'...\r\n");
    HAL_Delay(3000);
    
    keyboard.multiTapInput('4');
    HAL_Delay(100);
    keyboard.multiTapInput('4');  // 'h'
    HAL_Delay(100);
    
    // Changement de touche : 'h' doit être validé
    char confirmed = keyboard.confirmMultiTap();
    TEST_ASSERT(confirmed == 'h', "Changement touche : 'h' valide avant 'j'");
    
    keyboard.multiTapInput('5');
    HAL_Delay(100);
    confirmed = keyboard.confirmMultiTap();
    TEST_ASSERT(confirmed == 'j', "Nouvelle touche : 1x '5' = 'j'");
}

// ============================================
// TEST 7 : LIMITES DU MULTI-TAP (bouclage)
// ============================================
void test_multiTap_boundary(void) {
    TEST_SECTION("7. Limites du multi-tap (bouclage)");
    
    keyboard.setMode(INPUT_MODE_LOWERCASE);
    
    // Touche '2' a 3 caractères : a,b,c
    // 4 appuis = retour à 'a'
    printf("  Test de bouclage : 4 appuis sur '2'...\r\n");
    HAL_Delay(1000);
    
    keyboard.multiTapInput('2');  // a
    HAL_Delay(100);
    keyboard.multiTapInput('2');  // b
    HAL_Delay(100);
    keyboard.multiTapInput('2');  // c
    HAL_Delay(100);
    char c = keyboard.multiTapInput('2');  // retour à a
    TEST_ASSERT(c == 'a', "Bouclage : 4x '2' = 'a' (retour au debut)");
    
    HAL_Delay(200);
    keyboard.confirmMultiTap();
    
    // Touche '7' a 4 caractères : p,q,r,s
    keyboard.multiTapInput('7');  // p
    HAL_Delay(100);
    keyboard.multiTapInput('7');  // q
    HAL_Delay(100);
    keyboard.multiTapInput('7');  // r
    HAL_Delay(100);
    keyboard.multiTapInput('7');  // s
    HAL_Delay(100);
    c = keyboard.multiTapInput('7');  // retour à p
    TEST_ASSERT(c == 'p', "Bouclage : 5x '7' = 'p' (4 caracteres)");
}

// ============================================
// TEST 8 : MODES DE SAISIE (abc/ABC/123)
// ============================================
void test_modes(void) {
    TEST_SECTION("8. Changement de mode (abc → ABC → 123 → abc)");
    
    // Mode minuscules
    keyboard.setMode(INPUT_MODE_LOWERCASE);
    char c = keyboard.multiTapInput('2');
    TEST_ASSERT(c == 'a', "Mode abc : 1x '2' = 'a'");
    HAL_Delay(200);
    keyboard.confirmMultiTap();
    
    // Mode majuscules
    keyboard.setMode(INPUT_MODE_UPPERCASE);
    c = keyboard.multiTapInput('2');
    TEST_ASSERT(c == 'A', "Mode ABC : 1x '2' = 'A'");
    HAL_Delay(200);
    keyboard.confirmMultiTap();
    
    // Mode chiffres
    keyboard.setMode(INPUT_MODE_NUMBERS);
    c = keyboard.multiTapInput('2');
    TEST_ASSERT(c == '2', "Mode 123 : 1x '2' = '2'");
    HAL_Delay(200);
    keyboard.confirmMultiTap();
    
    // Mode symboles
    keyboard.setMode(INPUT_MODE_SYMBOLS);
    c = keyboard.multiTapInput('2');
    TEST_ASSERT(c == 'à', "Mode symboles : 1x '2' = 'à'");
    HAL_Delay(200);
    keyboard.confirmMultiTap();
    
    // Retour en minuscules
    keyboard.setMode(INPUT_MODE_LOWERCASE);
    c = keyboard.multiTapInput('2');
    TEST_ASSERT(c == 'a', "Retour mode abc : 1x '2' = 'a'");
}

// ============================================
// TEST 9 : CAPS LOCK
// ============================================
void test_capsLock(void) {
    TEST_SECTION("9. Verrouillage majuscule (Caps Lock)");
    
    keyboard.setMode(INPUT_MODE_LOWERCASE);
    TEST_ASSERT(keyboard.isShiftActive() == false, "Caps Lock initialement desactive");
    
    // Activer Caps Lock
    keyboard.toggleShift();
    TEST_ASSERT(keyboard.isShiftActive() == true, "Caps Lock active");
    
    char c = keyboard.multiTapInput('2');
    TEST_ASSERT(c == 'A', "Caps Lock ON : 1x '2' = 'A'");
    HAL_Delay(200);
    c = keyboard.multiTapInput('2');
    TEST_ASSERT(c == 'B', "Caps Lock ON : 2x '2' = 'B'");
    HAL_Delay(200);
    keyboard.confirmMultiTap();
    
    c = keyboard.multiTapInput('3');
    TEST_ASSERT(c == 'D', "Caps Lock ON : 1x '3' = 'D'");
    HAL_Delay(200);
    keyboard.confirmMultiTap();
    
    // Désactiver Caps Lock
    keyboard.toggleShift();
    TEST_ASSERT(keyboard.isShiftActive() == false, "Caps Lock desactive");
    
    c = keyboard.multiTapInput('2');
    TEST_ASSERT(c == 'a', "Caps Lock OFF : 1x '2' = 'a'");
}

// ============================================
// TEST 10 : TOUCHES SPÉCIALES
// ============================================
void test_specialKeys(void) {
    TEST_SECTION("10. Touches speciales");
    
    // Touche espace (0)
    keyboard.setMode(INPUT_MODE_LOWERCASE);
    char c = keyboard.multiTapInput('0');
    TEST_ASSERT(c == ' ', "Touche 0 = espace");
    HAL_Delay(200);
    keyboard.confirmMultiTap();
    
    // Touche ponctuation (1)
    c = keyboard.multiTapInput('1');
    TEST_ASSERT(c == '.', "Touche 1 = point");
    HAL_Delay(200);
    c = keyboard.multiTapInput('1');
    TEST_ASSERT(c == ',', "Touche 1 x2 = virgule");
    HAL_Delay(200);
    keyboard.confirmMultiTap();
    
    // Touche mode (J)
    keyboard.setMode(INPUT_MODE_LOWERCASE);
    keyboard.multiTapInput('J');  // Devrait basculer en majuscules
    TEST_ASSERT(keyboard.getMode() == INPUT_MODE_UPPERCASE, 
                "Touche J = changement mode (abc→ABC)");
    
    // Touche Shift (I)
    keyboard.multiTapInput('I');  // Devrait activer Caps Lock
    TEST_ASSERT(keyboard.isShiftActive() == true, 
                "Touche I = activation Caps Lock");
}

// ============================================
// TEST 11 : AUCUNE TOUCHE PRESSÉE
// ============================================
void test_noKeyPressed(void) {
    TEST_SECTION("11. Aucune touche pressee");
    
    printf("  Ne touchez a rien pendant 2 secondes...\r\n");
    HAL_Delay(2000);
    
    char key = keyboard.scanKey();
    TEST_ASSERT(key == 0, "scanKey retourne 0 quand aucune touche");
    
    // Vérifier que le timeout est correctement géré
    keyboard.checkMultiTapTimeout();
    char confirmed = keyboard.confirmMultiTap();
    TEST_ASSERT(confirmed == 0, "Pas de caractere valide sans appui");
}

// ============================================
// TEST 12 : SAISIE RAPIDE
// ============================================
void test_rapidTyping(void) {
    TEST_SECTION("12. Saisie rapide (simulation)");
    
    keyboard.setMode(INPUT_MODE_LOWERCASE);
    char result[32] = {0};
    uint8_t idx = 0;
    
    // Simuler la saisie de "hi" : 44(h) puis 444(i)
    // Touche 4 : g,h,i
    
    // Premier cycle : 'h'
    keyboard.multiTapInput('4'); HAL_Delay(50);
    keyboard.multiTapInput('4'); HAL_Delay(50);
    result[idx++] = keyboard.confirmMultiTap();
    
    // Deuxième cycle : 'i'
    keyboard.multiTapInput('4'); HAL_Delay(50);
    keyboard.multiTapInput('4'); HAL_Delay(50);
    keyboard.multiTapInput('4'); HAL_Delay(50);
    result[idx++] = keyboard.confirmMultiTap();
    
    result[idx] = '\0';
    TEST_ASSERT(strcmp(result, "hi") == 0, "Saisie rapide : 'hi' en 5 appuis");
}

// ============================================
// TEST 13 : SAISIE D'UN MOT COMPLET
// ============================================
void test_fullWord(void) {
    TEST_SECTION("13. Saisie d'un mot complet : 'bonjour'");
    
    keyboard.setMode(INPUT_MODE_LOWERCASE);
    char result[32] = {0};
    uint8_t idx = 0;
    
    // b : 2 x2
    keyboard.multiTapInput('2'); HAL_Delay(50);
    keyboard.multiTapInput('2');
    result[idx++] = keyboard.confirmMultiTap();
    HAL_Delay(100);
    
    // o : 6 x3
    keyboard.multiTapInput('6'); HAL_Delay(50);
    keyboard.multiTapInput('6'); HAL_Delay(50);
    keyboard.multiTapInput('6');
    result[idx++] = keyboard.confirmMultiTap();
    HAL_Delay(100);
    
    // n : 6 x2
    keyboard.multiTapInput('6'); HAL_Delay(50);
    keyboard.multiTapInput('6');
    result[idx++] = keyboard.confirmMultiTap();
    HAL_Delay(100);
    
    // j : 5 x1
    keyboard.multiTapInput('5');
    result[idx++] = keyboard.confirmMultiTap();
    HAL_Delay(100);
    
    // o : 6 x3
    keyboard.multiTapInput('6'); HAL_Delay(50);
    keyboard.multiTapInput('6'); HAL_Delay(50);
    keyboard.multiTapInput('6');
    result[idx++] = keyboard.confirmMultiTap();
    HAL_Delay(100);
    
    // u : 8 x2
    keyboard.multiTapInput('8'); HAL_Delay(50);
    keyboard.multiTapInput('8');
    result[idx++] = keyboard.confirmMultiTap();
    HAL_Delay(100);
    
    // r : 7 x3
    keyboard.multiTapInput('7'); HAL_Delay(50);
    keyboard.multiTapInput('7'); HAL_Delay(50);
    keyboard.multiTapInput('7');
    result[idx++] = keyboard.confirmMultiTap();
    
    result[idx] = '\0';
    
    printf("  Mot saisi : '%s'\r\n", result);
    TEST_ASSERT(strcmp(result, "bonjour") == 0, 
                "Mot complet 'bonjour' saisi correctement");
}

// ============================================
// AFFICHAGE DES RÉSULTATS
// ============================================
void printTestResults(void) {
    uint8_t total = testsPassed + testsFailed;
    
    printf("\r\n");
    printf("╔══════════════════════════════════╗\r\n");
    printf("║        RESULTATS DES TESTS       ║\r\n");
    printf("╠══════════════════════════════════╣\r\n");
    printf("║  Total  : %2d                    ║\r\n", total);
    printf("║  OK     : %2d                    ║\r\n", testsPassed);
    printf("║  FAIL   : %2d                    ║\r\n", testsFailed);
    printf("║  Score  : %3d%%                  ║\r\n", 
           (testsPassed * 100) / total);
    printf("╚══════════════════════════════════╝\r\n");
    
    if (testsFailed == 0) {
        printf("\r\n🎉 TOUS LES TESTS SONT REUSSIS !\r\n");
    } else {
        printf("\r\n⚠️  %d test(s) ont echoue.\r\n", testsFailed);
    }
}

// ============================================
// POINT D'ENTRÉE DES TESTS
// ============================================
// Pour exécuter uniquement les tests du clavier,
// commenter main() dans main.cpp et décommenter ici :
/*
int main(void) {
    HAL_Init();
    SystemClock_Config();
    
    // Initialisation minimale
    keyboard.init();
    
    // Lancer les tests
    run_keyboard_tests();
    
    while (1) {
        // Boucle infinie après les tests
    }
}
*/

// ============================================
// FIN DU FICHIER test_keyboard.cpp
// ============================================