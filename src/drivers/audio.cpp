// ============================================
// COMPRESSION ADPCM - ENCODEUR
// ============================================
// L'ADPCM (Adaptive Differential Pulse Code Modulation) compresse
// un signal audio 8-bit PCM en 4 bits par échantillon.
//
// PRINCIPE :
// 1. Prédire le prochain échantillon
// 2. Calculer la différence entre la prédiction et la réalité
// 3. Quantifier cette différence sur 4 bits (16 niveaux)
// 4. Ajuster le prédicteur pour la prochaine fois
//
// Résultat : 2 échantillons de 4 bits tiennent dans 1 octet
// Compression 2:1 (64 octets PCM → 32 octets ADPCM)
//
// Paramètres :
//   input  : buffer PCM 8-bit (ex: 64 octets pour 64 échantillons)
//   output : buffer ADPCM 4-bit (sera rempli avec 32 octets)
//   length : nombre d'octets en entrée (doit être pair)
//
// Retourne : nombre d'octets en sortie (length / 2)
uint16_t Audio::adpcmEncode(uint8_t* input, uint8_t* output, uint16_t length) {
    
    // Vérifier que la longueur est paire
    // (on traite 2 échantillons PCM pour 1 octet ADPCM)
    if (length % 2 != 0) {
        length--;  // Ignorer le dernier échantillon si impair
    }
    
    // Parcourir les échantillons deux par deux
    for (uint16_t i = 0; i < length; i += 2) {
        
        // ============================================
        // ÉCHANTILLON 1 (bits 7-4 de l'octet ADPCM)
        // ============================================
        
        // Convertir l'échantillon 8-bit (0-255) en 16-bit signé (-32768 à 32767)
        // On centre autour de 0 et on étend la plage
        int16_t sample1 = ((int16_t)input[i] - 128) << 8;
        
        // Calculer la différence entre l'échantillon réel et la prédiction
        int32_t diff1 = sample1 - adpcm_predSample;
        
        // Récupérer le pas de quantification actuel
        int16_t step = stepSizeTable[adpcm_index];
        
        // Quantifier la différence sur 4 bits (0-15)
        uint8_t code1 = 0;
        
        // Bit de signe (bit 3 du code)
        if (diff1 < 0) {
            code1 = 8;        // Bit de signe = 1 (négatif)
            diff1 = -diff1;   // Travailler en valeur absolue
        }
        
        // Bits de magnitude (bits 2-0 du code)
        // Comparaison successive avec le pas de quantification
        if (diff1 >= step) {
            code1 |= 4;       // Bit 2
            diff1 -= step;
        }
        step >>= 1;            // Diviser le pas par 2
        if (diff1 >= step) {
            code1 |= 2;       // Bit 1
            diff1 -= step;
        }
        step >>= 1;            // Diviser encore par 2
        if (diff1 >= step) {
            code1 |= 1;       // Bit 0
        }
        
        // ============================================
        // RECONSTRUCTION (pour le prédicteur)
        // ============================================
        // On recalcule ce que le décodeur va comprendre
        // pour que l'encodeur et le décodeur restent synchronisés
        
        step = stepSizeTable[adpcm_index];
        int32_t diffq1 = 0;
        
        if (code1 & 4) diffq1 += step;
        if (code1 & 2) diffq1 += step >> 1;
        if (code1 & 1) diffq1 += step >> 2;
        diffq1 += step >> 3;  // Demi-pas pour arrondir
        
        // Appliquer le signe
        if (code1 & 8) {
            adpcm_predSample -= diffq1;
        } else {
            adpcm_predSample += diffq1;
        }
        
        // Limiter la prédiction à la plage 16 bits signée
        if (adpcm_predSample > 32767) adpcm_predSample = 32767;
        if (adpcm_predSample < -32768) adpcm_predSample = -32768;
        
        // Mettre à jour l'index pour le prochain échantillon
        adpcm_index += indexTable[code1];
        if (adpcm_index < 0)  adpcm_index = 0;
        if (adpcm_index > 88) adpcm_index = 88;
        
        // ============================================
        // ÉCHANTILLON 2 (bits 3-0 de l'octet ADPCM)
        // ============================================
        
        // Même processus pour le deuxième échantillon
        int16_t sample2 = ((int16_t)input[i + 1] - 128) << 8;
        int32_t diff2 = sample2 - adpcm_predSample;
        
        step = stepSizeTable[adpcm_index];
        uint8_t code2 = 0;
        
        if (diff2 < 0) {
            code2 = 8;
            diff2 = -diff2;
        }
        
        if (diff2 >= step) {
            code2 |= 4;
            diff2 -= step;
        }
        step >>= 1;
        if (diff2 >= step) {
            code2 |= 2;
            diff2 -= step;
        }
        step >>= 1;
        if (diff2 >= step) {
            code2 |= 1;
        }
        
        // Reconstruction
        step = stepSizeTable[adpcm_index];
        int32_t diffq2 = 0;
        
        if (code2 & 4) diffq2 += step;
        if (code2 & 2) diffq2 += step >> 1;
        if (code2 & 1) diffq2 += step >> 2;
        diffq2 += step >> 3;
        
        if (code2 & 8) {
            adpcm_predSample -= diffq2;
        } else {
            adpcm_predSample += diffq2;
        }
        
        if (adpcm_predSample > 32767) adpcm_predSample = 32767;
        if (adpcm_predSample < -32768) adpcm_predSample = -32768;
        
        adpcm_index += indexTable[code2];
        if (adpcm_index < 0)  adpcm_index = 0;
        if (adpcm_index > 88) adpcm_index = 88;
        
        // ============================================
        // ASSEMBLER L'OCTET ADPCM
        // ============================================
        // Bits 7-4 = code du 1er échantillon
        // Bits 3-0 = code du 2ème échantillon
        output[i / 2] = (code1 << 4) | (code2 & 0x0F);
    }
    
    // Retourner la taille compressée (moitié de l'entrée)
    return length / 2;
}

