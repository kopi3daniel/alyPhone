/**
 * ---------------------------------------------------------------------------
 * audio.h - Gestion audio (Microphone + Haut-parleur) pour Téléphone LoRa
 * ---------------------------------------------------------------------------
 */

#ifndef AUDIO_H
#define AUDIO_H

#include "stm32f1xx_hal.h"
#include "config.h"
#include <stdint.h>    // ← AJOUTÉ : pour uint8_t, uint16_t, int16_t, etc.

// ============================================
// STRUCTURE POUR UN PAQUET AUDIO
// ============================================
typedef struct {
    uint8_t data[AUDIO_BUFFER_SIZE];
    uint16_t length;
    bool compressed;
} AudioPacket_t;

// ============================================
// CLASSE AUDIO
// ============================================
class Audio {
    
private:
    // Handles STM32
    ADC_HandleTypeDef* hadc;
    TIM_HandleTypeDef* htim;
    
    // Buffers
    uint8_t bufferA[AUDIO_BUFFER_SIZE];
    uint8_t bufferB[AUDIO_BUFFER_SIZE];
    uint8_t* captureBuffer;
    uint8_t* playbackBuffer;
    uint16_t bufferIndex;
    bool bufferReady;
    
    // État audio
    bool microphoneEnabled;
    bool speakerEnabled;
    bool muted;
    uint8_t volume;
    bool isSpeaking;
    
    // VAD
    uint16_t vadThreshold;
    uint32_t lastVoiceTime;
    uint16_t silenceCounter;
    
    // ADPCM
    int16_t adpcm_predSample;
    int8_t  adpcm_index;
    int16_t adpcm_predSampleDec;
    int8_t  adpcm_indexDec;
    
    // Tables ADPCM
    static const int16_t stepSizeTable[89];
    static const int8_t indexTable[16];
    
    // Méthodes privées
    void initADC(void);
    void initPWM(void);
    uint8_t readMicSample(void);
    void playSpeakerSample(uint8_t sample);
    bool detectVoice(uint8_t sample);
    void resetADPCMEncoder(void);
    void resetADPCMDecoder(void);
    
public:
    // Constructeur
    Audio();
    
    // Initialisation
    void init(ADC_HandleTypeDef* adcHandle, TIM_HandleTypeDef* timHandle);
    
    // Contrôle micro
    void enableMicrophone(bool enable);
    void muteMicrophone(bool mute);
    bool isMicrophoneEnabled(void);
    
    // Contrôle HP
    void enableSpeaker(bool enable);
    void setVolume(uint8_t vol);
    uint8_t getVolume(void);
    bool isSpeakerEnabled(void);
    
    // Capture audio
    uint16_t captureAudio(uint8_t* buffer, uint16_t maxLen);
    bool isBufferReady(void);
    AudioPacket_t getCaptureBuffer(void);
    
    // Lecture audio
    void playAudio(uint8_t* buffer, uint16_t length);
    void playPacket(AudioPacket_t* packet);
    
    // VAD
    bool isVoiceDetected(void);
    bool isSilence(void);
    void setVADThreshold(uint16_t threshold);
    
    // Compression
    uint16_t adpcmEncode(uint8_t* input, uint8_t* output, uint16_t length);
    uint16_t adpcmDecode(uint8_t* input, uint8_t* output, uint16_t length);
    
    // Tonalités
    void playTone(uint16_t frequency, uint16_t durationMs);
    void playRingTone(void);
    void playDialTone(void);
    void playNotificationBeep(void);
    void stopTone(void);
    
    // État
    bool isMuted(void);
    bool isSpeakingNow(void);
    bool isReady(void);
    void reset(void);
};

#endif // AUDIO_H
