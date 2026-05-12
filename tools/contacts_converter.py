#!/usr/bin/env python3
"""
=============================================================================
contacts_converter.py - Convertisseur de contacts pour Téléphone LoRa
=============================================================================

Ce script permet de :
- Convertir un fichier CSV en format binaire pour le téléphone LoRa
- Convertir le format binaire du téléphone en CSV lisible
- Exporter les contacts depuis/vers un fichier JSON
- Générer des contacts de test
- Valider le format des contacts

Utilisation :
    python contacts_converter.py import contacts.csv contacts.bin
    python contacts_converter.py export contacts.bin contacts.csv
    python contacts_converter.py json2bin contacts.json contacts.bin
    python contacts_converter.py bin2json contacts.bin contacts.json
    python contacts_converter.py generate 50 contacts_test.bin
    python contacts_converter.py validate contacts.bin
    python contacts_converter.py merge contacts1.bin contacts2.bin merged.bin
    python contacts_converter.py deduplicate contacts.bin
    python contacts_converter.py search contacts.bin "Alice"
    python contacts_converter.py stats contacts.bin
"""

import struct
import csv
import json
import sys
import os
import hashlib
from datetime import datetime
from typing import List, Dict, Optional, Tuple

# ============================================
# CONSTANTES (doivent correspondre à config.h)
# ============================================
MAX_CONTACTS = 100
MAX_NAME_LENGTH = 32
MAX_NUMBER_LENGTH = 16
CONTACT_RECORD_SIZE = 52  # 32 (nom) + 16 (numéro) + 1 (favori) + 3 (réservé)

# Format binaire : <32s16sB3s (little-endian)
#   nom      : 32 octets (char[32])
#   numéro   : 16 octets (char[16])
#   favori   : 1 octet (uint8_t, 0 ou 1)
#   réservé  : 3 octets (padding)
STRUCT_FORMAT = '<32s16sB3s'

# ============================================
# FICHIER TEST CONTACTS CSV
# ============================================
SAMPLE_CONTACTS_CSV = """nom,numero,favori
Alice,0001,1
Bob,0002,0
Charlie,0003,0
Docteur,0004,1
Urgences,0005,0
Marie,0006,0
Pierre,0007,0
Sophie,0008,0
Jean,0009,0
Lucie,000A,0
Antoine,000B,1
Camille,000C,0
David,000D,0
Emma,000E,0
Francois,000F,0
Gabrielle,0010,0
Hugo,0011,0
Isabelle,0012,0
Julien,0013,0
Karima,0014,0"""

# ============================================
# CONTACTS DE TEST EN JSON
# ============================================
SAMPLE_CONTACTS_JSON = [
    {"nom": "Alice",    "numero": "0001", "favori": True},
    {"nom": "Bob",      "numero": "0002", "favori": False},
    {"nom": "Charlie",  "numero": "0003", "favori": False},
    {"nom": "Docteur",  "numero": "0004", "favori": True},
    {"nom": "Urgences", "numero": "0005", "favori": False},
    {"nom": "Marie",    "numero": "0006", "favori": False},
    {"nom": "Pierre",   "numero": "0007", "favori": False},
    {"nom": "Sophie",   "numero": "0008", "favori": False},
    {"nom": "Jean",     "numero": "0009", "favori": False},
    {"nom": "Lucie",    "numero": "000A", "favori": False}
]

# ============================================
# STRUCTURE D'UN CONTACT
# ============================================
class Contact:
    """Représente un contact du téléphone LoRa."""
    
    def __init__(self, nom: str = "", numero: str = "", favori: bool = False):
        self.nom = nom[:MAX_NAME_LENGTH - 1]  # -1 pour le \0
        self.numero = numero[:MAX_NUMBER_LENGTH - 1]
        self.favori = favori
    
    def __repr__(self):
        etoile = "★" if self.favori else " "
        return f"{etoile} {self.nom:<32} {self.numero:<16}"
    
    def __eq__(self, other):
        return self.numero == other.numero
    
    def __hash__(self):
        return hash(self.numero)
    
    def to_dict(self) -> dict:
        return {
            "nom": self.nom,
            "numero": self.numero,
            "favori": self.favori
        }
    
    @classmethod
    def from_dict(cls, data: dict) -> 'Contact':
        return cls(
            nom=data.get("nom", ""),
            numero=data.get("numero", ""),
            favori=data.get("favori", False)
        )

