#!/bin/bash

PI_IP="${1:-$PI_ADRR}"
USERNAME="jopi"
BASE_DIR="$(pwd)/ros2_ws"
SRC_DIR="${BASE_DIR}/src"

BUILD_RPI="${BASE_DIR}/build_rpi"
INSTALL_RPI="${BASE_DIR}/install_rpi"
LOG_RPI="${BASE_DIR}/log_rpi"

if [ -z "$PI_IP" ]; then
  echo "❌ Error : raspberry pi address missing"
  echo "Usage: ./docker/cross_compile.sh <PI_IP>"
  exit 1
fi

mkdir -p "$BUILD_RPI" "$INSTALL_RPI" "$LOG_RPI"

echo "🚀 Running compilation in the docker container..."

docker run --rm \
  --user $(id -u):$(id -g) \
  -v "${SRC_DIR}:/home/dev/ros2_ws/src" \
  -v "${BUILD_RPI}:/home/dev/ros2_ws/build" \
  -v "${INSTALL_RPI}:/home/dev/ros2_ws/install" \
  -v "${LOG_RPI}:/home/dev/ros2_ws/log" \
  rpi-builder

if [ $? -ne 0 ]; then
  echo "❌ Compilation failed."
  exit 1
fi

echo "✅ Compilation success !"
echo "🚀 Transfering to Raspberry Pi (${PI_IP})..."

scp -r "${INSTALL_RPI}/" "${USERNAME}@${PI_IP}:/home/${USERNAME}/ros2_ws/install"

if [ $? -eq 0 ]; then
  echo "🎉 Transfert successfully done !"
else
  echo "❌ SCP transfert failed."
fi