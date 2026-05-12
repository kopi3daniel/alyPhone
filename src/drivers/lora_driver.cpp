// ============================================
// CONFIGURATION DU PROFIL (VOIX ou DATA)
// ============================================
// Cette fonction bascule entre les deux configurations :
// - VOIX : SF7, BW250, CR4/5 (rapide, ~30ms par paquet)
// - DATA : SF9, BW125, CR4/8 (fiable, longue portée)
void LoRaDriver::setProfile(LoRaProfile_t profile) {
    currentProfile = profile;
    
    // Passer en mode sleep pour modifier la configuration
    setMode(LORA_MODE_SLEEP);
    
    if (profile == LORA_PROFILE_VOICE) {
        // === CONFIGURATION VOIX (privilégie la vitesse) ===
        frequency = LORA_FREQ;
        bandwidth = LORA_VOICE_BANDWIDTH;        // 250 kHz
        spreadingFactor = LORA_VOICE_SPREADING_FACTOR;  // SF7
        codingRate = LORA_VOICE_CODING_RATE;     // 4/5
        txPower = LORA_VOICE_TX_POWER;           // 17 dBm
        preambleLength = LORA_VOICE_PREAMBLE_LENGTH;   // 8 symboles
        crcEnabled = LORA_VOICE_CRC_ENABLED;     // false (gain de temps)
        
        // Optimisation pour faible latence :
        // Désactiver le mode bas débit (pas nécessaire à SF7)
        writeRegister(REG_MODEM_CONFIG_3, 0x04);  // AGC uniquement
        
    } else {
        // === CONFIGURATION DATA (privilégie la fiabilité) ===
        frequency = LORA_FREQ;
        bandwidth = LORA_DATA_BANDWIDTH;          // 125 kHz
        spreadingFactor = LORA_DATA_SPREADING_FACTOR;  // SF9
        codingRate = LORA_DATA_CODING_RATE;       // 4/8
        txPower = LORA_DATA_TX_POWER;             // 17 dBm
        preambleLength = LORA_DATA_PREAMBLE_LENGTH;     // 12 symboles
        crcEnabled = LORA_DATA_CRC_ENABLED;       // true (intégrité)
        
        // Optimisation pour longue portée
        writeRegister(REG_MODEM_CONFIG_3, 0x0C);  // AGC + Low Data Rate
    }
    
    // Appliquer la nouvelle configuration
    setFrequency(frequency);
    setLoRaParameters();
    setTxPower(txPower);
    
    // Configurer le préambule
    writeRegister(REG_PREAMBLE_MSB, (preambleLength >> 8) & 0xFF);
    writeRegister(REG_PREAMBLE_LSB, preambleLength & 0xFF);
    
    // Retour en mode standby
    setMode(LORA_MODE_STANDBY);
}

// Retourne le profil actuel
LoRaProfile_t LoRaDriver::getProfile(void) {
    return currentProfile;
}

// ============================================
// ENVOI D'UN PAQUET STRUCTURÉ
// ============================================
// Cette fonction prépare et envoie un paquet complet
// avec l'en-tête standard du protocole téléphone
bool LoRaDriver::sendPacket(LoRaPacket_t* packet) {
    if (packet == nullptr) return false;
    
    // Préparer le buffer d'émission
    // Taille totale = en-tête (7 octets) + payload
    uint16_t totalSize = PKT_HEADER_SIZE + packet->payloadSize;
    
    // Vérifier que la taille ne dépasse pas la limite
    if (totalSize > 256) {
        totalSize = 256;
        packet->payloadSize = 256 - PKT_HEADER_SIZE;
    }
    
    // Assembler le buffer complet
    uint8_t txBuffer[256];
    txBuffer[0] = packet->syncByte;                    // 0xAA
    txBuffer[1] = packet->packetType;                  // Type
    txBuffer[2] = (packet->senderId >> 8) & 0xFF;     // Sender ID High
    txBuffer[3] = packet->senderId & 0xFF;            // Sender ID Low
    txBuffer[4] = (packet->targetId >> 8) & 0xFF;     // Target ID High
    txBuffer[5] = packet->targetId & 0xFF;            // Target ID Low
    txBuffer[6] = packet->payloadSize;                // Taille payload
    
    // Copier le payload après l'en-tête
    if (packet->payloadSize > 0) {
        memcpy(&txBuffer[7], packet->payload, packet->payloadSize);
    }
    
    // Envoyer le buffer complet
    return sendRaw(txBuffer, totalSize);
}

