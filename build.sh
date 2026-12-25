#!/bin/sh
# Builds everything into build/: bt-switch.ovl, Always-Online.nro and the manual package.
# Needs devkitPro (devkitA64, libnx, switch-tools), clang + lld, python3 and zip.
# Every NX_* variable can be overridden to use a different toolchain.
set -e
cd "$(dirname "$0")"; ROOT=$PWD; OUT=$ROOT/build; TMP=$OUT/tmp; mkdir -p "$TMP"
VERSION=0.8.0; BT_VERSION=1.0.0; AUTHOR=sobraghe; ID=4200000000A1F0FF

: "${DEVKITPRO:=/opt/devkitpro}"
: "${NX_LIBNX:=$DEVKITPRO/libnx}"
: "${NX_TOOLS:=$DEVKITPRO/tools/bin}"
: "${NX_CC:=$DEVKITPRO/devkitA64/bin/aarch64-none-elf-gcc}"
: "${NX_CXX:=$DEVKITPRO/devkitA64/bin/aarch64-none-elf-g++}"
ARCH="-march=armv8-a+crc+crypto -mtune=cortex-a57 -mtp=soft -fPIE"
: "${NX_CFLAGS:=$ARCH -O2 -ffunction-sections -fdata-sections -D__SWITCH__ -I$NX_LIBNX/include}"
: "${NX_CXXFLAGS:=$NX_CFLAGS}"
: "${NX_FONT:=$ROOT/default_font.bin}"      # libnx: nx/data/default_font.bin
: "${NX_LINK:=nx_link}"                     # called as: $NX_LINK out.elf objects...
nx_link() { o=$1; shift; "$NX_CXX" -specs="$NX_LIBNX/switch.specs" $ARCH -Wl,--gc-sections "$@" -L"$NX_LIBNX/lib" -lnx -o "$o"; }
[ -f "$NX_FONT" ] || { echo "Missing $NX_FONT: copy nx/data/default_font.bin from the libnx sources"; exit 1; }

echo "== module"
F="--target=aarch64-none-elf -march=armv8-a -mtp=tpidrro_el0 -ffreestanding -fPIE -fvisibility=hidden -fno-stack-protector -fno-asynchronous-unwind-tables -O2 -Wall -Wextra -mgeneral-regs-only"
clang $F -D__SWITCH__ -isystem "$NX_LIBNX/include" -c module/main.c -o "$TMP/m_main.o"
clang $F -c module/crt0.s -o "$TMP/m_crt0.o"
ld.lld -pie --no-dynamic-linker -z max-page-size=0x1000 -z norelro --hash-style=sysv --build-id=none -T module/link.ld "$TMP/m_crt0.o" "$TMP/m_main.o" -o "$TMP/module.elf"
mkdir -p "$TMP/exefs"
"$NX_TOOLS/elf2nso" "$TMP/module.elf" "$TMP/exefs/main"
"$NX_TOOLS/npdmtool" module/always-online.json "$TMP/exefs/main.npdm"
"$NX_TOOLS/build_pfs0" "$TMP/exefs" "$TMP/exefs.nsp"

echo "== BT Switch"
"$NX_CC" $NX_CFLAGS -c bt-switch/radio.c -o "$TMP/b_radio.o"
"$NX_CXX" $NX_CXXFLAGS -std=c++20 -fno-exceptions -w -Ibt-switch/libtesla -c bt-switch/main.cpp -o "$TMP/b_main.o"
$NX_LINK "$TMP/bt.elf" "$TMP/b_main.o" "$TMP/b_radio.o"
"$NX_TOOLS/nacptool" --create "BT Switch" "$AUTHOR" "$BT_VERSION" "$TMP/bt.nacp"
"$NX_TOOLS/elf2nro" "$TMP/bt.elf" "$OUT/bt-switch.ovl" --nacp="$TMP/bt.nacp"

echo "== installer"
cd "$TMP"; cp "$OUT/bt-switch.ovl" .
python3 "$ROOT/installer/lingue.py" "$NX_FONT"          # lingue.h, carattere.h
python3 - <<'P'
d = open('exefs.nsp', 'rb').read()
open('modulo_dati.h', 'w').write('#pragma once\n#include <stddef.h>\nstatic const size_t modulo_nsp_dim=%d;\nstatic const unsigned char modulo_nsp[]={%s};\n' % (len(d), ','.join(map(str, d))))
P
for f in main installa schermo aggiorna; do "$NX_CC" $NX_CFLAGS -I. -I"$ROOT/installer" -c "$ROOT/installer/$f.c" -o "i_$f.o"; done
"$NX_CC" -c "$ROOT/installer/overlay_dati.s" -o i_overlay.o
$NX_LINK installer.elf i_main.o i_installa.o i_schermo.o i_aggiorna.o i_overlay.o
"$NX_TOOLS/nacptool" --create "Always Online" "$AUTHOR" "$VERSION" installer.nacp
"$NX_TOOLS/elf2nro" installer.elf "$OUT/Always-Online.nro" --icon="$ROOT/installer/icona.jpg" --nacp=installer.nacp

echo "== manual package"
M=manual/atmosphere/contents/$ID; mkdir -p "$M/flags"
cp exefs.nsp "$M/"; : > "$M/flags/boot2.flag"
printf '{"name":"Always Online","tid":"%s","requires_reboot":true}\n' "$ID" > "$M/toolbox.json"
(cd manual && zip -qFSr "$OUT/Always-Online-manual.zip" atmosphere)
ls -l "$OUT"