// ============================================
// DÉCOMPRESSION ADPCM - DÉCODEUR
// ============================================
// Inverse de l'encodeur : reconstruit le signal PCM 8-bit
// à partir des codes ADPCM 4-bit.
//
// Paramètres :
//   input  : buffer ADPCM 4-bit (ex: 32 octets = 64 échantillons)
//   output : buffer PCM 8-bit (sera rempli avec 64 octets)
//   length : nombre d'octets en entrée
//
// Retourne : nombre d'octets en sortie (length * 2)
uint16_t Audio::adpcmDecode(uint8_t* input, uint8_t* output, uint16_t length) {
    
    if (length == 0) return 0;
    
    // Parcourir chaque octet ADPCM (contient 2 échantillons)
    for (uint16_t i = 0; i < length; i++) {
        
        // ============================================
        // EXTRAIRE LES DEUX CODES DE 4 BITS
        // ============================================
        uint8_t code1 = (input[i] >> 4) & 0x0F;  // Bits 7-4
        uint8_t code2 = input[i] & 0x0F;         // Bits 3-0
        
        // ============================================
        // DÉCODER LE PREMIER ÉCHANTILLON
        // ============================================
        
        // Récupérer le pas de quantification
        int16_t step = stepSizeTable[adpcm_indexDec];
        
        // Calculer la différence quantifiée
        int32_t diff1 = 0;
        if (code1 & 4) diff1 += step;
        if (code1 & 2) diff1 += step >> 1;
        if (code1 & 1) diff1 += step >> 2;
        diff1 += step >> 3;  // Arrondi
        
        // Appliquer le signe
        if (code1 & 8) {
            adpcm_predSampleDec -= diff1;
        } else {
            adpcm_predSampleDec += diff1;
        }
        
        // Limiter
        if (adpcm_predSampleDec > 32767) adpcm_predSampleDec = 32767;
        if (adpcm_predSampleDec < -32768) adpcm_predSampleDec = -32768;
        
        // Convertir en 8-bit (0-255)
        // On réduit la plage 16-bit → 8-bit et on recentre
        int16_t sample1 = (adpcm_predSampleDec >> 8) + 128;
        if (sample1 > 255) sample1 = 255;
        if (sample1 < 0)   sample1 = 0;
        output[i * 2] = (uint8_t)sample1;
        
        // Mettre à jour l'index
        adpcm_indexDec += indexTable[code1];
        if (adpcm_indexDec < 0)  adpcm_indexDec = 0;
        if (adpcm_indexDec > 88) adpcm_indexDec = 88;
        
        // ============================================
        // DÉCODER LE DEUXIÈME ÉCHANTILLON
        // ============================================
        
        step = stepSizeTable[adpcm_indexDec];
        
        int32_t diff2 = 0;
        if (code2 & 4) diff2 += step;
        if (code2 & 2) diff2 += step >> 1;
        if (code2 & 1) diff2 += step >> 2;
        diff2 += step >> 3;
        
        if (code2 & 8) {
            adpcm_predSampleDec -= diff2;
        } else {
            adpcm_predSampleDec += diff2;
        }
        
        if (adpcm_predSampleDec > 32767) adpcm_predSampleDec = 32767;
        if (adpcm_predSampleDec < -32768) adpcm_predSampleDec = -32768;
        
        int16_t sample2 = (adpcm_predSampleDec >> 8) + 128;
        if (sample2 > 255) sample2 = 255;
        if (sample2 < 0)   sample2 = 0;
        output[i * 2 + 1] = (uint8_t)sample2;
        
        adpcm_indexDec += indexTable[code2];
        if (adpcm_indexDec < 0)  adpcm_indexDec = 0;
        if (adpcm_indexDec > 88) adpcm_indexDec = 88;
    }
    
    // Retourner la taille décompressée (double de l'entrée)
    return length * 2;
}