// ============================================
// ENVOI DE DONNÉES BRUTES
// ============================================
// Gère l'envoi réel via le module LoRa
bool LoRaDriver::sendRaw(uint8_t* data, uint16_t length) {
    if (length == 0 || length > 256) return false;
    if (transmitting) return false;  // Déjà en transmission
    
    // Passer en mode standby pour préparer
    setMode(LORA_MODE_STANDBY);
    
    // Configurer la longueur du paquet
    writeRegister(REG_PAYLOAD_LENGTH, length);
    
    // Positionner le pointeur FIFO au début de la zone TX
    writeRegister(REG_FIFO_TX_BASE_ADDR, 0x00);
    writeRegister(REG_FIFO_ADDR_PTR, 0x00);
    
    // Écrire les données dans le FIFO
    writeBurst(REG_FIFO, data, length);
    
    // Effacer les flags d'interruption avant de transmettre
    writeRegister(REG_IRQ_FLAGS, 0xFF);
    
    // Passer en mode TX (la transmission commence immédiatement)
    setMode(LORA_MODE_TX);
    transmitting = true;
    
    // Attendre la fin de transmission (polling avec timeout)
    uint32_t timeout = HAL_GetTick() + 5000;  // 5 secondes max
    
    while (HAL_GetTick() < timeout) {
        // Lire les flags d'interruption
        uint8_t irqFlags = readRegister(REG_IRQ_FLAGS);
        
        // Vérifier si TX done
        if (irqFlags & IRQ_TX_DONE_MASK) {
            // Transmission réussie !
            stats.packetsSent++;
            stats.totalBytesSent += length;
            transmitting = false;
            
            // Effacer le flag
            writeRegister(REG_IRQ_FLAGS, IRQ_TX_DONE_MASK);
            
            // Retour en mode standby
            setMode(LORA_MODE_STANDBY);
            return true;
        }
        
        HAL_Delay(1);  // Attendre 1ms avant de revérifier
    }
    
    // Timeout : échec de transmission
    transmitting = false;
    setMode(LORA_MODE_STANDBY);
    return false;
}

// ============================================
// ENVOI EN BROADCAST (à tous les téléphones)
// ============================================
bool LoRaDriver::sendBroadcast(uint8_t* data, uint16_t length) {
    // Créer un paquet avec targetId = 0xFFFF (broadcast)
    LoRaPacket_t packet;
    packet.syncByte = PKT_SYNC_BYTE;
    packet.packetType = data[1];  // Le type est dans les données
    packet.senderId = PHONE_ID;
    packet.targetId = 0xFFFF;     // Broadcast : tous les téléphones
    packet.sequenceNum = 0;
    packet.payloadSize = length - PKT_HEADER_SIZE;
    
    if (packet.payloadSize > 0) {
        memcpy(packet.payload, data + PKT_HEADER_SIZE, packet.payloadSize);
    }
    
    return sendPacket(&packet);
}

bool LoRaDriver::isTransmitting(void) {
    return transmitting;
}

// ============================================
// PASSER EN MODE RÉCEPTION CONTINUE
// ============================================
void LoRaDriver::startReceive(void) {
    // Effacer les flags d'interruption
    writeRegister(REG_IRQ_FLAGS, 0xFF);
    
    // Configurer le pointeur FIFO pour la réception
    writeRegister(REG_FIFO_RX_BASE_ADDR, 0x00);
    writeRegister(REG_FIFO_ADDR_PTR, 0x00);
    
    // Passer en mode réception continue
    setMode(LORA_MODE_RX_CONTINUOUS);
}

// ============================================
// PASSER EN MODE RÉCEPTION CYCLIQUE
// ============================================
// Économie d'énergie : écoute onTime ms, dort offTime ms
void LoRaDriver::startCyclicReceive(uint32_t onTime, uint32_t offTime) {
    cyclicOnTime = onTime;
    cyclicOffTime = offTime;
    lastCyclicWake = HAL_GetTick();
    
    // Commencer par écouter
    startReceive();
}

// ============================================
// VÉRIFIER SI UN PAQUET EST DISPONIBLE
// ============================================
bool LoRaDriver::isPacketAvailable(void) {
    return packetAvailable;
}

