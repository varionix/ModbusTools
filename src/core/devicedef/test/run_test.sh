#!/bin/sh
# Baut und startet devicedef_test ohne das Projekt-Buildsystem.
#
# Voraussetzungen: Qt5 (Core, Gui, Xml) samt moc und pkg-config, g++ mit C++17,
# und ein Checkout von ModbusLib (im Fork ist der Submodul "modbus" leer, siehe .gitmodules).
#
# Aufruf: MODBUSLIB=/pfad/zu/ModbusLib ./run_test.sh
# (MODBUSLIB zeigt auf das Verzeichnis, das den Ordner "src" enthaelt)
set -eu

HERE=$(cd "$(dirname "$0")" && pwd)
DD="$HERE/.."
SDK="$HERE/../../sdk"
ML="${MODBUSLIB:?MODBUSLIB nicht gesetzt}/src"
OUT=$(mktemp -d)
trap 'rm -rf "$OUT"' EXIT

CFLAGS="$(pkg-config --cflags Qt5Core Qt5Gui Qt5Xml) -std=c++17 -fPIC -w"
LIBS="$(pkg-config --libs Qt5Core Qt5Gui Qt5Xml) -lpthread"

# moc fuer die zwei Header mit Q_NAMESPACE
moc -I"$SDK" -I"$ML" "$SDK/mbcore.h" -o "$OUT/moc_mbcore.cpp"
moc -DQT_CORE_LIB -I"$ML" "$ML/ModbusGlobal.h" -o "$OUT/moc_ModbusGlobal.cpp"

# ModbusLib ohne die Qt-Port-Klassen, dazu die unix-Plattformdateien und ModbusQt.cpp
SRCS="$(ls "$ML"/*.cpp) $(ls "$ML"/unix/*.cpp) $SDK/mbcore.cpp $OUT/moc_mbcore.cpp $OUT/moc_ModbusGlobal.cpp"
SRCS="$SRCS $DD/core_devicedef.cpp $HERE/devicedef_test.cpp"

i=0
for f in $SRCS; do
    i=$((i + 1))
    # shellcheck disable=SC2086
    g++ $CFLAGS -DQT_CORE_LIB -I"$SDK" -I"$ML" -I"$ML/unix" -I"$DD" -c "$f" -o "$OUT/$i.o"
done

# shellcheck disable=SC2086
g++ "$OUT"/*.o -o "$OUT/devicedef_test" $LIBS
QT_QPA_PLATFORM=offscreen "$OUT/devicedef_test" "$DD/example.mbdev"
