/**
 * ---------------------------------------------------------------------------
 * keyboard.cpp - Implémentation complète du clavier matriciel 4x6 avec multi-tap
 * ---------------------------------------------------------------------------
 * 
 * Ce fichier contient TOUT le code du clavier :
 * - Lecture de la matrice 6 lignes × 4 colonnes (24 touches)
 * - Anti-rebond matériel (20ms)
 * - Multi-tap : appuis multiples sur une touche pour obtenir différentes lettres
 *   Exemple : 1×'2'='a', 2×'2'='b', 3×'2'='c'
 * - Timeout 800ms entre les appuis pour valider le caractère
 * - 4 modes de saisie : minuscules, majuscules, chiffres, symboles
 * - Caps Lock (verrouillage majuscule)
 * - Détection des touches spéciales (Appel, Raccrocher)
 */

#include "keyboard.h"
#include <string.h>

// ============================================
// CONSTRUCTEUR
// ============================================
Keyboard::Keyboard() {
    
    // Brochage des 6 LIGNES (sorties)
    rowPorts[0] = GPIOB;  rowPins[0] = GPIO_PIN_12;
    rowPorts[1] = GPIOB;  rowPins[1] = GPIO_PIN_13;
    rowPorts[2] = GPIOB;  rowPins[2] = GPIO_PIN_14;
    rowPorts[3] = GPIOB;  rowPins[3] = GPIO_PIN_15;
    rowPorts[4] = GPIOA;  rowPins[4] = GPIO_PIN_8;
    rowPorts[5] = GPIOA;  rowPins[5] = GPIO_PIN_9;
    
    // Brochage des 4 COLONNES (entrées)
    colPorts[0] = GPIOB;  colPins[0] = GPIO_PIN_3;
    colPorts[1] = GPIOB;  colPins[1] = GPIO_PIN_4;
    colPorts[2] = GPIOB;  colPins[2] = GPIO_PIN_5;
    colPorts[3] = GPIOA;  colPins[3] = GPIO_PIN_10;
    
    // État initial du multi-tap
    lastKey = 0;
    lastKeyTime = 0;
    tapCount = 0;
    currentMode = INPUT_MODE_LOWERCASE;
    capsLock = false;
    
    // Initialisation de la table de mapping des caractères
    // Format : initKeyMap(touche, minuscules, majuscules, chiffres, symboles)
    initKeyMap(0, " .,", " .,", "0", "?!'-");
    initKeyMap(1, ".,!?", ".,!?", "1", "@:/;");
    initKeyMap(2, "abc", "ABC", "2", "àâæ");
    initKeyMap(3, "def", "DEF", "3", "èéê");
    initKeyMap(4, "ghi", "GHI", "4", "îïì");
    initKeyMap(5, "jkl", "JKL", "5", "ĵķł");
    initKeyMap(6, "mno", "MNO", "6", "ôöò");
    initKeyMap(7, "pqrs", "PQRS", "7", "śšş");
    initKeyMap(8, "tuv", "TUV", "8", "ùúû");
    initKeyMap(9, "wxyz", "WXYZ", "9", "ýÿż");
}

// ============================================
// INITIALISATION D'UNE TOUCHE DANS LA TABLE
// ============================================
void Keyboard::initKeyMap(uint8_t digit, const char* lower, const char* upper,
                         const char* num, const char* sym) {
    if (digit > 9) return;
    
    keyMap[digit].lowercase = lower;
    keyMap[digit].uppercase = upper;
    keyMap[digit].numbers   = num;
    keyMap[digit].symbols   = sym;
    keyMap[digit].count_lower = strlen(lower);
    keyMap[digit].count_upper = strlen(upper);
    keyMap[digit].count_num   = strlen(num);
    keyMap[digit].count_sym   = strlen(sym);
}

// ============================================
// INITIALISATION DU MATÉRIEL GPIO
// ============================================
void Keyboard::init(void) {
    
    GPIO_InitTypeDef GPIO_InitStruct = {0};
    
    // Activer les horloges des ports
    __HAL_RCC_GPIOA_CLK_ENABLE();
    __HAL_RCC_GPIOB_CLK_ENABLE();
    
    // Configurer les LIGNES en SORTIE
    for (int i = 0; i < 6; i++) {
        GPIO_InitStruct.Pin = rowPins[i];
        GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
        GPIO_InitStruct.Pull = GPIO_NOPULL;
        GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
        HAL_GPIO_Init(rowPorts[i], &GPIO_InitStruct);
        HAL_GPIO_WritePin(rowPorts[i], rowPins[i], GPIO_PIN_SET); // Ligne inactive
    }
    
    // Configurer les COLONNES en ENTRÉE avec pull-up
    for (int i = 0; i < 4; i++) {
        GPIO_InitStruct.Pin = colPins[i];
        GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
        GPIO_InitStruct.Pull = GPIO_PULLUP;
        HAL_GPIO_Init(colPorts[i], &GPIO_InitStruct);
    }
}

