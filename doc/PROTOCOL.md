## 📄 FICHIER COMPLET : `docs/PROTOCOL.md`

```markdown
# 📡 Protocole de Communication - Téléphone LoRa

> **Version :** 1.0.0  
> **Date :** 2024  
> **Cible :** Communication radio LoRa entre téléphones

---

## 📋 Table des matières

1. [Vue d'ensemble](#vue-densemble)
2. [Couches du protocole](#couches-du-protocole)
3. [Format des paquets](#format-des-paquets)
4. [Types de paquets](#types-de-paquets)
5. [Protocole d'appel](#protocole-dappel)
6. [Protocole SMS](#protocole-sms)
7. [Protocole de routage](#protocole-de-routage)
8. [Protocole de présence](#protocole-de-présence)
9. [Sécurité et chiffrement](#sécurité-et-chiffrement)
10. [Gestion des erreurs](#gestion-des-erreurs)
11. [Paramètres radio](#paramètres-radio)
12. [Exemples](#exemples)

---

## Vue d'ensemble

### Objectif

Ce protocole définit les règles de communication entre téléphones LoRa. Il permet :
- Les appels vocaux half-duplex
- L'envoi de messages texte (SMS)
- La découverte des autres téléphones
- Le routage via des nœuds intermédiaires
- La sécurisation optionnelle des échanges

### Caractéristiques

| Caractéristique | Valeur |
|----------------|--------|
| Support physique | LoRa (SX1278) |
| Fréquences | 868 MHz (EU), 915 MHz (US), 433 MHz (AS) |
| Modulation | LoRa (Chirp Spread Spectrum) |
| Débit | 1.8 - 27 kbps |
| Portée | 5 - 15 km (ligne de vue) |
| Adressage | ID 16 bits (0x0001 - 0xFFFE) |
| Broadcast | 0xFFFF |
| MTU | 255 octets |
| Half-duplex | Oui (un seul émetteur à la fois) |

---

## Couches du protocole

```
┌─────────────────────────────────────────────────────┐
│                   APPLICATION                        │
│         (Appels, SMS, Contacts, Fichiers)            │
├─────────────────────────────────────────────────────┤
│                   TRANSPORT                          │
│     (Fragmentation, ACK, Retransmission)             │
├─────────────────────────────────────────────────────┤
│                    ROUTAGE                           │
│         (DNS distribué, Table de routage)            │
├─────────────────────────────────────────────────────┤
│                   SÉCURITÉ                           │
│        (AES-128 optionnel, Authentification)         │
├─────────────────────────────────────────────────────┤
│                LIAISON DE DONNÉES                    │
│        (Framing, CRC, Détection d'erreurs)           │
├─────────────────────────────────────────────────────┤
│                    PHYSIQUE                          │
│         (LoRa SX1278, 868 MHz, SF/BW/CR)            │
└─────────────────────────────────────────────────────┘
```

---

## Format des paquets

### Structure générale

Tous les paquets commencent par un en-tête fixe de 8 octets.

```
┌────────────┬────────────┬──────────────┬──────────────┬─────────────┬────────────┬──────────────┐
│ Sync Byte  │ Packet Type│ Sender ID    │ Target ID    │ Sequence    │ Payload    │ Payload      │
│ 1 octet    │ 1 octet    │ 2 octets     │ 2 octets     │ Number      │ Size       │ Data         │
│            │            │              │              │ 1 octet     │ 1 octet    │ 0-247 octets │
└────────────┴────────────┴──────────────┴──────────────┴─────────────┴────────────┴──────────────┘
```

### Description des champs

| Champ | Taille | Description | Valeurs |
|-------|--------|-------------|---------|
| **Sync Byte** | 1 | Synchronisation | Toujours `0xAA` |
| **Packet Type** | 1 | Type de paquet | Voir tableau ci-dessous |
| **Sender ID** | 2 | ID de l'émetteur | 0x0001 - 0xFFFE |
| **Target ID** | 2 | ID du destinataire | 0x0001 - 0xFFFE, 0xFFFF = broadcast |
| **Sequence Number** | 1 | Numéro de séquence | 0-255 (incrémenté à chaque paquet) |
| **Payload Size** | 1 | Taille du payload | 0-247 |
| **Payload Data** | 0-247 | Données utiles | Dépend du type |

### Taille maximale d'un paquet

```
En-tête : 8 octets
Payload : 0-247 octets
─────────────────────
Total   : 8-255 octets
```

---

## Types de paquets

### Tableau complet des types

| Code | Nom | Description | Priorité | ACK requis | Mode radio |
|------|-----|-------------|----------|------------|------------|
| `0x10` | `CALL_REQUEST` | Demande d'appel | Haute | Oui | Data |
| `0x11` | `CALL_RINGING` | Sonnerie en cours | Haute | Non | Data |
| `0x12` | `CALL_ACCEPT` | Appel accepté | Haute | Oui | Data |
| `0x13` | `CALL_REJECT` | Appel refusé | Haute | Non | Data |
| `0x14` | `CALL_END` | Fin d'appel | Haute | Oui | Data |
| `0x15` | `CALL_BUSY` | Occupé | Haute | Non | Data |
| `0x20` | `VOICE_DATA` | Données vocales | Très haute | Non | Voix |
| `0x21` | `VOICE_ACK` | ACK vocal | Haute | Non | Voix |
| `0x30` | `SMS_TEXT` | Message texte | Moyenne | Oui | Data |
| `0x31` | `SMS_ACK` | ACK message | Moyenne | Non | Data |
| `0x32` | `SMS_DELIVERY` | Confirmation livraison | Basse | Non | Data |
| `0x40` | `PING` | Test connectivité | Basse | Non | Data |
| `0x41` | `PONG` | Réponse ping | Basse | Non | Data |
| `0x50` | `PRESENCE` | Annonce présence | Basse | Non | Data |
| `0x51` | `PRESENCE_ACK` | ACK présence | Basse | Non | Data |
| `0x60` | `DNS_REQUEST` | Résolution numéro→ID | Moyenne | Non | Data |
| `0x61` | `DNS_RESPONSE` | Réponse DNS | Moyenne | Non | Data |
| `0x70` | `CONTACT_SEND` | Envoi contact | Basse | Oui | Data |

### Détail de chaque type

#### 0x10 - CALL_REQUEST (Demande d'appel)

```
Émis par l'appelant pour initier un appel.

Payload :
┌──────────────┬──────────────┐
│ Caller Number│ Caller Name  │
│ 16 octets    │ 0-32 octets  │
└──────────────┴──────────────┘
```

#### 0x20 - VOICE_DATA (Données vocales)

```
Paquet audio compressé en ADPCM.

Payload :
┌──────────────┬──────────────┐
│ Codec Type   │ Audio Data   │
│ 1 octet      │ 0-246 octets │
└──────────────┴──────────────┘

Codec Type :
  0x00 = PCM 8-bit (non compressé)
  0x01 = ADPCM 4-bit (compressé 2:1)
  0x02 = Réservé
```

#### 0x30 - SMS_TEXT (Message texte)

```
Message texte jusqu'à 160 caractères.

Payload :
┌──────────────┬──────────────┬──────────────┬──────────────┐
│ Message ID   │ Frag. Number │ Total Frag.  │ Text         │
│ 2 octets     │ 1 octet      │ 1 octet      │ 0-160 octets │
└──────────────┴──────────────┴──────────────┴──────────────┘
```

#### 0x50 - PRESENCE (Annonce de présence)

```
Annonce périodique de présence sur le réseau.

Payload :
┌──────────────┬──────────────┬──────────────┬──────────────┐
│ Phone Number │ Nickname     │ Device Type  │ TX Power     │
│ 16 octets    │ 32 octets    │ 1 octet      │ 1 octet      │
└──────────────┴──────────────┴──────────────┴──────────────┘
```

---

## Protocole d'appel

### Diagramme de séquence

```
ÉMETTEUR (Alice)                          RÉCEPTEUR (Bob)
     │                                         │
     │ ════════ PHASE 1 : ÉTABLISSEMENT ═══════│
     │                                         │
     │ 1. CALL_REQUEST ──────────────────────→ │
     │    (Numéro Alice)                       │ 2. Vérifie disponibilité
     │                                         │ 3. Cherche dans contacts
     │ 4. ←────────────── CALL_RINGING ────────│ 4. Active sonnerie
     │    (Confirmation)                       │
     │                                         │
     │ ════════ PHASE 2 : CONNEXION ═══════════│
     │                                         │
     │ 5. ←────────────── CALL_ACCEPT ─────────│ 5. Bob décroche
     │                                         │
     │ 6. Bascule en mode VOIX (SF7/BW250)    │ 6. Bascule en mode VOIX
     │                                         │
     │ ════════ PHASE 3 : COMMUNICATION ═══════│
     │                                         │
     │ 7. VOICE_DATA ────────────────────────→ │
     │ 8. VOICE_DATA ────────────────────────→ │
     │ 9. ←─────────────── VOICE_DATA ────────│ 9. Bob parle
     │    (Échange half-duplex)                │
     │                                         │
     │ ════════ PHASE 4 : TERMINAISON ═════════│
     │                                         │
     │ 10. CALL_END ─────────────────────────→ │
     │ 11. ←────────────── CALL_END ──────────│ 11. Confirmation
     │                                         │
     │ 12. Retour mode DATA (SF9/BW125)       │ 12. Retour mode DATA
```

### Timeouts

| Étape | Timeout | Action si dépassé |
|-------|---------|-------------------|
| CALL_REQUEST → CALL_RINGING | 5 secondes | Réessayer (×3) |
| CALL_REQUEST → CALL_ACCEPT | 30 secondes | Annuler l'appel |
| VOICE_DATA → VOICE_DATA | 10 secondes | Fin d'appel (silence) |
| CALL_END → CALL_END | 3 secondes | Forcer fin d'appel |

### États d'un appel

```
                    ┌──────────┐
                    │   IDLE   │
                    └────┬─────┘
                         │
            ┌────────────┼────────────┐
            ▼            │            ▼
      ┌──────────┐       │      ┌──────────┐
      │ DIALING  │       │      │ RINGING  │
      │(sortant) │       │      │(entrant) │
      └────┬─────┘       │      └────┬─────┘
           │             │           │
           ▼             │           ▼
      ┌──────────┐       │      ┌──────────┐
      │RINGING   │       │      │ ACTIVE   │
      │REMOTE    │       │      │(décroché)│
      └────┬─────┘       │      └────┬─────┘
           │             │           │
           └─────────────┼───────────┘
                         ▼
                   ┌──────────┐
                   │  ACTIVE  │
                   │(en appel)│
                   └────┬─────┘
                        │
                        ▼
                   ┌──────────┐
                   │ ENDING   │
                   └────┬─────┘
                        │
                        ▼
                   ┌──────────┐
                   │  ENDED   │
                   └──────────┘
```

---

## Protocole SMS

### Envoi d'un message simple (≤ 160 caractères)

```
ÉMETTEUR                                RÉCEPTEUR
    │                                       │
    │ 1. SMS_TEXT ────────────────────────→ │
    │    (msgId=42, frag=1/1, "Salut!")     │ 2. Stocke le message
    │                                       │ 3. Notification
    │ 4. ←──────────────── SMS_ACK ──────── │
    │    (msgId=42, OK)                     │
    │                                       │
    │ 5. Confirmation "Envoyé"              │
```

### Envoi d'un message long (> 160 caractères)

```
ÉMETTEUR                                RÉCEPTEUR
    │                                       │
    │ 1. SMS_TEXT (frag=1/3, "Lorem...") ─→ │
    │ 2. ←────────────────────── SMS_ACK ── │
    │ 3. SMS_TEXT (frag=2/3, "ipsum...") ─→ │
    │ 4. ←────────────────────── SMS_ACK ── │
    │ 5. SMS_TEXT (frag=3/3, "dolor...") ─→ │
    │ 6. ←────────────────────── SMS_ACK ── │
    │                                       │
    │                                       │ 7. Assemble les fragments
    │                                       │ 8. Notification complète
    │ 9. ←─────────────── SMS_DELIVERY ──── │
```

### Timeouts SMS

| Étape | Timeout | Action |
|-------|---------|--------|
| SMS_TEXT → SMS_ACK | 10 secondes | Réessayer (×3) |
| Fragment → Fragment suivant | 5 secondes | Abandonner |
| Assemblage fragments | 30 secondes | Supprimer fragments |

---

## Protocole de routage

### Découverte du réseau

```
NOUVEAU TÉLÉPHONE                        RÉSEAU EXISTANT
       │                                       │
       │ 1. PRESENCE (broadcast) ────────────→ │
       │    "Je suis 0x0001, numéro 0001"      │
       │                                       │
       │ 2. ←────────── PRESENCE_ACK ─────────│ (chaque téléphone répond)
       │                                       │
       │ 3. DNS_REQUEST (broadcast) ──────────→ │
       │    "Qui est le numéro 0002 ?"         │
       │                                       │
       │ 4. ←────────── DNS_RESPONSE ─────────│
       │    "0002 = ID 0x0002 (Bob)"          │
```

### Table de routage

Chaque téléphone maintient une table de routage :

```
┌────────────┬──────────┬──────────┬──────────┬──────────┐
│ Destination│ Next Hop │ Hops     │ Qualité  │ Dernière │
│ ID         │ ID       │          │ (0-100)  │ activité │
├────────────┼──────────┼──────────┼──────────┼──────────┤
│ 0x0002     │ 0x0002   │ 1 (dir.) │ 95       │ 10s      │
│ 0x0003     │ 0x0002   │ 2        │ 70       │ 30s      │
│ 0x0004     │ 0x0005   │ 2        │ 60       │ 60s      │
└────────────┴──────────┴──────────┴──────────┴──────────┘
```

### Résolution DNS distribuée

```
1. Résolution locale (numéro hex → ID)
   "0002" → 0x0002

2. Cache DNS (TTL = 120 secondes)
   "0002" → 0x0002 (encore valide ?)

3. Table des voisins
   Chercher dans les voisins connus

4. Broadcast DNS
   Envoyer DNS_REQUEST à 0xFFFF
   Attendre DNS_RESPONSE
```

---

## Protocole de présence

### Annonce périodique

Chaque téléphone annonce sa présence toutes les 30 secondes :

```
┌────────────────────────────────────────────────────────┐
│ PRESENCE (broadcast 0xFFFF)                             │
├────────────────────────────────────────────────────────┤
│ Phone Number : "0001"                                   │
│ Nickname     : "Alice"                                  │
│ Device Type  : 0x01 (Téléphone)                        │
│ TX Power     : 17 dBm                                   │
│ Battery      : 85%                                      │
│ Status       : 0x00 (Disponible)                        │
└────────────────────────────────────────────────────────┘
```

### Statuts possibles

| Code | Statut | Description |
|------|--------|-------------|
| `0x00` | Disponible | Prêt à recevoir des appels |
| `0x01` | Occupé | En communication |
| `0x02` | Ne pas déranger | Silencieux |
| `0x03` | Absent | Hors de portée |
| `0x04` | Relais | Mode relais activé |

---

## Sécurité et chiffrement

### Modes de sécurité

| Mode | Description | Activation |
|------|-------------|------------|
| **Aucun** | Pas de chiffrement | Par défaut |
| **AES-128 ECB** | Chiffrement simple | Optionnel |
| **AES-128 CBC** | Chiffrement recommandé | Optionnel |

### Format d'un paquet chiffré

```
┌──────────┬──────────┬──────────┬──────────┬──────────┬──────────┐
│ Encrypted│ Cipher   │ Key ID   │ IV       │ Data     │ Data     │
│ Flag     │ Type     │ 2 octets │ 16 octets│ Length   │          │
│ 1 octet  │ 1 octet  │          │ (CBC)    │ 2 octets │          │
└──────────┴──────────┴──────────┴──────────┴──────────┴──────────┘

Encrypted Flag : 0x01 = chiffré, 0x00 = clair
Cipher Type    : 0x01 = AES-128-ECB, 0x02 = AES-128-CBC
Key ID         : Identifiant de la clé utilisée
IV             : Vecteur d'initialisation (mode CBC uniquement)
```

### Gestion des clés

- Clé par défaut : définie dans `config.h`
- Jusqu'à 10 clés stockables
- Clé active sélectionnable dans les paramètres
- Génération de clé basée sur l'UID du MCU + timestamp

---

## Gestion des erreurs

### Types d'erreurs

| Erreur | Cause | Action |
|--------|-------|--------|
| **CRC Error** | Paquet corrompu | Ignorer le paquet |
| **Timeout** | Pas de réponse | Réessayer (max 3) |
| **Buffer Full** | Plus de place | Rejeter le paquet |
| **Invalid ID** | ID inconnu | DNS_REQUEST broadcast |
| **Busy** | Destinataire occupé | Notifier l'appelant |
| **Offline** | Destinataire hors ligne | Message "Indisponible" |

### Stratégie de retransmission

```
Tentative 1 : immédiate
Tentative 2 : après 500ms
Tentative 3 : après 1500ms
Abandon     : après 3 échecs
```

### Codes d'erreur

| Code | Nom | Description |
|------|-----|-------------|
| `0xE0` | `ERR_TIMEOUT` | Délai dépassé |
| `0xE1` | `ERR_BUSY` | Occupé |
| `0xE2` | `ERR_OFFLINE` | Hors ligne |
| `0xE3` | `ERR_REJECTED` | Refusé |
| `0xE4` | `ERR_NETWORK` | Erreur réseau |
| `0xE5` | `ERR_CRYPTO` | Erreur chiffrement |

---

## Paramètres radio

### Configuration Voix (faible latence)

| Paramètre | Valeur |
|-----------|--------|
| Fréquence | 868.0 MHz |
| Spreading Factor | 7 |
| Bande passante | 250 kHz |
| Coding Rate | 4/5 |
| Puissance TX | 17 dBm |
| Préambule | 8 symboles |
| CRC | Désactivé |
| Débit effectif | ~5.5 kbps |
| Latence | ~80ms |
| Portée | ~5 km |

### Configuration Data (longue portée)

| Paramètre | Valeur |
|-----------|--------|
| Fréquence | 868.0 MHz |
| Spreading Factor | 9 |
| Bande passante | 125 kHz |
| Coding Rate | 4/8 |
| Puissance TX | 17 dBm |
| Préambule | 12 symboles |
| CRC | Activé |
| Débit effectif | ~1.8 kbps |
| Latence | ~300ms |
| Portée | ~15 km |

---

## Exemples

### Exemple 1 : Appel complet (hexadécimal)

```
Étape 1 : CALL_REQUEST (Alice → Bob)
AA 10 00 01 00 02 01 10 30 30 30 31 00 41 6C 69 63 65
│  │  │     │     │  │  └──────────────────────────────┘
│  │  │     │     │  │         Payload : "0001\0Alice"
│  │  │     │     │  └─ Size = 16
│  │  │     │     └──── Seq = 1
│  │  │     └────────── Target = 0x0002 (Bob)
│  │  └──────────────── Sender = 0x0001 (Alice)
│  └─────────────────── Type = CALL_REQUEST
└────────────────────── Sync = 0xAA

Étape 2 : CALL_RINGING (Bob → Alice)
AA 11 00 02 00 01 01 00
│  │  │     │     │  └─ Size = 0 (pas de payload)
│  │  │     │     └──── Seq = 1
│  │  │     └────────── Target = 0x0001 (Alice)
│  │  └──────────────── Sender = 0x0002 (Bob)
│  └─────────────────── Type = CALL_RINGING
└────────────────────── Sync = 0xAA

Étape 3 : CALL_ACCEPT (Bob → Alice)
AA 12 00 02 00 01 02 00
```

### Exemple 2 : SMS simple (hexadécimal)

```
SMS_TEXT : "Salut" de Alice à Bob
AA 30 00 01 00 02 05 0F 00 2A 01 01 53 61 6C 75 74
│  │  │     │     │  │  └────────────────────────────┘
│  │  │     │     │  │    Payload : msgId=42, frag=1/1, "Salut"
│  │  │     │     │  └─ Size = 15 (2+1+1+5+padding)
│  │  │     │     └──── Seq = 5
│  │  │     └────────── Target = 0x0002
│  │  └──────────────── Sender = 0x0001
│  └─────────────────── Type = SMS_TEXT
└────────────────────── Sync = 0xAA
```

### Exemple 3 : VOICE_DATA (hexadécimal)

```
Paquet audio ADPCM (32 octets compressés)
AA 20 00 01 00 02 0A 22 01 [32 octets ADPCM]
│  │  │     │     │  │  │  └── Données audio
│  │  │     │     │  │  └───── Codec = ADPCM
│  │  │     │     │  └──────── Size = 34
│  │  │     │     └─────────── Seq = 10
│  │  │     └───────────────── Target = 0x0002
│  │  └─────────────────────── Sender = 0x0001
│  └────────────────────────── Type = VOICE_DATA
└───────────────────────────── Sync = 0xAA
```

---

## 📚 Références

- [Architecture du projet](ARCHITECTURE.md)
- [Schéma électronique](SCHEMATIC.md)
- [Manuel utilisateur](USER_MANUAL.md)
- [Datasheet SX1278](https://www.semtech.com/products/wireless-rf/lora-connect/sx1278)
```

---