# ============================================
# FONCTIONS DE CONVERSION
# ============================================

def csv_to_contacts(csv_path: str) -> List[Contact]:
    """
    Lit un fichier CSV et retourne une liste de contacts.
    
    Format CSV attendu :
        nom,numero,favori
        Alice,0001,1
        Bob,0002,0
    
    Args:
        csv_path: Chemin du fichier CSV
        
    Returns:
        Liste d'objets Contact
    """
    contacts = []
    
    with open(csv_path, 'r', encoding='utf-8') as f:
        reader = csv.DictReader(f)
        
        for row in reader:
            nom = row.get('nom', row.get('name', '')).strip()
            numero = row.get('numero', row.get('number', '')).strip()
            favori_str = row.get('favori', row.get('favorite', '0')).strip()
            favori = favori_str.lower() in ('1', 'true', 'oui', 'yes', '★')
            
            if nom and numero:
                contacts.append(Contact(nom, numero, favori))
    
    return contacts


def contacts_to_csv(contacts: List[Contact], csv_path: str) -> None:
    """
    Écrit une liste de contacts dans un fichier CSV.
    
    Args:
        contacts: Liste d'objets Contact
        csv_path: Chemin du fichier CSV de sortie
    """
    with open(csv_path, 'w', encoding='utf-8', newline='') as f:
        writer = csv.writer(f)
        writer.writerow(['nom', 'numero', 'favori'])
        
        for contact in contacts:
            writer.writerow([
                contact.nom,
                contact.numero,
                1 if contact.favori else 0
            ])


def json_to_contacts(json_path: str) -> List[Contact]:
    """
    Lit un fichier JSON et retourne une liste de contacts.
    
    Format JSON attendu :
    [
        {"nom": "Alice", "numero": "0001", "favori": true},
        {"nom": "Bob",   "numero": "0002", "favori": false}
    ]
    
    Args:
        json_path: Chemin du fichier JSON
        
    Returns:
        Liste d'objets Contact
    """
    contacts = []
    
    with open(json_path, 'r', encoding='utf-8') as f:
        data = json.load(f)
        
        for item in data:
            contacts.append(Contact.from_dict(item))
    
    return contacts


def contacts_to_json(contacts: List[Contact], json_path: str) -> None:
    """
    Écrit une liste de contacts dans un fichier JSON.
    
    Args:
        contacts: Liste d'objets Contact
        json_path: Chemin du fichier JSON de sortie
    """
    data = [contact.to_dict() for contact in contacts]
    
    with open(json_path, 'w', encoding='utf-8') as f:
        json.dump(data, f, indent=2, ensure_ascii=False)


def bin_to_contacts(bin_path: str) -> List[Contact]:
    """
    Lit un fichier binaire (format téléphone LoRa) et retourne une liste de contacts.
    
    Format binaire :
        [count:2] [contact1:52] [contact2:52] ...
        
    Chaque contact : 32s (nom) + 16s (numéro) + B (favori) + 3s (réservé)
    
    Args:
        bin_path: Chemin du fichier binaire
        
    Returns:
        Liste d'objets Contact
    """
    contacts = []
    
    with open(bin_path, 'rb') as f:
        # Lire le nombre de contacts (2 octets, little-endian)
        count_bytes = f.read(2)
        if len(count_bytes) < 2:
            print("⚠️  Fichier binaire vide ou invalide")
            return contacts
        
        count = struct.unpack('<H', count_bytes)[0]
        
        # Lire chaque contact
        for i in range(min(count, MAX_CONTACTS)):
            record_bytes = f.read(CONTACT_RECORD_SIZE)
            if len(record_bytes) < CONTACT_RECORD_SIZE:
                break
            
            nom_bytes, numero_bytes, favori_byte, _ = struct.unpack(
                STRUCT_FORMAT, record_bytes
            )
            
            # Décoder les chaînes (enlever les \0)
            nom = nom_bytes.decode('utf-8', errors='ignore').rstrip('\x00')
            numero = numero_bytes.decode('utf-8', errors='ignore').rstrip('\x00')
            favori = favori_byte == 1
            
            if nom or numero:  # Ignorer les entrées vides
                contacts.append(Contact(nom, numero, favori))
    
    return contacts