// ============================================
// LIRE LE PAQUET REÇU
// ============================================
bool LoRaDriver::receivePacket(LoRaPacket_t* packet) {
    if (!packetAvailable || packet == nullptr) return false;
    
    // Lire le nombre d'octets reçus
    uint8_t rxLength = readRegister(REG_RX_NB_BYTES);
    
    if (rxLength < PKT_HEADER_SIZE) {
        // Paquet trop court : erreur
        packetAvailable = false;
        stats.crcErrors++;
        return false;
    }
    
    // Lire le buffer complet depuis le FIFO
    uint8_t rxBuffer[256];
    writeRegister(REG_FIFO_ADDR_PTR, readRegister(REG_FIFO_RX_CURRENT_ADDR));
    readBurst(REG_FIFO, rxBuffer, rxLength);
    
    // Décoder l'en-tête
    packet->syncByte = rxBuffer[0];
    packet->packetType = rxBuffer[1];
    packet->senderId = (rxBuffer[2] << 8) | rxBuffer[3];
    packet->targetId = (rxBuffer[4] << 8) | rxBuffer[5];
    packet->payloadSize = rxBuffer[6];
    
    // Vérifier le sync byte
    if (packet->syncByte != PKT_SYNC_BYTE) {
        packetAvailable = false;
        stats.crcErrors++;
        return false;
    }
    
    // Vérifier si le paquet est pour nous (ou broadcast)
    if (packet->targetId != PHONE_ID && packet->targetId != 0xFFFF) {
        // Ce paquet n'est pas pour nous, mais on peut le relayer
        // (utile pour la fonction relais future)
        packetAvailable = false;
        return false;
    }
    
    // Copier le payload s'il y en a
    if (packet->payloadSize > 0 && packet->payloadSize <= PKT_MAX_PAYLOAD) {
        memcpy(packet->payload, &rxBuffer[7], packet->payloadSize);
    }
    
    // Mesurer RSSI et SNR
    stats.lastRSSI = getRSSI();
    stats.lastSNR = getSNR();
    
    // Mettre à jour les statistiques
    stats.packetsReceived++;
    stats.totalBytesReceived += rxLength;
    
    // Détecter les paquets perdus (trou dans la séquence)
    if (packet->sequenceNum > expectedSeqNum) {
        stats.packetsLost += (packet->sequenceNum - expectedSeqNum);
    }
    expectedSeqNum = packet->sequenceNum + 1;
    
    // Réinitialiser pour la prochaine réception
    packetAvailable = false;
    writeRegister(REG_IRQ_FLAGS, IRQ_RX_DONE_MASK);
    
    return true;
}

// ============================================
// LECTURE DE DONNÉES BRUTES
// ============================================
uint16_t LoRaDriver::receiveRaw(uint8_t* buffer, uint16_t maxLen) {
    if (!packetAvailable) return 0;
    
    uint8_t rxLength = readRegister(REG_RX_NB_BYTES);
    
    if (rxLength > maxLen) {
        rxLength = maxLen;
    }
    
    writeRegister(REG_FIFO_ADDR_PTR, readRegister(REG_FIFO_RX_CURRENT_ADDR));
    readBurst(REG_FIFO, buffer, rxLength);
    
    packetAvailable = false;
    writeRegister(REG_IRQ_FLAGS, IRQ_RX_DONE_MASK);
    
    return rxLength;
}

// ============================================
// GESTION DE L'INTERRUPTION DIO0
// ============================================
// Appelée automatiquement quand le module LoRa
// a terminé de recevoir un paquet (RX Done)
void LoRaDriver::handleInterrupt(void) {
    // Lire les flags d'interruption
    uint8_t irqFlags = readRegister(REG_IRQ_FLAGS);
    
    // Vérifier si c'est une réception terminée
    if (irqFlags & IRQ_RX_DONE_MASK) {
        // Vérifier s'il y a une erreur CRC
        if (irqFlags & IRQ_CRC_ERROR_MASK) {
            // Erreur CRC : paquet corrompu
            stats.crcErrors++;
            writeRegister(REG_IRQ_FLAGS, IRQ_CRC_ERROR_MASK);
        } else {
            // Paquet valide reçu !
            packetAvailable = true;
        }
        
        // Effacer le flag RX Done
        writeRegister(REG_IRQ_FLAGS, IRQ_RX_DONE_MASK);
    }
    
    // Vérifier si c'est une transmission terminée
    if (irqFlags & IRQ_TX_DONE_MASK) {
        transmitting = false;
        writeRegister(REG_IRQ_FLAGS, IRQ_TX_DONE_MASK);
    }
}

