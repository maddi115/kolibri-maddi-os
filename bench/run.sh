#!/bin/bash
# Times the same two jobs in JavaScript, AssemblyScript and C. Lower is better. The check numbers must all match.
# Needs: node, wabt, gcc-multilib (sudo apt install nodejs npm wabt gcc-multilib)
set -e; cd "$(dirname "$0")"; mkdir -p out
${ASC:-npx -y -p assemblyscript asc} bench.ts -O3 --noAssert --runtime stub --use abort= --initialMemory 64 -o out/bench.wasm
wasm2c out/bench.wasm -n bench -o out/bench.w.c; cp out/bench.w.h out/bench.h 2>/dev/null || true
RT=$(dirname "$(find /usr -name wasm-rt-impl.c 2>/dev/null | head -1)")
F="-m32 -march=i586 -std=gnu99 -Os -fno-pic -no-pie -fno-stack-protector -DNDEBUG -DWASM_RT_USE_STACK_DEPTH_COUNT=0 -DWASM_RT_MEMCHECK_SIGNAL_HANDLER=0 -w"   # the KolibriOS build settings
gcc $F bench.c main.c -o out/c
gcc $F -DW -I"$RT" -Iout out/bench.w.c main.c "$RT"/wasm-rt-impl.c $(ls "$RT"/wasm-rt-mem-impl.c 2>/dev/null) -lm -o out/as
echo; echo "                                     tags primes (ms)"
node bench.mjs
echo "KolibriOS style AssemblyScript x86   $(out/as)"
echo "KolibriOS style plain C              $(out/c)"
