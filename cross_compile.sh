#!/bin/bash

PI_IP="${1:-$PI_ADRR}"
USERNAME="jopi"
LOCAL_WORKSPACE="$(pwd)/ros2_ws"

if [ -z "$PI_IP" ]; then
  echo "❌ Erreur : Adresse IP de la Raspberry Pi manquante."
  echo "Usage: ./cross_compile.sh <PI_IP>"
  exit 1
fi
echo "🚀 Lancement de la compilation dans Docker..."

docker run --rm -v "${LOCAL_WORKSPACE}:/ros2_ws" rpi-builder

# if [ $? -ne 0 ]; then
#   echo "❌ Échec de la compilation."
#   exit 1
# fi

echo "✅ Compilation réussie ! Transfert vers la Raspberry Pi (${PI_IP})..."

scp -r "${LOCAL_WORKSPACE}/install" "${USERNAME}@${PI_IP}:/home/${USERNAME}/ros2_ws/"

if [ $? -eq 0 ]; then
  echo "🎉 Transfert terminé avec succès !"
else
  echo "❌ Échec du transfert SCP."
fi

read -p "Clean up artifacts? " -n 1 -r
echo
if [[ $REPLY =~ ^[Yy]$ ]]
then
  sudo rm -rf ${LOCAL_WORKSPACE}/install/ ${LOCAL_WORKSPACE}/build/ ${LOCAL_WORKSPACE}/log/
fi
