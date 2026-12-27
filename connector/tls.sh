#!/bin/bash
# Builds build/libtls.a, the https part, from the Mbed TLS that comes with KolibriOS. Needs the KolibriOS source:
#   bash connector/tls.sh ~/kolibrios
set -e; cd "$(dirname "$0")/.."; SRC="$1/programs/develop/libraries/kos_mbedtls"; [ -d "$SRC" ] || { echo "Tell me where the KolibriOS source is"; exit 1; }
rm -rf build/tls; mkdir -p build/tls/o; cp -r "$SRC" build/tls/src; patch -p1 -d build/tls/src < connector/tls.patch
S=build/tls/src; T=$S/tf-psa-crypto; C="$PWD/connector"
F="-m32 -march=i586 -std=gnu99 -Os -ffreestanding -fno-pic -fno-stack-protector -fno-asynchronous-unwind-tables -fcf-protection=none -ffunction-sections -fdata-sections -fno-common -D_FORTIFY_SOURCE=0 -DNDEBUG -DMBEDTLS_TEST_SW_INET_PTON -w"
I="-I$S/library -I$S/include -I$S -I$T/include -I$T/drivers/builtin/include -I$T/dispatch -I$T/core -I$T/drivers/builtin/src -I$T/platform -I$T/utilities -I$T/extras -I$S/jitterentropy -I$S/jitterentropy/src"
D=(-DMBEDTLS_CONFIG_FILE="\"$C/tls_config.h\"" -DTF_PSA_CRYPTO_CONFIG_FILE="\"$C/tls_crypto.h\""); n=0
for f in $(grep -oE '"[a-z0-9_./-]+\.c"' $S/library/Tupfile.lua | tr -d '"' | grep -v "libtcc\|net_sockets\|neon\|aesce\|jitterentropy" | sort -u); do n=$((n+1)); gcc $F $I "${D[@]}" -c $S/library/$f -o build/tls/o/$n.o; done
for f in $S/jitterentropy/src/*.c; do n=$((n+1)); gcc ${F/-Os/-O0} $I "${D[@]}" -c $f -o build/tls/o/$n.o; done   # not made faster on purpose: it collects randomness from timing
gcc $F $I "${D[@]}" -c connector/tls.c -o build/tls/o/tls.o
rm -f build/libtls.a; ar rcs build/libtls.a build/tls/o/*.o; ls -l build/libtls.a
