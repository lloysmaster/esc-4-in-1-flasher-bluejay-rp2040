#!/bin/sh
# Uso: test/run.sh <ruta a un clon de github.com/stylesuxx/esc-configurator>
set -e
cd "$(dirname "$0")/.."
out=$(mktemp -d)
gcc -std=gnu11 -Wall -Wextra -Werror -I. -Isrc src/msp.c src/four_way.c src/blheli_boot.c src/esc_bus.c test/hal_sim.c -o "$out/sim"
node test/test_host.js "$1" "$out/sim"
JITTER=5 node test/test_host.js "$1" "$out/sim"
rm -rf "$out"
