/**
 * ---------------------------------------------------------------------------
 * call_screen.cpp - Implémentation de l'écran d'appel
 * ---------------------------------------------------------------------------
 */

#include "call_screen.h"
#include <string.h>
#include <stdio.h>

extern class Display display;

// ============================================
// ICÔNES BITMAP (8x8 pixels)
// ============================================

// Téléphone décroché (appel actif)
const uint8_t CallScreen::icon_phone_active[8] = {
    0x00, 0x18, 0x3C, 0x3C, 0x3C, 0x18, 0x00, 0x00
};

// Téléphone raccroché
const uint8_t CallScreen::icon_phone_idle[8] = {
    0x00, 0x00, 0x3C, 0x42, 0x42, 0x3C, 0x00, 0x00
};

// Micro coupé
const uint8_t CallScreen::icon_mute[8] = {
    0x00, 0x24, 0x18, 0x24, 0x00, 0x00, 0x00, 0x00
};

// Haut-parleur
const uint8_t CallScreen::icon_speaker[8] = {
    0x10, 0x18, 0x7E, 0x7E, 0x18, 0x10, 0x00, 0x00
};

// Horloge
const uint8_t CallScreen::icon_clock[8] = {
    0x3C, 0x42, 0x91, 0x91, 0x91, 0x42, 0x3C, 0x00
};

// ============================================
// CONSTRUCTEUR
// ============================================
CallScreen::CallScreen() {
    screenType = CALL_SCREEN_ACTIVE;
    isActive = false;
    lastUpdate = 0;
    
    memset(callerName, 0, sizeof(callerName));
    memset(callerNumber, 0, sizeof(callerNumber));
    callStartTime = 0;
    callDuration = 0;
    isMuted = false;
    isSpeakerOn = true;
    signalQuality = 3;
    
    ringStartTime = 0;
    ringToggled = false;
    
    animationFrame = 0;
    lastAnimationUpdate = 0;
    dotsVisible = true;
    
    // Configurer les boutons d'option
    optionButtons[0].x = 0;
    optionButtons[0].w = 42;
    optionButtons[0].label = "Muet";
    optionButtons[0].selected = false;
    
    optionButtons[1].x = 43;
    optionButtons[1].w = 42;
    optionButtons[1].label = "HP";
    optionButtons[1].selected = false;
    
    optionButtons[2].x = 86;
    optionButtons[2].w = 42;
    optionButtons[2].label = "";
    optionButtons[2].selected = false;
    
    optionButtons[3].x = 0;
    optionButtons[3].w = 128;
    optionButtons[3].label = "Raccrocher";
    optionButtons[3].selected = false;
}

void CallScreen::init(void) {
    isActive = false;
    isMuted = false;
    isSpeakerOn = true;
}

// ============================================
// CYCLE DE VIE
// ============================================
void CallScreen::onEnter(void) {
    isActive = true;
    lastUpdate = HAL_GetTick();
    animationFrame = 0;
    draw();
}

void CallScreen::onExit(void) {
    isActive = false;
}

void CallScreen::update(void) {
    if (!isActive) return;
    
    uint32_t now = HAL_GetTick();
    
    // Mettre à jour l'animation toutes les 500ms
    if (now - lastAnimationUpdate > 500) {
        dotsVisible = !dotsVisible;
        animationFrame++;
        lastAnimationUpdate = now;
        
        // Pour l'appel entrant, alterner l'affichage
        if (screenType == CALL_SCREEN_INCOMING) {
            ringToggled = !ringToggled;
        }
        
        draw();
    }
    
    // Mettre à jour la durée toutes les secondes
    if (screenType == CALL_SCREEN_ACTIVE && (now - lastUpdate > 1000)) {
        callDuration = (now - callStartTime) / 1000;
        lastUpdate = now;
        draw();
    }
}