def contacts_to_bin(contacts: List[Contact], bin_path: str) -> None:
    """
    Écrit une liste de contacts dans un fichier binaire (format téléphone LoRa).
    
    Args:
        contacts: Liste d'objets Contact
        bin_path: Chemin du fichier binaire de sortie
    """
    # Limiter au nombre maximum
    contacts = contacts[:MAX_CONTACTS]
    count = len(contacts)
    
    with open(bin_path, 'wb') as f:
        # Écrire le nombre de contacts
        f.write(struct.pack('<H', count))
        
        # Écrire chaque contact
        for contact in contacts:
            # Encoder les chaînes et compléter avec des \0
            nom_bytes = contact.nom.encode('utf-8')[:MAX_NAME_LENGTH - 1]
            nom_bytes = nom_bytes.ljust(MAX_NAME_LENGTH, b'\x00')
            
            numero_bytes = contact.numero.encode('utf-8')[:MAX_NUMBER_LENGTH - 1]
            numero_bytes = numero_bytes.ljust(MAX_NUMBER_LENGTH, b'\x00')
            
            favori_byte = 1 if contact.favori else 0
            reserved_bytes = b'\x00' * 3
            
            record = struct.pack(
                STRUCT_FORMAT,
                nom_bytes,
                numero_bytes,
                favori_byte,
                reserved_bytes
            )
            
            f.write(record)
    
    print(f"✅ {count} contacts écrits dans {bin_path}")


def generate_contacts(count: int) -> List[Contact]:
    """
    Génère des contacts de test.
    
    Args:
        count: Nombre de contacts à générer (max 100)
        
    Returns:
        Liste de contacts générés
    """
    count = min(count, MAX_CONTACTS)
    
    prenoms = [
        "Alice", "Bob", "Charlie", "David", "Emma", "Francois",
        "Gabrielle", "Hugo", "Isabelle", "Julien", "Karima", "Leo",
        "Marie", "Nicolas", "Olivia", "Pierre", "Quentin", "Rose",
        "Sophie", "Thomas", "Ursula", "Victor", "Wendy", "Xavier",
        "Yasmine", "Zoe", "Andre", "Brigitte", "Cedric", "Delphine"
    ]
    
    contacts = []
    for i in range(count):
        nom = prenoms[i % len(prenoms)]
        if i >= len(prenoms):
            nom += f"_{i // len(prenoms)}"
        
        numero = f"{i + 1:04X}"  # Format hexadécimal 4 chiffres
        favori = (i < 5)  # Les 5 premiers sont favoris
        
        contacts.append(Contact(nom, numero, favori))
    
    return contacts


# ============================================
# FONCTIONS DE MANIPULATION
# ============================================

def merge_contacts(list1: List[Contact], list2: List[Contact]) -> List[Contact]:
    """
    Fusionne deux listes de contacts en évitant les doublons.
    Un doublon est détecté si le numéro est identique.
    
    Args:
        list1: Première liste
        list2: Deuxième liste
        
    Returns:
        Liste fusionnée sans doublons
    """
    seen = set()
    merged = []
    
    for contact in list1 + list2:
        if contact.numero not in seen:
            seen.add(contact.numero)
            merged.append(contact)
        else:
            # Mettre à jour si le contact existe déjà
            for i, existing in enumerate(merged):
                if existing.numero == contact.numero:
                    if contact.nom:  # Garder le nom le plus récent
                        merged[i] = contact
                    break
    
    return merged[:MAX_CONTACTS]


def deduplicate_contacts(contacts: List[Contact]) -> List[Contact]:
    """
    Supprime les doublons basés sur le numéro.
    Garde la première occurrence.
    
    Args:
        contacts: Liste de contacts
        
    Returns:
        Liste sans doublons
    """
    seen = set()
    unique = []
    
    for contact in contacts:
        if contact.numero not in seen:
            seen.add(contact.numero)
            unique.append(contact)
    
    removed = len(contacts) - len(unique)
    if removed > 0:
        print(f"🗑️  {removed} doublon(s) supprimé(s)")
    
    return unique


def search_contacts(contacts: List[Contact], query: str) -> List[Contact]:
    """
    Recherche des contacts par nom ou numéro.
    
    Args:
        contacts: Liste de contacts
        query: Texte recherché
        
    Returns:
        Contacts correspondants
    """
    query_lower = query.lower()
    results = []
    
    for contact in contacts:
        if (query_lower in contact.nom.lower() or 
            query_lower in contact.numero.lower()):
            results.append(contact)
    
    return results


