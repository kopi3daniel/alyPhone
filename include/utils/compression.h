/**
 * ---------------------------------------------------------------------------
 * compression.h - Compression/Décompression audio ADPCM pour Téléphone LoRa
 * ---------------------------------------------------------------------------
 * 
 * Ce module implémente l'algorithme ADPCM (Adaptive Differential PCM)
 * selon le standard IMA (Interactive Multimedia Association).
 * 
 * Caractéristiques :
 * - Compression 2:1 (8 bits → 4 bits par échantillon)
 * - Qualité audio correcte pour la voix
 * - Faible latence (quelques millisecondes)
 * - Prédicteur adaptatif avec table de pas
 * - Utilisé pour compresser la voix avant transmission LoRa
 * 
 * Format des données :
 * - Entrée : échantillons PCM 8 bits non signés (0-255)
 * - Sortie : codes ADPCM 4 bits (2 codes par octet)
 * - Pour 64 échantillons PCM → 32 octets ADPCM
 */

#ifndef COMPRESSION_H
#define COMPRESSION_H

#include "stm32f1xx_hal.h"
#include "config.h"

// ============================================
// CONFIGURATION ADPCM
// ============================================
#define ADPCM_INPUT_SIZE        64      // Taille entrée PCM (octets)
#define ADPCM_OUTPUT_SIZE       32      // Taille sortie ADPCM (octets)
#define ADPCM_SAMPLES_PER_BYTE  2       // 2 échantillons de 4 bits par octet

// ============================================
// ÉTAT DU CODEUR/DÉCODEUR
// ============================================
typedef struct {
    int16_t predictedSample;    // Échantillon prédit
    int8_t  stepIndex;          // Index dans la table de pas (0-88)
} ADPCMState_t;

// ============================================
// CLASSE DE COMPRESSION
// ============================================
class Compression {
    
private:
    // ============================================
    // ÉTATS ADPCM (Encodeur et Décodeur séparés)
    // ============================================
    ADPCMState_t encoderState;
    ADPCMState_t decoderState;
    
    // ============================================
    // TABLES DE L'ALGORITHME IMA ADPCM
    // ============================================
    
    // Table des pas de quantification (89 valeurs)
    // stepSizeTable[index] = pas pour l'index donné
    static const int16_t stepSizeTable[89];
    
    // Table d'ajustement d'index (16 valeurs)
    // indexTable[code] = ajustement à appliquer à l'index
    static const int8_t indexAdjustTable[16];
    
    // ============================================
    // MÉTHODES PRIVÉES
    // ============================================
    
    // Encode UN échantillon PCM en code ADPCM 4 bits
    uint8_t encodeSample(int16_t sample);
    
    // Décode UN code ADPCM 4 bits en échantillon PCM
    int16_t decodeSample(uint8_t code);
    
    // Limite l'index entre 0 et 88
    void clampIndex(ADPCMState_t* state);
    
    // Limite l'échantillon prédit entre -32768 et 32767
    void clampPredictedSample(ADPCMState_t* state);
    
public:
    // ============================================
    // CONSTRUCTEUR
    // ============================================
    Compression();
    
    // ============================================
    // INITIALISATION
    // ============================================
    void init(void);
    
    // ============================================
    // COMPRESSION ADPCM
    // ============================================
    
    // Compresse un buffer PCM 8-bit en ADPCM 4-bit
    // input  : échantillons PCM (8 bits, 0-255)
    // output : codes ADPCM (4 bits, compressés par paires)
    // length : nombre d'octets en entrée
    // Retourne : nombre d'octets en sortie
    uint16_t encode(uint8_t* input, uint8_t* output, uint16_t length);
    
    // Décompresse un buffer ADPCM 4-bit en PCM 8-bit
    // input  : codes ADPCM (4 bits par échantillon)
    // output : échantillons PCM (8 bits, 0-255)
    // length : nombre d'octets en entrée
    // Retourne : nombre d'octets en sortie
    uint16_t decode(uint8_t* input, uint8_t* output, uint16_t length);
    
    // ============================================
    // CONTRÔLE DU CODEC
    // ============================================
    
    // Réinitialise l'encodeur (à appeler au début de chaque appel)
    void resetEncoder(void);
    
    // Réinitialise le décodeur
    void resetDecoder(void);
    
    // Réinitialise les deux
    void resetAll(void);
    
    // ============================================
    // INFORMATIONS
    // ============================================
    
    // Retourne le ratio de compression
    float getCompressionRatio(void);
    
    // Retourne la taille compressée estimée
    uint16_t getCompressedSize(uint16_t originalSize);
    
    // Retourne la taille décompressée estimée
    uint16_t getDecompressedSize(uint16_t compressedSize);
    
    // Vérifie si le codec est correctement initialisé
    bool isReady(void);
    
    // ============================================
    // FONCTIONS UTILITAIRES
    // ============================================
    
    // Convertit un échantillon 8-bit non signé (0-255) en 16-bit signé
    static int16_t u8toS16(uint8_t sample);
    
    // Convertit un échantillon 16-bit signé en 8-bit non signé
    static uint8_t s16toU8(int16_t sample);
};

#endif // COMPRESSION_H