// ============================================
// DESSIN PRINCIPAL
// ============================================
void CallScreen::draw(void) {
    display.clear();
    
    switch (screenType) {
        case CALL_SCREEN_OUTGOING:
            drawOutgoingCall();
            break;
        case CALL_SCREEN_INCOMING:
            drawIncomingCall();
            break;
        case CALL_SCREEN_ACTIVE:
            drawActiveCall();
            break;
        case CALL_SCREEN_ENDED:
        case CALL_SCREEN_REJECTED:
        case CALL_SCREEN_MISSED:
            drawEndedCall();
            break;
        default:
            break;
    }
    
    display.refresh();
}

// ============================================
// APPEL SORTANT (SONNERIE)
// ============================================
void CallScreen::drawOutgoingCall(void) {
    // Barre d'état
    display.drawStatusBar();
    
    // Titre
    display.drawCenteredText(10, "Appel en cours...", 1);
    
    // Informations du correspondant
    drawCallerInfo();
    
    // Animation de connexion
    drawConnectingAnimation();
    
    // Statut
    display.drawCenteredText(40, "Sonnerie...", 1);
    
    // Bouton Raccrocher uniquement
    display.drawRect(10, BUTTON_Y, SCREEN_WIDTH - 20, BUTTON_HEIGHT, false);
    display.drawCenteredText(BUTTON_Y + 2, "Raccrocher", 1);
}

// ============================================
// APPEL ENTRANT (SONNERIE)
// ============================================
void CallScreen::drawIncomingCall(void) {
    // Barre d'état
    display.drawStatusBar();
    
    // Titre clignotant
    if (ringToggled) {
        display.drawCenteredText(10, "APPEL ENTRANT", 1);
    }
    
    // Informations du correspondant en grand
    drawCallerInfo();
    
    // Téléphone qui clignote
    if (ringToggled) {
        display.drawIcon(60, 20, icon_phone_active, 8, 8);
    }
    
    // Boutons Décrocher / Refuser
    // Bouton VERT (décrocher) - gauche
    display.drawRect(2, BUTTON_Y, 60, BUTTON_HEIGHT, false);
    display.drawCenteredText(BUTTON_Y + 2, "Decrocher", 1);
    // Ajuster le centrage pour le bouton gauche
    display.drawText(10, BUTTON_Y + 2, "Decrocher", 1);
    
    // Bouton ROUGE (refuser) - droite
    display.drawRect(66, BUTTON_Y, 60, BUTTON_HEIGHT, false);
    display.drawText(74, BUTTON_Y + 2, "Refuser", 1);
}

// ============================================
// APPEL ACTIF (COMMUNICATION)
// ============================================
void CallScreen::drawActiveCall(void) {
    // Barre d'état
    display.drawStatusBar();
    
    // Nom du correspondant
    display.drawText(2, 10, callerName, 1);
    
    // Numéro en dessous
    display.drawText(2, 19, callerNumber, 1);
    
    // Ligne de séparation
    display.drawLine(0, 28, SCREEN_WIDTH, 28);
    
    // Durée au centre
    drawDuration();
    
    // Qualité du signal
    drawSignalQuality();
    
    // Boutons d'option
    drawOptionButtons();
}

// ============================================
// APPEL TERMINÉ
// ============================================
void CallScreen::drawEndedCall(void) {
    // Barre d'état
    display.drawStatusBar();
    
    // Titre selon le type
    const char* title;
    switch (screenType) {
        case CALL_SCREEN_ENDED:    title = "Appel termine"; break;
        case CALL_SCREEN_REJECTED: title = "Appel refuse"; break;
        case CALL_SCREEN_MISSED:   title = "Appel manque"; break;
        default:                   title = "Fin d'appel"; break;
    }
    
    display.drawCenteredText(10, title, 1);
    
    // Informations du correspondant
    drawCallerInfo();
    
    // Durée
    if (callDuration > 0) {
        char durStr[20];
        formatDuration(durStr, callDuration);
        
        char label[30];
        snprintf(label, sizeof(label), "Duree: %s", durStr);
        display.drawCenteredText(42, label, 1);
    }
    
    // Instruction de retour
    display.drawCenteredText(SCREEN_HEIGHT - 10, "ROUGE: Retour", 1);
}

