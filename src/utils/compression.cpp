/**
 * ---------------------------------------------------------------------------
 * compression.cpp - Implémentation ADPCM IMA
 * ---------------------------------------------------------------------------
 */

#include "compression.h"
#include <string.h>

// ============================================
// TABLE DES PAS DE QUANTIFICATION IMA ADPCM
// ============================================
// Cette table définit 89 pas de quantification.
// L'index sélectionne le pas à utiliser.
// Plus l'index est élevé, plus le pas est grand.
const int16_t Compression::stepSizeTable[89] = {
    7,     8,     9,     10,    11,    12,    13,    14,
    16,    17,    19,    21,    23,    25,    28,    31,
    34,    37,    41,    45,    50,    55,    60,    66,
    73,    80,    88,    97,    107,   118,   130,   143,
    157,   173,   190,   209,   230,   253,   279,   307,
    337,   371,   408,   449,   494,   544,   598,   658,
    724,   796,   876,   963,   1060,  1166,  1282,  1411,
    1552,  1707,  1878,  2066,  2272,  2499,  2749,  3024,
    3327,  3660,  4026,  4428,  4871,  5358,  5894,  6484,
    7132,  7845,  8630,  9493,  10442, 11487, 12635, 13899,
    15289, 16818, 18500, 20350, 22385, 24623, 27086, 29794,
    32767
};

// ============================================
// TABLE D'AJUSTEMENT D'INDEX
// ============================================
// Après chaque quantification, l'index est ajusté
// en fonction du code ADPCM calculé (0-15).
const int8_t Compression::indexAdjustTable[16] = {
    -1, -1, -1, -1, 2, 4, 6, 8,
    -1, -1, -1, -1, 2, 4, 6, 8
};

// ============================================
// CONSTRUCTEUR
// ============================================
Compression::Compression() {
    init();
}

void Compression::init(void) {
    resetAll();
}

// ============================================
// RÉINITIALISATION
// ============================================
void Compression::resetEncoder(void) {
    encoderState.predictedSample = 0;
    encoderState.stepIndex = 0;
}

void Compression::resetDecoder(void) {
    decoderState.predictedSample = 0;
    decoderState.stepIndex = 0;
}

void Compression::resetAll(void) {
    resetEncoder();
    resetDecoder();
}

// ============================================
// COMPRESSION ADPCM (ENCODE)
// ============================================
// Prend un buffer d'échantillons PCM 8-bit (0-255)
// et produit un buffer de codes ADPCM 4-bit compressés.
// Chaque octet de sortie contient 2 codes de 4 bits.
uint16_t Compression::encode(uint8_t* input, uint8_t* output, uint16_t length) {
    
    if (input == NULL || output == NULL || length == 0) return 0;
    
    uint16_t outputIndex = 0;  // Index dans le buffer de sortie
    
    // Traiter les échantillons par paires
    for (uint16_t i = 0; i < length; i += 2) {
        
        // --- PREMIER ÉCHANTILLON (bits 7-4 de l'octet de sortie) ---
        
        // Convertir PCM 8-bit (0-255) en 16-bit signé
        int16_t sample1 = u8toS16(input[i]);
        
        // Encoder l'échantillon en code ADPCM 4 bits
        uint8_t code1 = encodeSample(sample1);
        
        // --- DEUXIÈME ÉCHANTILLON (bits 3-0) ---
        uint8_t code2 = 0;
        
        if (i + 1 < length) {
            int16_t sample2 = u8toS16(input[i + 1]);
            code2 = encodeSample(sample2);
        }
        
        // --- ASSEMBLER L'OCTET DE SORTIE ---
        // Bits 7-4 : premier code
        // Bits 3-0 : deuxième code
        output[outputIndex] = (code1 << 4) | (code2 & 0x0F);
        outputIndex++;
    }
    
    return outputIndex;
}

// ============================================
// ENCODAGE D'UN SEUL ÉCHANTILLON
// ============================================
uint8_t Compression::encodeSample(int16_t sample) {
    
    // Récupérer le pas actuel depuis la table
    int16_t step = stepSizeTable[encoderState.stepIndex];
    
    // Calculer la différence entre l'échantillon réel et la prédiction
    int32_t diff = sample - encoderState.predictedSample;
    
    // Quantifier la différence sur 4 bits (0-15)
    uint8_t code = 0;
    
    // Bit de signe (bit 3)
    if (diff < 0) {
        code = 8;          // Négatif
        diff = -diff;      // Travailler en valeur absolue
    }
    
    // Bits de magnitude (bits 2-0)
    // Tests successifs avec le pas de quantification
    if (diff >= step) {
        code |= 4;         // Bit 2
        diff -= step;
    }
    step >>= 1;            // Pas ÷ 2
    if (diff >= step) {
        code |= 2;         // Bit 1
        diff -= step;
    }
    step >>= 1;            // Pas ÷ 2
    if (diff >= step) {
        code |= 1;         // Bit 0
    }
    
    // --- RECONSTRUIRE L'ÉCHANTILLON QUANTIFIÉ ---
    // (C'est ce que le décodeur va comprendre)
    
    // Recalculer le pas initial
    step = stepSizeTable[encoderState.stepIndex];
    
    // Calculer la différence quantifiée
    int32_t diffQ = 0;
    if (code & 4) diffQ += step;
    if (code & 2) diffQ += step >> 1;
    if (code & 1) diffQ += step >> 2;
    diffQ += step >> 3;    // Demi-pas pour minimiser l'erreur
    
    // Appliquer le signe
    if (code & 8) {
        encoderState.predictedSample -= diffQ;
    } else {
        encoderState.predictedSample += diffQ;
    }
    
    // Limiter la prédiction
    clampPredictedSample(&encoderState);
    
    // Ajuster l'index pour le prochain échantillon
    encoderState.stepIndex += indexAdjustTable[code];
    clampIndex(&encoderState);
    
    return code;
}