// ============================================
// SCAN DU CLAVIER - Détection d'une touche pressée
// ============================================
char Keyboard::scanKey(void) {
    
    for (int row = 0; row < 6; row++) {
        // Activer la ligne (mettre à 0V)
        HAL_GPIO_WritePin(rowPorts[row], rowPins[row], GPIO_PIN_RESET);
        HAL_Delay(1); // Stabilisation
        
        for (int col = 0; col < 4; col++) {
            // Lire la colonne
            if (HAL_GPIO_ReadPin(colPorts[col], colPins[col]) == GPIO_PIN_RESET) {
                
                // Anti-rebond : attendre 20ms et relire
                HAL_Delay(20);
                
                if (HAL_GPIO_ReadPin(colPorts[col], colPins[col]) == GPIO_PIN_RESET) {
                    char key = keyLayout[row][col]; // Touche trouvée !
                    
                    // Attendre le relâchement
                    while (HAL_GPIO_ReadPin(colPorts[col], colPins[col]) == GPIO_PIN_RESET) {
                        HAL_Delay(10);
                    }
                    
                    // Désactiver la ligne et retourner la touche
                    HAL_GPIO_WritePin(rowPorts[row], rowPins[row], GPIO_PIN_SET);
                    return key;
                }
            }
        }
        // Désactiver la ligne
        HAL_GPIO_WritePin(rowPorts[row], rowPins[row], GPIO_PIN_SET);
    }
    return 0; // Aucune touche pressée
}

// ============================================
// MULTI-TAP : Saisie de texte avec appuis multiples
// ============================================
char Keyboard::multiTapInput(char key) {
    
    uint32_t now = HAL_GetTick();
    
    // Touche MODE (J) : basculer minuscules/majuscules/chiffres
    if (key == 'J') {
        if (lastKey != 0) confirmMultiTap();
        toggleMode();
        return 0;
    }
    
    // Touche SHIFT (I) : basculer Caps Lock
    if (key == 'I') {
        if (lastKey != 0) confirmMultiTap();
        toggleShift();
        return capsLock ? '^' : 'v';
    }
    
    // Touches numériques (0-9) : multi-tap
    if (key >= '0' && key <= '9') {
        
        if (key == lastKey) {
            // Même touche : vérifier le délai
            if ((now - lastKeyTime) < TAP_TIMEOUT_MS) {
                tapCount++; // Continuer le multi-tap
            } else {
                confirmMultiTap(); // Délai dépassé : valider l'ancien
                tapCount = 0;      // Nouveau cycle
            }
        } else {
            // Touche différente : valider l'ancien caractère
            if (lastKey != 0) confirmMultiTap();
            tapCount = 0; // Premier appui sur la nouvelle touche
        }
        
        lastKey = key;
        lastKeyTime = now;
        return getCharFromTap(key, tapCount);
    }
    
    // Touches non-numériques : retour direct
    if (lastKey != 0) confirmMultiTap();
    return key;
}

// ============================================
// VALIDER LE CARACTÈRE EN COURS
// ============================================
char Keyboard::confirmMultiTap(void) {
    if (lastKey == 0) return 0;
    
    char confirmed = getCharFromTap(lastKey, tapCount);
    resetMultiTapState();
    return confirmed;
}

// ============================================
// VÉRIFIER LE TIMEOUT (à appeler régulièrement)
// ============================================
void Keyboard::checkMultiTapTimeout(void) {
    if (lastKey != 0) {
        if ((HAL_GetTick() - lastKeyTime) >= TAP_TIMEOUT_MS) {
            confirmMultiTap();
        }
    }
}

// ============================================
// OBTENIR LE CARACTÈRE SELON TOUCHE + NOMBRE D'APPUIS
// ============================================
char Keyboard::getCharFromTap(char key, uint8_t tapIdx) {
    
    if (key < '0' || key > '9') return key;
    
    uint8_t digit = key - '0';
    const char* chars = NULL;
    uint8_t count = 0;
    
    // Sélectionner la liste selon le mode
    if (currentMode == INPUT_MODE_UPPERCASE || 
        (currentMode == INPUT_MODE_LOWERCASE && capsLock)) {
        chars = keyMap[digit].uppercase;
        count = keyMap[digit].count_upper;
    } else if (currentMode == INPUT_MODE_LOWERCASE) {
        chars = keyMap[digit].lowercase;
        count = keyMap[digit].count_lower;
    } else if (currentMode == INPUT_MODE_NUMBERS) {
        chars = keyMap[digit].numbers;
        count = keyMap[digit].count_num;
    } else if (currentMode == INPUT_MODE_SYMBOLS) {
        chars = keyMap[digit].symbols;
        count = keyMap[digit].count_sym;
    }
    
    if (chars == NULL || count == 0) return key;
    
    return chars[tapIdx % count]; // Boucler si trop d'appuis
}

