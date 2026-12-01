#!/bin/sh
# Integrationspruefung gegen die gebaute libmbcore/libmodbus.
# Aufruf: BUILD=/pfad/zu/build/Release MODBUSLIB=/pfad/zu/ModbusLib ./run_integration.sh
set -eu
HERE=$(cd "$(dirname "$0")" && pwd)
CORE="$HERE/../.."
BUILD="${BUILD:?BUILD nicht gesetzt (Verzeichnis mit libmbcore.so)}"
ML="${MODBUSLIB:?MODBUSLIB nicht gesetzt}/src"
OUT=$(mktemp -d)
trap 'rm -rf "$OUT"' EXIT
Q="Qt5Core Qt5Gui Qt5Xml Qt5Widgets"
# shellcheck disable=SC2046
g++ -std=c++17 -fPIC -w $(pkg-config --cflags $Q) -DQT_CORE_LIB \
    -I"$CORE" -I"$CORE/sdk" -I"$CORE/project" -I"$CORE/core" -I"$ML" -I"$ML/unix" \
    "$HERE/integration_test.cpp" -o "$OUT/integ" \
    -L"$BUILD" -lmbcore -lmodbus $(pkg-config --libs $Q) -Wl,-rpath,"$BUILD"
QT_QPA_PLATFORM=offscreen "$OUT/integ"
