/**
 * ---------------------------------------------------------------------------
 * routing.h - Routage et découverte réseau pour Téléphone LoRa
 * ---------------------------------------------------------------------------
 * 
 * Ce fichier déclare la classe RoutingManager qui gère :
 * - La découverte des autres téléphones sur le réseau
 * - La table de routage (numéro → ID → chemin)
 * - La résolution DNS distribuée (numéro → ID)
 * - Les pings pour tester la connectivité
 * - La gestion des sauts (hops) pour les futurs relais
 * - Les annonces de présence périodiques
 */

#ifndef ROUTING_H
#define ROUTING_H

#include "stm32f1xx_hal.h"
#include "config.h"

// ============================================
// NOMBRE MAXIMUM D'ENTRÉES DANS LES TABLES
// ============================================
#define MAX_NEIGHBORS       20      // Voisins directs connus
#define MAX_ROUTES          30      // Routes complètes
#define MAX_DNS_CACHE       50      // Cache DNS (numéro → ID)

// ============================================
// ÉTAT D'UN VOISIN
// ============================================
typedef enum {
    NEIGHBOR_UNKNOWN,       // Jamais vu
    NEIGHBOR_ONLINE,        // En ligne et joignable
    NEIGHBOR_AWAY,          // Vu récemment mais plus joignable
    NEIGHBOR_OFFLINE        // Hors ligne confirmé
} NeighborState_t;

// ============================================
// STRUCTURE D'UN VOISIN
// ============================================
typedef struct {
    uint16_t phoneId;           // ID unique du voisin
    char phoneNumber[16];       // Numéro de téléphone
    char nickname[32];          // Surnom ou nom
    NeighborState_t state;      // État actuel
    int8_t rssi;               // Force du signal (dBm)
    int8_t snr;                // Rapport signal/bruit (dB)
    uint8_t hopCount;           // Nombre de sauts pour l'atteindre
    uint16_t viaNeighbor;       // ID du voisin par lequel passer (0 = direct)
    uint32_t lastSeen;          // Dernière fois qu'on l'a vu
    uint32_t firstSeen;         // Première fois qu'on l'a vu
    bool canRelay;              // Peut servir de relais ?
} Neighbor_t;

// ============================================
// STRUCTURE D'UNE ROUTE
// ============================================
typedef struct {
    uint16_t destinationId;     // ID de la destination finale
    uint16_t nextHopId;         // Prochain saut (voisin direct)
    uint8_t totalHops;          // Nombre total de sauts
    uint8_t quality;            // Qualité de la route (0-100)
    uint32_t lastUsed;          // Dernière utilisation
    uint32_t created;           // Date de création
    bool active;                // Route active
} Route_t;

// ============================================
// STRUCTURE DU CACHE DNS
// ============================================
typedef struct {
    char number[16];            // Numéro recherché
    uint16_t phoneId;           // ID résolu
    uint32_t timestamp;         // Quand la résolution a été faite
    uint8_t ttl;               // Durée de vie (secondes)
} DNSCache_t;

// ============================================
// CLASSE PRINCIPALE
// ============================================
class RoutingManager {
    
private:
    // ============================================
    // TABLES DE DONNÉES
    // ============================================
    
    // Table des voisins connus
    Neighbor_t neighbors[MAX_NEIGHBORS];
    uint8_t neighborCount;
    
    // Table de routage
    Route_t routes[MAX_ROUTES];
    uint8_t routeCount;
    
    // Cache DNS
    DNSCache_t dnsCache[MAX_DNS_CACHE];
    uint8_t dnsCacheIndex;
    
    // ============================================
    // CONFIGURATION
    // ============================================
    
    // Intervalle d'annonce de présence (secondes)
    static const uint32_t PRESENCE_INTERVAL = 30;
    
    // Timeout pour considérer un voisin perdu (secondes)
    static const uint32_t NEIGHBOR_TIMEOUT = 120;
    
    // Timeout pour une requête DNS (ms)
    static const uint32_t DNS_TIMEOUT = 2000;
    
    // TTL du cache DNS (secondes)
    static const uint8_t DNS_CACHE_TTL = 120;
    
    // Nombre maximum de sauts pour une route
    static const uint8_t MAX_HOPS = 5;
    
    // ============================================
    // HORODATAGES
    // ============================================
    uint32_t lastPresenceAnnounce;  // Dernière annonce de présence
    uint32_t lastNeighborCleanup;   // Dernier nettoyage des voisins
    
    // ============================================
    // MÉTHODES PRIVÉES
    // ============================================
    
    // Envoie une annonce de présence
    bool announcePresence(void);
    
    // Envoie un ping à un voisin
    bool sendPing(uint16_t targetId);
    