// ============================================
// SOUS-FONCTIONS DE DESSIN
// ============================================

void CallScreen::drawCallerInfo(void) {
    uint8_t y = 22;
    
    // Nom en police normale
    if (strlen(callerName) > 0) {
        display.drawText(2, y, callerName, 1);
        y += 10;
    }
    
    // Numéro en police plus petite
    if (strlen(callerNumber) > 0) {
        display.drawText(2, y, callerNumber, 1);
    }
}

void CallScreen::drawDuration(void) {
    char durStr[10];
    formatDuration(durStr, callDuration);
    
    // Icône horloge
    display.drawIcon(40, 32, icon_clock, 8, 8);
    
    // Durée en grand
    display.drawText(50, 32, durStr, 2);
}

void CallScreen::drawSignalQuality(void) {
    // Petite barre de qualité en bas à droite
    uint8_t barX = 110;
    uint8_t barY = 34;
    
    for (uint8_t i = 0; i < 4; i++) {
        uint8_t barH = 2 + (i * 2);
        
        if (i < signalQuality) {
            display.drawRect(barX + (i * 4), barY + (8 - barH), 3, barH, true);
        } else {
            display.drawRect(barX + (i * 4), barY + (8 - barH), 3, barH, false);
        }
    }
}

void CallScreen::drawOptionButtons(void) {
    // Barre de boutons en bas
    
    // Bouton Muet (avec icône)
    uint8_t btnY = 48;
    if (isMuted) {
        display.drawRect(2, btnY, 40, 14, true);  // Inversé si actif
        display.drawInvertedText(6, btnY + 2, "Muet", 1);
    } else {
        display.drawRect(2, btnY, 40, 14, false);
        display.drawText(6, btnY + 2, "Muet", 1);
    }
    if (isMuted) {
        display.drawIcon(32, btnY + 2, icon_mute, 8, 8);
    }
    
    // Bouton Haut-parleur
    if (isSpeakerOn) {
        display.drawRect(46, btnY, 40, 14, true);
        display.drawInvertedText(50, btnY + 2, "HP", 1);
    } else {
        display.drawRect(46, btnY, 40, 14, false);
        display.drawText(50, btnY + 2, "HP", 1);
    }
    display.drawIcon(76, btnY + 2, icon_speaker, 8, 8);
    
    // Bouton Raccrocher (rouge, pleine largeur en bas)
    display.drawRect(2, SCREEN_HEIGHT - 12, SCREEN_WIDTH - 4, 10, false);
    display.drawCenteredText(SCREEN_HEIGHT - 14, "ROUGE: Raccrocher", 1);
}

void CallScreen::drawConnectingAnimation(void) {
    // Points qui défilent pour montrer la connexion
    uint8_t dotY = 35;
    uint8_t startX = 50;
    
    for (uint8_t i = 0; i < 3; i++) {
        if ((animationFrame + i) % 3 == 0) {
            display.drawRect(startX + (i * 12), dotY, 4, 4, true);
        } else {
            display.drawRect(startX + (i * 12), dotY, 4, 4, false);
        }
    }
}

// ============================================
// FORMATAGE DURÉE
// ============================================
void CallScreen::formatDuration(char* buffer, uint32_t seconds) {
    uint32_t mins = seconds / 60;
    uint32_t secs = seconds % 60;
    snprintf(buffer, 10, "%02lu:%02lu", mins, secs);
}

// ============================================
// CONFIGURATION DE L'AFFICHAGE
// ============================================
void CallScreen::showOutgoingCall(const char* name, const char* number) {
    screenType = CALL_SCREEN_OUTGOING;
    strncpy(callerName, name ? name : "Inconnu", 31);
    strncpy(callerNumber, number ? number : "", 15);
    callDuration = 0;
    callStartTime = HAL_GetTick();
    ringStartTime = HAL_GetTick();
    onEnter();
}