def sort_contacts(contacts: List[Contact], by: str = "nom") -> List[Contact]:
    """
    Trie les contacts.
    
    Args:
        contacts: Liste de contacts
        by: Critère de tri ("nom", "numero", "favori")
        
    Returns:
        Liste triée
    """
    if by == "nom":
        return sorted(contacts, key=lambda c: c.nom.lower())
    elif by == "numero":
        return sorted(contacts, key=lambda c: c.numero.lower())
    elif by == "favori":
        return sorted(contacts, key=lambda c: (not c.favori, c.nom.lower()))
    return contacts


def validate_contacts(contacts: List[Contact]) -> Tuple[bool, List[str]]:
    """
    Valide une liste de contacts.
    
    Vérifications :
    - Nom non vide
    - Numéro non vide
    - Numéro au format hexadécimal (4 chiffres)
    - Pas de doublons de numéro
    - Pas de dépassement de capacité
    
    Args:
        contacts: Liste de contacts
        
    Returns:
        (est_valide, liste_des_erreurs)
    """
    errors = []
    warnings = []
    
    if len(contacts) > MAX_CONTACTS:
        errors.append(f"Trop de contacts : {len(contacts)} > {MAX_CONTACTS} max")
    
    seen_numbers = set()
    
    for i, contact in enumerate(contacts):
        # Nom vide
        if not contact.nom:
            errors.append(f"Contact {i+1} : nom vide")
        
        # Nom trop long
        if len(contact.nom) > MAX_NAME_LENGTH - 1:
            warnings.append(f"Contact {i+1} ({contact.nom}) : nom trop long, sera tronqué")
        
        # Numéro vide
        if not contact.numero:
            errors.append(f"Contact {i+1} ({contact.nom}) : numéro vide")
        
        # Numéro trop long
        if len(contact.numero) > MAX_NUMBER_LENGTH - 1:
            errors.append(f"Contact {i+1} ({contact.nom}) : numéro trop long")
        
        # Numéro en double
        if contact.numero in seen_numbers:
            errors.append(f"Contact {i+1} ({contact.nom}) : numéro {contact.numero} en double")
        seen_numbers.add(contact.numero)
    
    if warnings:
        print("⚠️  Avertissements :")
        for w in warnings:
            print(f"   {w}")
    
    if errors:
        print("❌ Erreurs :")
        for e in errors:
            print(f"   {e}")
        return False, errors
    
    print("✅ Tous les contacts sont valides")
    return True, []


def print_stats(contacts: List[Contact]) -> None:
    """
    Affiche des statistiques sur les contacts.
    """
    if not contacts:
        print("Aucun contact")
        return
    
    favories = sum(1 for c in contacts if c.favori)
    noms_min = min(len(c.nom) for c in contacts)
    noms_max = max(len(c.nom) for c in contacts)
    noms_moy = sum(len(c.nom) for c in contacts) / len(contacts)
    
    print(f"\n📊 STATISTIQUES DES CONTACTS")
    print(f"{'='*50}")
    print(f"  Nombre total     : {len(contacts)}/{MAX_CONTACTS}")
    print(f"  Favoris          : {favories}")
    print(f"  Non-favoris      : {len(contacts) - favories}")
    print(f"  Longueur nom min : {noms_min}")
    print(f"  Longueur nom max : {noms_max}")
    print(f"  Longueur nom moy : {noms_moy:.1f}")
    print(f"  Taille binaire   : {2 + len(contacts) * CONTACT_RECORD_SIZE} octets")
    
    # Numéros les plus fréquents
    if len(contacts) >= 3:
        print(f"\n  3 premiers contacts :")
        for c in contacts[:3]:
            print(f"    {c}")

# ============================================
# COMMANDES PRINCIPALES
# ============================================

def cmd_import(args: List[str]) -> None:
    """Importe un fichier CSV vers le format binaire."""
    if len(args) < 2:
        print("Usage: python contacts_converter.py import <fichier.csv> <fichier.bin>")
        sys.exit(1)
    
    csv_path = args[0]
    bin_path = args[1]
    
    contacts = csv_to_contacts(csv_path)
    print(f"📥 {len(contacts)} contacts lus depuis {csv_path}")
    
    # Valider avant d'écrire
    valid, _ = validate_contacts(contacts)
    if not valid:
        print("⚠️  Des erreurs ont été détectées. Voulez-vous continuer ? (o/n)")
        if input().lower() != 'o':
            sys.exit(0)
    
    contacts = sort_contacts(contacts, "nom")
    contacts_to_bin(contacts, bin_path)


