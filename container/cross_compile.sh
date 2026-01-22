#!/bin/bash

# Configuration
PI_IP="${1:-$PI_ADRR}"
USERNAME="jopi"
LOCAL_INSTALL_DIR="/home/joachimperrin/implem/ros2_ws" # Le répertoire où le dossier 'install' sera créé localement

# --- 1. Copie des Artefacts depuis l'Image ---

echo "🚀 Création d'un conteneur temporaire pour la copie..."
# Crée un conteneur arrêté à partir de l'image (rapide et pas besoin de PID ou de boucle)
docker create --name temp_builder ros2pi-builder

echo "📦 Copie des artefacts compilés vers l'hôte..."
# Copie le répertoire d'installation (qui contient le build)
# Le chemin de destination est le répertoire local où vous voulez le récupérer.
docker cp temp_builder:/ros2_ws/install ${LOCAL_INSTALL_DIR}/

echo "🗑️ Suppression du conteneur temporaire..."
# Supprime le conteneur créé
docker rm temp_builder

# Vérifier si la copie a réussi (vérification simple de l'existence du répertoire)
if [ ! -d "${LOCAL_INSTALL_DIR}/install" ]; then
    echo "❌ Échec de la copie du répertoire 'install'. Le processus s'arrête."
    exit 1
fi

# --- 2. Transfert vers le Raspberry Pi ---

echo "📡 Transfert vers le Raspberry Pi (${PI_IP})..."
# Transfert de l'installation compilée
scp -r ${LOCAL_INSTALL_DIR}/install ${USERNAME}@${PI_IP}:/home/${USERNAME}/ros2_ws/install

echo "✅ Déploiement terminé !"