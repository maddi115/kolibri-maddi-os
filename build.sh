#!/bin/bash
# Builds everything from source. Needs: node, wabt, gcc-multilib (sudo apt install nodejs npm wabt gcc-multilib)
set -e; cd "$(dirname "$0")"; mkdir -p bin build
${ASC:-npx -y -p assemblyscript asc} app/app.ts -O3 --noAssert --runtime stub --use abort= --initialMemory 16 -o app/app.wasm
wasm2c app/app.wasm -n app -o build/app.c
F="-m32 -march=i586 -std=gnu99 -Os -ffreestanding -fno-pic -fno-stack-protector -fno-asynchronous-unwind-tables -fcf-protection=none -ffunction-sections -DNDEBUG -DWASM_RT_USE_STACK_DEPTH_COUNT=0 -w -Ibuild"
kolibri(){ out=$1; shift; ld -m elf_i386 --gc-sections $MORE -T connector/link.ld build/head.o "$@" -o build/$out.elf 2>/dev/null; objcopy -O binary -j .text build/$out.elf bin/$out; }
gcc -m32 -c connector/head.s -o build/head.o
gcc $F -c build/app.c -o build/app.o; gcc $F -c connector/host.c -o build/host.o; 
# maddis.small has no https. It's the copy that KolibriOS keeps in memory, in case the stick won't open.
gcc $F -DNOTLS -c connector/host.c -o build/small.o; kolibri maddis.small build/app.o build/small.o
if [ -f build/libtls.a ]; then MORE="--defsym BIGSTACK=1" kolibri maddis build/app.o build/host.o build/libtls.a "$(gcc -m32 -print-libgcc-file-name)"
else echo "No https part yet, so bin/maddis is still the old one. First: bash connector/tls.sh PATH-TO-KOLIBRIOS-SOURCE"; fi
gcc $F -c server/hello.c -o build/hello.o; kolibri hello build/hello.o
gcc $F -c server/sound.c -o build/sound.o; kolibri sound build/sound.o "$(gcc -m32 -print-libgcc-file-name)"
gcc $F -c server/starter.c -o build/starter.o; kolibri starter build/starter.o
gcc -Os -static -nostdlib -ffreestanding -fno-stack-protector -fno-asynchronous-unwind-tables -fcf-protection=none -Wl,-z,noseparate-code,--build-id=none -s server/linux.c -o server/hello-linux
python3 -c "import base64;t=open('web/template.html').read();open('web/index.html','w').write(t.replace('APP_WASM',base64.b64encode(open('app/app.wasm','rb').read()).decode()))"
# The copy that KolibriOS keeps in memory. kpack comes with the KolibriOS source, programs/other/kpack/kerpack_linux
command -v kpack >/dev/null && kpack bin/maddis.small bin/maddis.packed || echo "no kpack, so bin/maddis.packed is still the old one"
python3 pack.py                                                     # what "update" in maddis-os downloads
ls -l bin app/app.wasm