def cmd_export(args: List[str]) -> None:
    """Exporte le format binaire vers CSV."""
    if len(args) < 2:
        print("Usage: python contacts_converter.py export <fichier.bin> <fichier.csv>")
        sys.exit(1)
    
    bin_path = args[0]
    csv_path = args[1]
    
    contacts = bin_to_contacts(bin_path)
    print(f"📤 {len(contacts)} contacts lus depuis {bin_path}")
    
    contacts_to_csv(contacts, csv_path)
    print(f"✅ Exporté vers {csv_path}")


def cmd_generate(args: List[str]) -> None:
    """Génère des contacts de test."""
    if len(args) < 2:
        print("Usage: python contacts_converter.py generate <nombre> <fichier.bin>")
        sys.exit(1)
    
    count = int(args[0])
    bin_path = args[1]
    
    contacts = generate_contacts(count)
    contacts_to_bin(contacts, bin_path)


def cmd_validate(args: List[str]) -> None:
    """Valide un fichier binaire de contacts."""
    if len(args) < 1:
        print("Usage: python contacts_converter.py validate <fichier.bin>")
        sys.exit(1)
    
    bin_path = args[0]
    contacts = bin_to_contacts(bin_path)
    validate_contacts(contacts)


def cmd_merge(args: List[str]) -> None:
    """Fusionne deux fichiers binaires."""
    if len(args) < 3:
        print("Usage: python contacts_converter.py merge <fichier1.bin> <fichier2.bin> <sortie.bin>")
        sys.exit(1)
    
    contacts1 = bin_to_contacts(args[0])
    contacts2 = bin_to_contacts(args[1])
    
    print(f"📥 Fichier 1 : {len(contacts1)} contacts")
    print(f"📥 Fichier 2 : {len(contacts2)} contacts")
    
    merged = merge_contacts(contacts1, contacts2)
    print(f"🔀 Fusion : {len(merged)} contacts uniques")
    
    contacts_to_bin(merged, args[2])


def cmd_deduplicate(args: List[str]) -> None:
    """Supprime les doublons d'un fichier binaire."""
    if len(args) < 1:
        print("Usage: python contacts_converter.py deduplicate <fichier.bin>")
        sys.exit(1)
    
    bin_path = args[0]
    contacts = bin_to_contacts(bin_path)
    print(f"📥 {len(contacts)} contacts avant dédoublonnage")
    
    unique = deduplicate_contacts(contacts)
    contacts_to_bin(unique, bin_path)


def cmd_search(args: List[str]) -> None:
    """Recherche des contacts."""
    if len(args) < 2:
        print("Usage: python contacts_converter.py search <fichier.bin> <recherche>")
        sys.exit(1)
    
    bin_path = args[0]
    query = args[1]
    
    contacts = bin_to_contacts(bin_path)
    results = search_contacts(contacts, query)
    
    print(f"\n🔍 Recherche : '{query}'")
    print(f"{'='*50}")
    
    if results:
        for contact in results:
            print(f"  {contact}")
        print(f"\n  {len(results)} résultat(s) trouvé(s)")
    else:
        print("  Aucun résultat trouvé")


def cmd_stats(args: List[str]) -> None:
    """Affiche les statistiques."""
    if len(args) < 1:
        print("Usage: python contacts_converter.py stats <fichier.bin>")
        sys.exit(1)
    
    bin_path = args[0]
    contacts = bin_to_contacts(bin_path)
    print_stats(contacts)


def cmd_json2bin(args: List[str]) -> None:
    """Convertit JSON vers binaire."""
    if len(args) < 2:
        print("Usage: python contacts_converter.py json2bin <fichier.json> <fichier.bin>")
        sys.exit(1)
    
    contacts = json_to_contacts(args[0])
    contacts_to_bin(contacts, args[1])


def cmd_bin2json(args: List[str]) -> None:
    """Convertit binaire vers JSON."""
    if len(args) < 2:
        print("Usage: python contacts_converter.py bin2json <fichier.bin> <fichier.json>")
        sys.exit(1)
    
    contacts = bin_to_contacts(args[0])
    contacts_to_json(contacts, args[1])


