#!/bin/bash
# Übersetzt den Zeichencode des Monitors nach WebAssembly (www/monitor.wasm).
# Braucht nur clang + wasm-ld (Ubuntu: clang, lld) – keine libc, kein Emscripten.
set -e
cd "$(dirname "$0")/.."
# Firmware-Stand, zu dem dieser Zeichencode gehört: oberste Nummer der Neuerungsliste (steht in der Vorschau unter „Firmware“)
FW=$(grep -m1 -oE '^[0-9]{10}' firmware/AENDERUNGEN.txt)
F="-DFW_STAND=$FW --target=wasm32 -O2 -nostdlib -ffreestanding -fno-builtin-printf -fvisibility=hidden -I wasm/libc -I wasm -I firmware/pvmonitor"
clang $F -std=c11 -c wasm/libc/libc.c -o /tmp/pvm_libc.o
clang++ $F -std=c++17 -fno-exceptions -fno-rtti -fno-threadsafe-statics -c wasm/monitor.cpp -o /tmp/pvm_mon.o
wasm-ld --no-entry --export-dynamic --export=__wasm_call_ctors --strip-all --gc-sections \
  -z stack-size=262144 --initial-memory=33554432 /tmp/pvm_libc.o /tmp/pvm_mon.o -o www/monitor.wasm
ls -l www/monitor.wasm