// ============================================
// MESURE DU RSSI (Received Signal Strength)
// ============================================
int16_t LoRaDriver::getRSSI(void) {
    // Lire la valeur RSSI du dernier paquet
    int16_t rssi = readRegister(REG_PKT_RSSI_VALUE);
    
    // Ajustement selon la fréquence
    if (frequency > 800.0) {
        // Bande 868/915 MHz
        return rssi - 157;
    } else {
        // Bande 433 MHz
        return rssi - 164;
    }
}

// ============================================
// MESURE DU SNR (Signal-to-Noise Ratio)
// ============================================
int8_t LoRaDriver::getSNR(void) {
    uint8_t snrValue = readRegister(REG_PKT_SNR_VALUE);
    
    // Le registre contient une valeur signée en complément à deux
    // Divisé par 4 pour obtenir le SNR en dB
    return (int8_t)(snrValue) / 4;
}

// ============================================
// DÉTECTION DE CANAL OCCUPÉ (CAD)
// ============================================
// Vérifie si quelqu'un est en train de transmettre
// Utile pour éviter les collisions
bool LoRaDriver::isChannelBusy(void) {
    // Passer en mode CAD
    setMode(LORA_MODE_CAD);
    
    // Attendre la fin de la détection (timeout 500ms)
    uint32_t timeout = HAL_GetTick() + 500;
    
    while (HAL_GetTick() < timeout) {
        uint8_t irqFlags = readRegister(REG_IRQ_FLAGS);
        
        // Vérifier si CAD terminé
        if (irqFlags & IRQ_CAD_DONE_MASK) {
            // Effacer le flag
            writeRegister(REG_IRQ_FLAGS, IRQ_CAD_DONE_MASK);
            
            // Vérifier si une activité a été détectée
            bool detected = (irqFlags & IRQ_CAD_DETECTED_MASK);
            
            // Retour en mode standby
            setMode(LORA_MODE_STANDBY);
            
            return detected;
        }
        
        HAL_Delay(1);
    }
    
    // Timeout : considérer le canal comme libre
    setMode(LORA_MODE_STANDBY);
    return false;
}

// ============================================
// CONTRÔLE DU MODULE
// ============================================
void LoRaDriver::sleep(void) {
    setMode(LORA_MODE_SLEEP);
}

void LoRaDriver::wakeup(void) {
    setMode(LORA_MODE_STANDBY);
}

void LoRaDriver::powerDown(void) {
    // Éteindre complètement le module
    HAL_GPIO_WritePin(LORA_RST_PORT, LORA_RST_PIN, GPIO_PIN_RESET);
    currentMode = LORA_MODE_SLEEP;
}

LoRaMode_t LoRaDriver::getMode(void) {
    return currentMode;
}

// ============================================
// STATISTIQUES
// ============================================
LoRaStats_t LoRaDriver::getStats(void) {
    return stats;
}

void LoRaDriver::resetStats(void) {
    memset(&stats, 0, sizeof(stats));
}

// ============================================
// DIAGNOSTIC
// ============================================
bool LoRaDriver::isAlive(void) {
    // Lire le registre de version
    uint8_t version = getVersion();
    
    // Le SX1278 répond toujours 0x12
    return (version == 0x12);
}

uint8_t LoRaDriver::getVersion(void) {
    return readRegister(REG_VERSION);
}

bool LoRaDriver::selfTest(void) {
    // Test simple : vérifier qu'on peut lire/écrire un registre
    uint8_t original = readRegister(REG_SYNC_WORD);
    
    writeRegister(REG_SYNC_WORD, 0x55);
    uint8_t test = readRegister(REG_SYNC_WORD);
    
    writeRegister(REG_SYNC_WORD, original);
    
    return (test == 0x55);
}

// ============================================
// FIN DU FICHIER lora_driver.cpp
// ============================================
// Résumé du module LoRa :
// ✅ Communication SPI avec SX1278
// ✅ Lecture/Écriture registres
// ✅ Envoi paquets structurés + broadcast
// ✅ Réception avec interruption DIO0
// ✅ Double profil : Voix (rapide) / Data (fiable)
// ✅ Mesure RSSI, SNR
// ✅ CAD (Channel Activity Detection)
// ✅ Mode cyclique (économie énergie)
// ✅ Statistiques de transmission
// ✅ Auto-diagnostic
// ✅ ~600 lignes de code commenté