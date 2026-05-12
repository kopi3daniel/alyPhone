#!/bin/bash
# =============================================================================
# flash_tool.sh - Outil de flash pour le Téléphone LoRa
# =============================================================================
#
# Ce script permet de :
# - Compiler et flasher le firmware sur le STM32
# - Flasher différents environnements (release, debug, test)
# - Sauvegarder/restaurer les données utilisateur (contacts, SMS, paramètres)
# - Effacer la mémoire Flash
# - Vérifier l'état du STM32
# - Afficher les logs série
#
# Dépendances :
# - PlatformIO CLI (pio)
# - STM32CubeProgrammer ou st-flash
# - screen ou minicom (pour les logs)
#
# Usage :
#   ./flash_tool.sh build          # Compiler le projet
#   ./flash_tool.sh flash          # Compiler et flasher
#   ./flash_tool.sh release        # Compiler en mode release et flasher
#   ./flash_tool.sh debug          # Compiler en mode debug et flasher
#   ./flash_tool.sh test           # Exécuter les tests
#   ./flash_tool.sh monitor        # Afficher les logs série
#   ./flash_tool.sh backup         # Sauvegarder les données utilisateur
#   ./flash_tool.sh restore        # Restaurer les données utilisateur
#   ./flash_tool.sh erase          # Effacer toute la Flash
#   ./flash_tool.sh info           # Informations sur le STM32
#   ./flash_tool.sh clean          # Nettoyer les fichiers de build
#   ./flash_tool.sh setup          # Installer les dépendances
#   ./flash_tool.sh flash_all      # Flasher plusieurs téléphones
#   ./flash_tool.sh help           # Afficher l'aide
# =============================================================================

# ============================================
# CONFIGURATION
# ============================================

# Nom du projet
PROJECT_NAME="LoRaPhone"
PROJECT_DIR="$(cd "$(dirname "$0")/.." && pwd)"

# Fichiers
PLATFORMIO_INI="${PROJECT_DIR}/platformio.ini"
BACKUP_DIR="${PROJECT_DIR}/backups"
BUILD_DIR="${PROJECT_DIR}/.pio/build"

# Environnements PlatformIO
ENV_DEFAULT="bluepill_f103c8"
ENV_TEST_KEYBOARD="test_keyboard"
ENV_TEST_LORA="test_lora"
ENV_TEST_AUDIO="test_audio"

# Port série (détection automatique ou manuel)
SERIAL_PORT="${SERIAL_PORT:-/dev/ttyUSB0}"
BAUDRATE=115200

# Flash tool (stlink, serial, dfu)
UPLOAD_PROTOCOL="${UPLOAD_PROTOCOL:-stlink}"

# Couleurs pour les messages
RED='\033[0;31m'
GREEN='\033[0;32m'
YELLOW='\033[1;33m'
BLUE='\033[0;34m'
CYAN='\033[0;36m'
NC='\033[0m' # No Color
BOLD='\033[1m'

# ============================================
# FONCTIONS UTILITAIRES
# ============================================

print_banner() {
    echo -e "${CYAN}"
    echo "╔══════════════════════════════════════════════╗"
    echo "║                                              ║"
    echo "║   📱 FLASH TOOL - TÉLÉPHONE LORA             ║"
    echo "║                                              ║"
    echo "╚══════════════════════════════════════════════╝"
    echo -e "${NC}"
}

print_success() {
    echo -e "${GREEN}✅ $1${NC}"
}

print_error() {
    echo -e "${RED}❌ $1${NC}"
}

print_warning() {
    echo -e "${YELLOW}⚠️  $1${NC}"
}

print_info() {
    echo -e "${BLUE}ℹ️  $1${NC}"
}

print_step() {
    echo -e "${BOLD}📌 $1${NC}"
}

# Vérifier que PlatformIO est installé
check_platformio() {
    if ! command -v pio &> /dev/null; then
        print_error "PlatformIO n'est pas installé"
        echo "Installez-le avec : pip install platformio"
        echo "Ou visitez : https://platformio.org/install"
        exit 1
    fi
}