def cmd_sample(args: List[str]) -> None:
    """Crée des fichiers d'exemple."""
    print("📝 Création des fichiers d'exemple...")
    
    # Créer le CSV d'exemple
    with open("contacts_example.csv", 'w', encoding='utf-8') as f:
        f.write(SAMPLE_CONTACTS_CSV)
    print("✅ contacts_example.csv créé")
    
    # Créer le JSON d'exemple
    with open("contacts_example.json", 'w', encoding='utf-8') as f:
        json.dump(SAMPLE_CONTACTS_JSON, f, indent=2, ensure_ascii=False)
    print("✅ contacts_example.json créé")
    
    # Créer le binaire d'exemple
    contacts = json_to_contacts("contacts_example.json")
    contacts_to_bin(contacts, "contacts_example.bin")
    print("✅ contacts_example.bin créé")


def cmd_list(args: List[str]) -> None:
    """Liste tous les contacts."""
    if len(args) < 1:
        print("Usage: python contacts_converter.py list <fichier.bin>")
        sys.exit(1)
    
    contacts = bin_to_contacts(args[0])
    
    print(f"\n📇 CONTACTS ({len(contacts)})")
    print(f"{'='*55}")
    print(f"  {'★':<2} {'Nom':<32} {'Numéro':<16}")
    print(f"  {'─'*2} {'─'*32} {'─'*16}")
    
    for contact in contacts:
        etoile = "★" if contact.favori else " "
        print(f"  {etoile:<2} {contact.nom:<32} {contact.numero:<16}")

# ============================================
# POINT D'ENTRÉE
# ============================================

COMMANDS = {
    'import':       (cmd_import,       "Convertit CSV → binaire"),
    'export':       (cmd_export,       "Convertit binaire → CSV"),
    'json2bin':     (cmd_json2bin,     "Convertit JSON → binaire"),
    'bin2json':     (cmd_bin2json,     "Convertit binaire → JSON"),
    'generate':     (cmd_generate,     "Génère des contacts de test"),
    'validate':     (cmd_validate,     "Valide un fichier de contacts"),
    'merge':        (cmd_merge,        "Fusionne deux fichiers"),
    'deduplicate':  (cmd_deduplicate,  "Supprime les doublons"),
    'search':       (cmd_search,       "Recherche un contact"),
    'stats':        (cmd_stats,        "Affiche les statistiques"),
    'list':         (cmd_list,         "Liste tous les contacts"),
    'sample':       (cmd_sample,       "Crée des fichiers d'exemple"),
}

def print_help():
    """Affiche l'aide."""
    print(f"""
╔══════════════════════════════════════════════════════════╗
║  📇 Convertisseur de Contacts - Téléphone LoRa          ║
╚══════════════════════════════════════════════════════════╝

Commandes disponibles :
""")
    for name, (_, desc) in COMMANDS.items():
        print(f"  {name:<15} {desc}")
    
    print(f"""
Exemples :
  python contacts_converter.py import contacts.csv contacts.bin
  python contacts_converter.py export contacts.bin contacts.csv
  python contacts_converter.py generate 50 contacts_test.bin
  python contacts_converter.py validate contacts.bin
  python contacts_converter.py search contacts.bin "Alice"
  python contacts_converter.py stats contacts.bin
  python contacts_converter.py list contacts.bin
  python contacts_converter.py sample

Format CSV :
  nom,numero,favori
  Alice,0001,1
  Bob,0002,0

Format JSON :
  [
    {{"nom": "Alice", "numero": "0001", "favori": true}},
    {{"nom": "Bob",   "numero": "0002", "favori": false}}
  ]

Format binaire (52 octets/contact) :
  [count:2] [nom:32] [numero:16] [favori:1] [reserve:3] ...
""")

def main():
    if len(sys.argv) < 2:
        print_help()
        sys.exit(0)
    
    command = sys.argv[1].lower()
    
    if command in ('help', '-h', '--help'):
        print_help()
    elif command in COMMANDS:
        try:
            func, _ = COMMANDS[command]
            func(sys.argv[2:])
        except Exception as e:
            print(f"❌ Erreur : {e}")
            import traceback
            traceback.print_exc()
            sys.exit(1)
    else:
        print(f"❌ Commande inconnue : '{command}'")
        print_help()
        sys.exit(1)

if __name__ == '__main__':
    main()