void CallScreen::showIncomingCall(const char* name, const char* number) {
    screenType = CALL_SCREEN_INCOMING;
    strncpy(callerName, name ? name : "Inconnu", 31);
    strncpy(callerNumber, number ? number : "", 15);
    callDuration = 0;
    ringStartTime = HAL_GetTick();
    onEnter();
}

void CallScreen::showActiveCall(const char* name, const char* number) {
    screenType = CALL_SCREEN_ACTIVE;
    strncpy(callerName, name ? name : "Inconnu", 31);
    strncpy(callerNumber, number ? number : "", 15);
    callStartTime = HAL_GetTick();
    callDuration = 0;
    onEnter();
}

void CallScreen::showCallEnded(const char* name, uint32_t duration) {
    screenType = CALL_SCREEN_ENDED;
    strncpy(callerName, name ? name : "Inconnu", 31);
    callDuration = duration;
    draw();
}

void CallScreen::showCallRejected(const char* name) {
    screenType = CALL_SCREEN_REJECTED;
    strncpy(callerName, name ? name : "Inconnu", 31);
    callDuration = 0;
    draw();
}

void CallScreen::showCallMissed(const char* name, const char* number) {
    screenType = CALL_SCREEN_MISSED;
    strncpy(callerName, name ? name : "Inconnu", 31);
    strncpy(callerNumber, number ? number : "", 15);
    callDuration = 0;
    draw();
}

void CallScreen::showCallBusy(const char* name) {
    screenType = CALL_SCREEN_BUSY;
    strncpy(callerName, name ? name : "Inconnu", 31);
    callDuration = 0;
    draw();
}

// ============================================
// MISE À JOUR EN TEMPS RÉEL
// ============================================
void CallScreen::updateDuration(uint32_t duration) {
    callDuration = duration;
}

void CallScreen::toggleMute(void) {
    isMuted = !isMuted;
    draw();
}

void CallScreen::toggleSpeaker(void) {
    isSpeakerOn = !isSpeakerOn;
    draw();
}

void CallScreen::updateSignalQuality(int8_t quality) {
    signalQuality = (quality < 0) ? 0 : (quality > 4) ? 4 : quality;
}

// ============================================
// GESTION DES TOUCHES
// ============================================
uint8_t CallScreen::handleKeyPress(char key) {
    if (!isActive) return 0;
    
    switch (screenType) {
        
        case CALL_SCREEN_INCOMING:
            switch (key) {
                case 'A':  // Bouton VERT = décrocher
                    return CALL_OPTION_ANSWER;
                case 'B':  // Bouton ROUGE = refuser
                    return CALL_OPTION_REJECT;
                default:
                    return 0;
            }
        
        case CALL_SCREEN_ACTIVE:
            switch (key) {
                case '*':  // Touche étoile = muet
                    toggleMute();
                    return CALL_OPTION_MUTE;
                case '0':  // Touche 0 = haut-parleur
                    toggleSpeaker();
                    return CALL_OPTION_SPEAKER;
                case 'B':  // Bouton ROUGE = raccrocher
                case '#':  // Touche dièse = raccrocher aussi
                    return CALL_OPTION_END;
                default:
                    return 0;
            }
        
        case CALL_SCREEN_OUTGOING:
            if (key == 'B' || key == '#') {
                return CALL_OPTION_END;
            }
            return 0;
        
        case CALL_SCREEN_ENDED:
        case CALL_SCREEN_REJECTED:
        case CALL_SCREEN_MISSED:
            if (key == 'B' || key == '#') {
                return 255;  // Retour à l'accueil
            }
            return 0;
        
        default:
            return 0;
    }
}

// ============================================
// INFORMATIONS
// ============================================
bool CallScreen::isActiveScreen(void) { return isActive; }
CallScreenType_t CallScreen::getType(void) { return screenType; }
bool CallScreen::isMuteActive(void) { return isMuted; }
bool CallScreen::isSpeakerActive(void) { return isSpeakerOn; }

// ============================================
// FIN DU FICHIER call_screen.cpp
// ============================================