    // Envoie une réponse pong
    bool sendPong(uint16_t targetId);
    
    // Envoie une requête DNS broadcast
    bool sendDNSRequest(const char* number);
    
    // Envoie une réponse DNS
    bool sendDNSResponse(uint16_t requesterId, const char* number, uint16_t phoneId);
    
    // Ajoute un voisin à la table
    Neighbor_t* addNeighbor(uint16_t id, const char* number, const char* name, int8_t rssi);
    
    // Met à jour les informations d'un voisin existant
    bool updateNeighbor(uint16_t id, int8_t rssi, uint8_t hops);
    
    // Supprime les voisins trop anciens
    void cleanupNeighbors(void);
    
    // Ajoute une route à la table
    bool addRoute(uint16_t destination, uint16_t nextHop, uint8_t hops, uint8_t quality);
    
    // Trouve la meilleure route vers une destination
    Route_t* findBestRoute(uint16_t destinationId);
    
    // Vérifie si une route est encore valide
    bool isRouteValid(Route_t* route);
    
    // Met en cache une résolution DNS
    void cacheDNSResult(const char* number, uint16_t phoneId);
    
    // Cherche dans le cache DNS
    uint16_t lookupDNSCache(const char* number);
    
    // Nettoie le cache DNS des entrées expirées
    void cleanupDNSCache(void);
    
public:
    // ============================================
    // CONSTRUCTEUR ET INITIALISATION
    // ============================================
    RoutingManager();
    void init(void);
    
    // ============================================
    // BOUCLE PRINCIPALE
    // ============================================
    void process(void);
    
    // ============================================
    // RÉSOLUTION NUMÉRO → ID
    // ============================================
    
    // Résout un numéro en ID (local + réseau)
    uint16_t resolveNumber(const char* number);
    
    // Résolution locale uniquement
    uint16_t localResolve(const char* number);
    
    // Résolution réseau (broadcast DNS)
    uint16_t networkResolve(const char* number);
    
    // ============================================
    // GESTION DES VOISINS
    // ============================================
    
    // Retourne le nombre de voisins connus
    uint8_t getNeighborCount(void);
    
    // Retourne un voisin par index
    Neighbor_t* getNeighbor(uint8_t index);
    
    // Trouve un voisin par ID
    Neighbor_t* findNeighbor(uint16_t id);
    
    // Trouve un voisin par numéro
    Neighbor_t* findNeighborByNumber(const char* number);
    
    // Retourne le nombre de voisins en ligne
    uint8_t getOnlineNeighborCount(void);
    
    // ============================================
    // TESTS DE CONNECTIVITÉ
    // ============================================
    
    // Teste si un voisin est joignable directement
    bool canReachDirectly(uint16_t targetId);
    
    // Mesure la qualité de la connexion vers un voisin
    uint8_t measureLinkQuality(uint16_t targetId);
    
    // Ping un voisin pour tester la latence
    uint32_t pingNeighbor(uint16_t targetId);
    
    // ============================================
    // ROUTAGE
    // ============================================
    
    // Trouve le prochain saut pour atteindre une destination
    uint16_t getNextHop(uint16_t destinationId);
    
    // Calcule le nombre de sauts vers une destination
    uint8_t getHopCount(uint16_t destinationId);
    
    // Vérifie si une destination est accessible
    bool isReachable(uint16_t destinationId);
    
    // Retourne la meilleure route
    Route_t* getBestRoute(uint16_t destinationId);
    
    // ============================================
    // TRAITEMENT DES PAQUETS RÉSEAU
    // ============================================
    
    // Traite un paquet de présence
    void handlePresence(uint16_t senderId, uint8_t* payload, uint8_t size);
    
    // Traite un ping entrant
    void handlePing(uint16_t senderId);
    
    // Traite un pong entrant
    void handlePong(uint16_t senderId, int8_t rssi);
    
    // Traite une requête DNS
    void handleDNSRequest(uint16_t requesterId, const char* number);
    
    // Traite une réponse DNS
    void handleDNSResponse(uint16_t responderId, const char* number, uint16_t phoneId);
    
    // ============================================
    // INFORMATIONS RÉSEAU
    // ============================================
    
    // Retourne le nombre de téléphones sur le réseau
    uint8_t getNetworkSize(void);
    
    // Affiche la table de routage (debug)
    void printRoutingTable(void);
    
    // Retourne des statistiques réseau
    void getNetworkStats(uint8_t* totalNodes, uint8_t* onlineNodes, uint8_t* routes);
    
    // ============================================
    // NETTOYAGE
    // ============================================
    
    // Supprime toutes les entrées
    void clearAll(void);
    
    // Réinitialise les tables
    void reset(void);
};

#endif // ROUTING_H