// ============================================
// TONALITÉS ET EFFETS SONORES
// ============================================

// ============================================
// JOUER UNE TONALITÉ SIMPLE
// ============================================
// Génère un son à une fréquence donnée pendant une durée
//
// Paramètres :
//   frequency  : fréquence en Hz (ex: 1000 = 1kHz)
//   durationMs : durée en millisecondes
void Audio::playTone(uint16_t frequency, uint16_t durationMs) {
    
    if (frequency == 0 || durationMs == 0) return;
    
    // Calculer la période en échantillons
    // Période = fréquence d'échantillonnage / fréquence du son
    // Exemple : 8000 Hz / 1000 Hz = 8 échantillons par cycle
    uint16_t period = AUDIO_SAMPLE_RATE / frequency;
    
    // Nombre total d'échantillons à générer
    uint32_t totalSamples = (uint32_t)AUDIO_SAMPLE_RATE * durationMs / 1000;
    
    // Générer une onde carrée
    for (uint32_t i = 0; i < totalSamples; i++) {
        
        // Alterner entre haut et bas à chaque demi-période
        uint8_t sample;
        if ((i % period) < (period / 2)) {
            sample = 200;  // Niveau haut (son)
        } else {
            sample = 56;   // Niveau bas (silence relatif)
        }
        
        // Jouer l'échantillon
        playSpeakerSample(sample);
        
        // Attendre 125µs pour 8 kHz
        for (volatile int j = 0; j < 8; j++) { /* délai */ }
    }
    
    // Silence après la tonalité
    __HAL_TIM_SET_COMPARE(htim, AUDIO_SPK_CHANNEL, 128);
}

// ============================================
// SONNERIE D'APPEL (mélodie répétitive)
// ============================================
// Joue une séquence de notes pour la sonnerie
// Pattern : 2000Hz(200ms) → pause(100ms) → 2000Hz(200ms) → ...
void Audio::playRingTone(void) {
    // Jouer 3 cycles de sonnerie
    for (int cycle = 0; cycle < 3; cycle++) {
        // Note 1 : 2000 Hz pendant 200ms
        playTone(2000, 200);
        HAL_Delay(100);  // Pause
        
        // Note 2 : 2000 Hz pendant 200ms
        playTone(2000, 200);
        HAL_Delay(400);  // Pause plus longue entre les cycles
    }
}

// ============================================
// TONALITÉ D'ATTENTE (quand ça sonne chez l'autre)
// ============================================
// Son continu mais intermittent : "tuut... tuut... tuut..."
void Audio::playDialTone(void) {
    // Tonalité 440 Hz (comme un vrai téléphone)
    for (int i = 0; i < 10; i++) {
        playTone(440, 250);   // Son 250ms
        HAL_Delay(250);       // Silence 250ms
    }
}

// ============================================
// BIP DE NOTIFICATION (nouveau SMS, etc.)
// ============================================
void Audio::playNotificationBeep(void) {
    // Deux bips courts
    playTone(1500, 100);
    HAL_Delay(50);
    playTone(2000, 100);
}

// ============================================
// ARRÊTER TOUTE TONALITÉ
// ============================================
void Audio::stopTone(void) {
    // Silence immédiat
    __HAL_TIM_SET_COMPARE(htim, AUDIO_SPK_CHANNEL, 128);
}

// ============================================
// FIN DU FICHIER audio.cpp
// ============================================
// Résumé du module audio :
// ✅ Capture microphone via ADC (8 kHz, 8 bits)
// ✅ Lecture haut-parleur via PWM
// ✅ Double buffering pour fluidité
// ✅ Compression ADPCM 2:1 (64 → 32 octets)
// ✅ Décompression ADPCM
// ✅ VAD (Voice Activity Detection)
// ✅ Contrôle volume (0-100%)
// ✅ Mode muet
// ✅ Tonalités : sonnerie, attente, notification
// ✅ ~400 lignes de code commenté