# Vérifier que le projet existe
check_project() {
    if [ ! -f "$PLATFORMIO_INI" ]; then
        print_error "Fichier platformio.ini introuvable dans $PROJECT_DIR"
        exit 1
    fi
}

# Détecter le port série
detect_serial_port() {
    # Chercher les ports USB série courants
    for port in /dev/ttyUSB* /dev/ttyACM* /dev/cu.usbserial* /dev/cu.SLAB_USBtoUART; do
        if [ -e "$port" ]; then
            SERIAL_PORT="$port"
            print_info "Port série détecté : $SERIAL_PORT"
            return 0
        fi
    done
    
    print_warning "Aucun port série détecté automatiquement"
    print_info "Utilisation du port par défaut : $SERIAL_PORT"
    return 1
}

# Vérifier la connexion au STM32
check_connection() {
    print_step "Vérification de la connexion au STM32..."
    
    if [ "$UPLOAD_PROTOCOL" = "stlink" ]; then
        if command -v st-info &> /dev/null; then
            st-info --probe > /dev/null 2>&1
            if [ $? -eq 0 ]; then
                print_success "STM32 détecté via ST-Link"
                return 0
            else
                print_error "STM32 non détecté. Vérifiez la connexion ST-Link"
                return 1
            fi
        else
            print_warning "st-info non installé, impossible de vérifier"
            return 0
        fi
    elif [ "$UPLOAD_PROTOCOL" = "serial" ]; then
        if [ -e "$SERIAL_PORT" ]; then
            print_success "Port série $SERIAL_PORT disponible"
            return 0
        else
            print_error "Port série $SERIAL_PORT non trouvé"
            return 1
        fi
    fi
}

# Créer le dossier de backup
ensure_backup_dir() {
    if [ ! -d "$BACKUP_DIR" ]; then
        mkdir -p "$BACKUP_DIR"
        print_info "Dossier de backup créé : $BACKUP_DIR"
    fi
}

# ============================================
# COMMANDES PRINCIPALES
# ============================================

cmd_build() {
    print_step "Compilation du projet..."
    cd "$PROJECT_DIR"
    pio run
    if [ $? -eq 0 ]; then
        print_success "Compilation réussie"
    else
        print_error "Échec de la compilation"
        exit 1
    fi
}

cmd_flash() {
    print_step "Compilation et flash du firmware..."
    check_connection || exit 1
    
    cd "$PROJECT_DIR"
    pio run --target upload
    if [ $? -eq 0 ]; then
        print_success "Firmware flashé avec succès"
    else
        print_error "Échec du flash"
        exit 1
    fi
}

cmd_release() {
    print_step "Compilation en mode RELEASE..."
    cd "$PROJECT_DIR"
    pio run -e "$ENV_DEFAULT" --target upload
    if [ $? -eq 0 ]; then
        print_success "Version release flashée"
        print_info "Taille du firmware :"
        ls -lh "$BUILD_DIR/$ENV_DEFAULT/firmware.bin" 2>/dev/null || \
        ls -lh "$BUILD_DIR/$ENV_DEFAULT/firmware.elf" 2>/dev/null
    fi
}

cmd_debug() {
    print_step "Compilation en mode DEBUG..."
    cd "$PROJECT_DIR"
    pio run -e "$ENV_DEFAULT" --target upload
    if [ $? -eq 0 ]; then
        print_success "Version debug flashée"
        print_info "Lancement du moniteur série..."
        sleep 1
        pio device monitor --baud $BAUDRATE
    fi
}

cmd_test() {
    print_step "Exécution des tests..."
    cd "$PROJECT_DIR"
    
    local test_env="${1:-$ENV_TEST_KEYBOARD}"
    
    case "$test_env" in
        keyboard|clavier)
            test_env="$ENV_TEST_KEYBOARD"
            print_info "Test du clavier..."
            ;;
        lora)
            test_env="$ENV_TEST_LORA"
            print_info "Test du module LoRa..."
            ;;
        audio)
            test_env="$ENV_TEST_AUDIO"
            print_info "Test du module audio..."
            ;;
        all|tous)
            print_info "Exécution de tous les tests..."
            for env in "$ENV_TEST_KEYBOARD" "$ENV_TEST_LORA" "$ENV_TEST_AUDIO"; do
                print_step "Test : $env"
                pio run -e "$env" --target upload
                pio device monitor --baud $BAUDRATE
            done
            return
            ;;
        *)
            print_error "Test inconnu : $test_env"
            echo "Tests disponibles : keyboard, lora, audio, all"
            return 1
            ;;
    esac
    
    check_connection || exit 1
    pio run -e "$test_env" --target upload
    if [ $? -eq 0 ]; then
        print_success "Test flashé. Lancement du moniteur..."
        sleep 1
        pio device monitor --baud $BAUDRATE
    fi
}