// ============================================
// RÉINITIALISER L'ÉTAT DU MULTI-TAP
// ============================================
void Keyboard::resetMultiTapState(void) {
    lastKey = 0;
    tapCount = 0;
    lastKeyTime = 0;
}

// ============================================
// CHANGER DE MODE (abc → ABC → 123 → abc...)
// ============================================
void Keyboard::toggleMode(void) {
    switch (currentMode) {
        case INPUT_MODE_LOWERCASE: currentMode = INPUT_MODE_UPPERCASE; break;
        case INPUT_MODE_UPPERCASE: currentMode = INPUT_MODE_NUMBERS;   break;
        case INPUT_MODE_NUMBERS:   currentMode = INPUT_MODE_SYMBOLS;   break;
        case INPUT_MODE_SYMBOLS:   currentMode = INPUT_MODE_LOWERCASE; break;
        default:                   currentMode = INPUT_MODE_LOWERCASE; break;
    }
    capsLock = false;
    resetMultiTapState();
}

// ============================================
// ACTIVER/DÉSACTIVER LE VERROUILLAGE MAJUSCULE
// ============================================
void Keyboard::toggleShift(void) {
    capsLock = !capsLock;
    if (capsLock && (currentMode == INPUT_MODE_NUMBERS || currentMode == INPUT_MODE_SYMBOLS)) {
        currentMode = INPUT_MODE_LOWERCASE;
    }
    resetMultiTapState();
}

// ============================================
// DÉFINIR UN MODE SPÉCIFIQUE
// ============================================
void Keyboard::setMode(InputMode_t mode) {
    if (mode >= INPUT_MODE_LOWERCASE && mode <= INPUT_MODE_SYMBOLS) {
        currentMode = mode;
    }
    capsLock = false;
    resetMultiTapState();
}

// ============================================
// OBJET LE MODE ACTUEL
// ============================================
InputMode_t Keyboard::getMode(void) {
    return currentMode;
}

// ============================================
// VÉRIFIER SI CAPS LOCK EST ACTIF
// ============================================
bool Keyboard::isShiftActive(void) {
    return capsLock;
}

// ============================================
// BOUTON APPEL (VERT)
// ============================================
bool Keyboard::isCallPressed(void) {
    if (HAL_GPIO_ReadPin(BTN_CALL_PORT, BTN_CALL_PIN) == GPIO_PIN_RESET) {
        HAL_Delay(20); // Anti-rebond
        if (HAL_GPIO_ReadPin(BTN_CALL_PORT, BTN_CALL_PIN) == GPIO_PIN_RESET) {
            while (HAL_GPIO_ReadPin(BTN_CALL_PORT, BTN_CALL_PIN) == GPIO_PIN_RESET) {
                HAL_Delay(10); // Attendre relâchement
            }
            return true;
        }
    }
    return false;
}

// ============================================
// BOUTON RACCROCHER (ROUGE)
// ============================================
bool Keyboard::isEndPressed(void) {
    if (HAL_GPIO_ReadPin(BTN_END_PORT, BTN_END_PIN) == GPIO_PIN_RESET) {
        HAL_Delay(20);
        if (HAL_GPIO_ReadPin(BTN_END_PORT, BTN_END_PIN) == GPIO_PIN_RESET) {
            while (HAL_GPIO_ReadPin(BTN_END_PORT, BTN_END_PIN) == GPIO_PIN_RESET) {
                HAL_Delay(10);
            }
            return true;
        }
    }
    return false;
}

// ============================================
// NAVIGATION HAUT (touche '2')
// ============================================
bool Keyboard::isUpPressed(void) {
    char key = scanKey();
    return (key == '2');
}

// ============================================
// NAVIGATION BAS (touche '8')
// ============================================
bool Keyboard::isDownPressed(void) {
    char key = scanKey();
    return (key == '8');
}

// ============================================
// DESCRIPTION TEXTUELLE DU MODE ACTUEL
// ============================================
const char* Keyboard::getModeString(void) {
    static const char* modeStrings[] = {"abc", "ABC", "123", "!@#"};
    if (currentMode <= INPUT_MODE_SYMBOLS) {
        return modeStrings[currentMode];
    }
    return "???";
}

// ============================================
// ATTENDRE QU'AUCUNE TOUCHE NE SOIT PRESSÉE
// ============================================
void Keyboard::waitForRelease(void) {
    while (scanKey() != 0) {
        HAL_Delay(10);
    }
    HAL_Delay(50);
}

// ============================================
// VÉRIFIER SI UNE TOUCHE SPÉCIFIQUE EST PRESSÉE
// ============================================
bool Keyboard::isKeyPressed(char key) {
    return (scanKey() == key);
}

// ============================================
// FIN DU FICHIER keyboard.cpp
// ============================================