// ============================================
// DÉCOMPRESSION ADPCM (DECODE)
// ============================================
// Prend un buffer de codes ADPCM 4-bit compressés
// et produit un buffer d'échantillons PCM 8-bit.
uint16_t Compression::decode(uint8_t* input, uint8_t* output, uint16_t length) {
    
    if (input == NULL || output == NULL || length == 0) return 0;
    
    uint16_t outputIndex = 0;  // Index dans le buffer de sortie
    
    // Traiter chaque octet d'entrée (2 codes ADPCM)
    for (uint16_t i = 0; i < length; i++) {
        
        // --- EXTRAIRE LES DEUX CODES DE 4 BITS ---
        uint8_t code1 = (input[i] >> 4) & 0x0F;   // Bits 7-4
        uint8_t code2 = input[i] & 0x0F;           // Bits 3-0
        
        // --- DÉCODER LE PREMIER CODE ---
        int16_t sample1 = decodeSample(code1);
        output[outputIndex] = s16toU8(sample1);
        outputIndex++;
        
        // --- DÉCODER LE DEUXIÈME CODE ---
        int16_t sample2 = decodeSample(code2);
        output[outputIndex] = s16toU8(sample2);
        outputIndex++;
    }
    
    return outputIndex;
}

// ============================================
// DÉCODAGE D'UN SEUL CODE
// ============================================
int16_t Compression::decodeSample(uint8_t code) {
    
    // Récupérer le pas actuel
    int16_t step = stepSizeTable[decoderState.stepIndex];
    
    // Calculer la différence quantifiée à partir du code
    int32_t diff = 0;
    if (code & 4) diff += step;
    if (code & 2) diff += step >> 1;
    if (code & 1) diff += step >> 2;
    diff += step >> 3;      // Demi-pas
    
    // Appliquer le signe
    if (code & 8) {
        decoderState.predictedSample -= diff;
    } else {
        decoderState.predictedSample += diff;
    }
    
    // Limiter la prédiction
    clampPredictedSample(&decoderState);
    
    // Ajuster l'index pour le prochain code
    decoderState.stepIndex += indexAdjustTable[code];
    clampIndex(&decoderState);
    
    return decoderState.predictedSample;
}

// ============================================
// FONCTIONS DE LIMITATION
// ============================================
void Compression::clampIndex(ADPCMState_t* state) {
    if (state->stepIndex < 0)  state->stepIndex = 0;
    if (state->stepIndex > 88) state->stepIndex = 88;
}

void Compression::clampPredictedSample(ADPCMState_t* state) {
    if (state->predictedSample > 32767) state->predictedSample = 32767;
    if (state->predictedSample < -32768) state->predictedSample = -32768;
}

// ============================================
// CONVERSION DE FORMATS
// ============================================
int16_t Compression::u8toS16(uint8_t sample) {
    // Convertir 8-bit non signé (0-255) en 16-bit signé
    // On centre la valeur et on étend la plage
    return ((int16_t)sample - 128) << 8;
}

uint8_t Compression::s16toU8(int16_t sample) {
    // Convertir 16-bit signé en 8-bit non signé (0-255)
    // On réduit la plage et on centre
    int16_t reduced = (sample >> 8) + 128;
    
    // Limiter entre 0 et 255
    if (reduced > 255) reduced = 255;
    if (reduced < 0)   reduced = 0;
    
    return (uint8_t)reduced;
}

// ============================================
// INFORMATIONS
// ============================================
float Compression::getCompressionRatio(void) {
    return 2.0f;  // Rapport 2:1
}

uint16_t Compression::getCompressedSize(uint16_t originalSize) {
    return (originalSize + 1) / 2;  // Arrondi supérieur
}

uint16_t Compression::getDecompressedSize(uint16_t compressedSize) {
    return compressedSize * 2;
}

bool Compression::isReady(void) {
    // Toujours prêt (pas d'initialisation matérielle nécessaire)
    return true;
}

// ============================================
// FIN DU FICHIER compression.cpp
// ============================================
// Résumé de la compression ADPCM :
// ✅ Algorithme IMA ADPCM standard
// ✅ Compression 2:1 (8-bit → 4-bit)
// ✅ Prédicteur adaptatif avec table de pas (89 niveaux)
// ✅ Ajustement d'index automatique
// ✅ Fonctions de conversion 8-bit ↔ 16-bit
// ✅ États encodeur/décodeur séparés
// ✅ ~300 lignes de code