cmd_monitor() {
    print_step "Ouverture du moniteur série..."
    detect_serial_port
    
    cd "$PROJECT_DIR"
    echo ""
    print_info "Affichage des logs (Ctrl+A puis K pour quitter)..."
    echo ""
    sleep 1
    
    # Essayer d'abord avec PlatformIO
    if command -v pio &> /dev/null; then
        pio device monitor --baud $BAUDRATE --port "$SERIAL_PORT"
    # Sinon utiliser screen
    elif command -v screen &> /dev/null; then
        screen "$SERIAL_PORT" $BAUDRATE
    # Sinon utiliser minicom
    elif command -v minicom &> /dev/null; then
        minicom -D "$SERIAL_PORT" -b $BAUDRATE
    else
        print_error "Aucun outil de monitoring trouvé"
        echo "Installez screen : sudo apt install screen"
        echo "Ou minicom : sudo apt install minicom"
        exit 1
    fi
}

cmd_backup() {
    print_step "Sauvegarde des données utilisateur..."
    ensure_backup_dir
    check_connection || exit 1
    
    local timestamp=$(date +"%Y%m%d_%H%M%S")
    local backup_file="${BACKUP_DIR}/backup_${timestamp}.bin"
    
    print_info "Création du backup : $backup_file"
    
    # Utiliser st-flash pour lire la mémoire
    if [ "$UPLOAD_PROTOCOL" = "stlink" ]; then
        # Adresse des données : 0x0800F000 (dernières pages de la Flash)
        st-flash read "$backup_file" 0x0800F000 0x1000
        if [ $? -eq 0 ]; then
            print_success "Backup créé : $backup_file"
        else
            print_error "Échec du backup"
        fi
    else
        print_warning "Backup uniquement disponible avec ST-Link"
        print_info "Utilisez : ./flash_tool.sh backup (avec ST-Link connecté)"
    fi
    
    # Lister les backups existants
    echo ""
    print_info "Backups disponibles :"
    ls -lh "$BACKUP_DIR"/*.bin 2>/dev/null || echo "  Aucun"
}

cmd_restore() {
    print_step "Restauration des données utilisateur..."
    ensure_backup_dir
    check_connection || exit 1
    
    # Lister les backups
    echo "Backups disponibles :"
    local i=1
    local backups=()
    while IFS= read -r file; do
        backups+=("$file")
        echo "  $i) $(basename "$file") ($(ls -lh "$file" | awk '{print $5}'))"
        ((i++))
    done < <(ls -1 "$BACKUP_DIR"/*.bin 2>/dev/null)
    
    if [ ${#backups[@]} -eq 0 ]; then
        print_error "Aucun backup trouvé dans $BACKUP_DIR"
        exit 1
    fi
    
    # Demander quel backup restaurer
    echo -n "Choisissez le backup à restaurer (1-${#backups[@]}) : "
    read choice
    
    if [ "$choice" -ge 1 ] && [ "$choice" -le "${#backups[@]}" ]; then
        local restore_file="${backups[$choice-1]}"
        
        print_warning "ATTENTION : Cela va écraser les données actuelles !"
        echo -n "Confirmer la restauration ? (o/N) : "
        read confirm
        
        if [ "$confirm" = "o" ] || [ "$confirm" = "O" ]; then
            if [ "$UPLOAD_PROTOCOL" = "stlink" ]; then
                st-flash write "$restore_file" 0x0800F000
                if [ $? -eq 0 ]; then
                    print_success "Données restaurées depuis $(basename "$restore_file")"
                else
                    print_error "Échec de la restauration"
                fi
            fi
        else
            print_info "Restauration annulée"
        fi
    else
        print_error "Choix invalide"
    fi
}

cmd_erase() {
    print_step "Effacement de la mémoire Flash..."
    check_connection || exit 1
    
    print_warning "⚠️  ATTENTION : Cela va effacer TOUT le contenu du STM32 !"
    print_warning "   - Firmware"
    print_warning "   - Contacts"
    print_warning "   - Messages"
    print_warning "   - Paramètres"
    echo ""
    echo -n "Tapez 'EFFACER' pour confirmer : "
    read confirm
    
    if [ "$confirm" = "EFFACER" ]; then
        print_info "Effacement en cours..."
        
        if [ "$UPLOAD_PROTOCOL" = "stlink" ]; then
            st-flash erase
            if [ $? -eq 0 ]; then
                print_success "Flash effacée avec succès"
                print_info "Vous devez maintenant reflasher le firmware :"
                echo "  ./flash_tool.sh flash"
            fi
        elif [ "$UPLOAD_PROTOCOL" = "serial" ]; then
            print_info "Utilisation du bootloader série..."
            # Envoyer la commande d'effacement via le bootloader
            stm32flash -o "$SERIAL_PORT"
        else
            print_error "Protocole non supporté pour l'effacement"
        fi
    else
        print_info "Effacement annulé"
    fi
}

cmd_info() {
    print_step "Informations sur le STM32..."
    check_connection || exit 1
    
    if [ "$UPLOAD_PROTOCOL" = "stlink" ]; then
        echo ""
        echo "📋 INFORMATIONS STM32"
        echo "═══════════════════════════════════════"
        
        if command -v st-info &> /dev/null; then
            echo "  Chip ID    : $(st-info --chipid 2>/dev/null || echo 'N/A')"
            echo "  Flash size : $(st-info --flash 2>/dev/null || echo 'N/A') KB"
            echo "  SRAM size  : $(st-info --sram 2>/dev/null || echo 'N/A') KB"
            echo "  Serial     : $(st-info --serial 2>/dev/null || echo 'N/A')"
        fi
    fi
    
    echo ""
    echo "📁 PROJET"
    echo "═══════════════════════════════════════"
    echo "  Nom        : $PROJECT_NAME"
    echo "  Dossier    : $PROJECT_DIR"
    echo "  Protocole  : $UPLOAD_PROTOCOL"
    echo "  Port       : $SERIAL_PORT"
    
    if [ -f "$BUILD_DIR/$ENV_DEFAULT/firmware.bin" ]; then
        echo "  Firmware   : $(ls -lh "$BUILD_DIR/$ENV_DEFAULT/firmware.bin" | awk '{print $5}')"
    fi
}

cmd_clean() {
    print_step "Nettoyage des fichiers de build..."
    cd "$PROJECT_DIR"
    pio run --target clean
    rm -rf "$BUILD_DIR"
    print_success "Fichiers de build nettoyés"
}

cmd_setup() {
    print_step "Installation des dépendances..."
    
    echo ""
    echo "Vérification des outils requis..."
    echo "═══════════════════════════════════════"
    
    # Python
    if command -v python3 &> /dev/null; then
        print_success "Python 3 : $(python3 --version)"
    else
        print_error "Python 3 non installé"
    fi
    
    # PlatformIO
    if command -v pio &> /dev/null; then
        print_success "PlatformIO : $(pio --version 2>&1 | head -1)"
    else
        print_warning "PlatformIO non installé"
        echo "  pip install platformio"
    fi
    
    # ST-Link
    if command -v st-flash &> /dev/null; then
        print_success "ST-Link tools : installé"
    else
        print_warning "ST-Link tools non installés"
        echo "  sudo apt install stlink-tools"
    fi
    
    # Screen
    if command -v screen &> /dev/null; then
        print_success "Screen : installé"
    else
        print_warning "Screen non installé (pour les logs)"
        echo "  sudo apt install screen"
    fi
    
    # Python dependencies
    echo ""
    print_info "Installation des dépendances Python..."
    pip install pyserial 2>/dev/null
    
    echo ""
    print_info "Configuration de PlatformIO..."
    cd "$PROJECT_DIR"
    pio lib install 2>/dev/null
    
    print_success "Installation terminée"
}

cmd_flash_all() {
    print_step "Flash de plusieurs téléphones..."
    print_warning "Cette opération va flasher le firmware sur CHAQUE STM32 détecté"
    echo -n "Continuer ? (o/N) : "
    read confirm
    
    if [ "$confirm" != "o" ] && [ "$confirm" != "O" ]; then
        print_info "Annulé"
        return
    fi
    
    print_info "Débranchez tous les STM32 sauf le premier"
    echo "Appuyez sur Entrée quand c'est fait..."
    read
    
    local phone_count=1
    while true; do
        echo ""
        print_step "Flash du téléphone #$phone_count"
        
        if check_connection; then
            cd "$PROJECT_DIR"
            pio run --target upload
            
            if [ $? -eq 0 ]; then
                print_success "Téléphone #$phone_count flashé avec succès"
                ((phone_count++))
            fi
        fi
        
        echo ""
        echo -n "Brancher le téléphone suivant ? (o/N/q pour quitter) : "
        read answer
        
        if [ "$answer" = "q" ] || [ "$answer" = "Q" ]; then
            break
        elif [ "$answer" != "o" ] && [ "$answer" != "O" ]; then
            break
        fi
    done
    
    print_success "$((phone_count - 1)) téléphone(s) flashé(s)"
}

# ============================================
# AIDE
# ============================================

cmd_help() {
    print_banner
    echo ""
    echo "Usage : ./flash_tool.sh <commande> [options]"
    echo ""
    echo "Commandes :"
    echo "  build          Compiler le projet"
    echo "  flash          Compiler et flasher"
    echo "  release        Compiler en mode release et flasher"
    echo "  debug          Compiler en mode debug et flasher + logs"
    echo "  test [nom]     Exécuter les tests (keyboard, lora, audio, all)"
    echo "  monitor        Afficher les logs série"
    echo "  backup         Sauvegarder les données utilisateur"
    echo "  restore        Restaurer les données utilisateur"
    echo "  erase          Effacer toute la Flash (⚠️ danger !)"
    echo "  info           Afficher les informations"
    echo "  clean          Nettoyer les fichiers de build"
    echo "  setup          Installer les dépendances"
    echo "  flash_all      Flasher plusieurs téléphones"
    echo "  help           Afficher cette aide"
    echo ""
    echo "Variables d'environnement :"
    echo "  SERIAL_PORT      Port série (défaut : /dev/ttyUSB0)"
    echo "  UPLOAD_PROTOCOL  Protocole (stlink, serial)"
    echo ""
    echo "Exemples :"
    echo "  ./flash_tool.sh flash"
    echo "  ./flash_tool.sh test keyboard"
    echo "  ./flash_tool.sh flash_all"
    echo "  SERIAL_PORT=/dev/ttyACM0 ./flash_tool.sh monitor"
    echo "  UPLOAD_PROTOCOL=serial ./flash_tool.sh flash"
}

# ============================================
# POINT D'ENTRÉE
# ============================================

main() {
    print_banner
    
    # Vérifications de base
    check_platformio
    check_project
    
    # Traiter la commande
    local command="${1:-help}"
    shift 2>/dev/null || true
    
    case "$command" in
        build)
            cmd_build
            ;;
        flash)
            cmd_flash
            ;;
        release)
            cmd_release
            ;;
        debug)
            cmd_debug
            ;;
        test)
            cmd_test "$@"
            ;;
        monitor|logs|serial)
            cmd_monitor
            ;;
        backup|save)
            cmd_backup
            ;;
        restore|load)
            cmd_restore
            ;;
        erase|wipe)
            cmd_erase
            ;;
        info|status)
            cmd_info
            ;;
        clean)
            cmd_clean
            ;;
        setup|install)
            cmd_setup
            ;;
        flash_all|flash-all|all)
            cmd_flash_all
            ;;
        help|-h|--help|*)
            cmd_help
            ;;
    esac
    
    echo ""
    print_success "Terminé"
}

main "$@"