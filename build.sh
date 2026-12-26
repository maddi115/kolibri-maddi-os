#!/bin/bash
# Builds everything from source. Needs: node, wabt, gcc-multilib (sudo apt install nodejs npm wabt gcc-multilib)
set -e; cd "$(dirname "$0")"; mkdir -p bin build
${ASC:-npx -y -p assemblyscript asc} app/app.ts -O3 --noAssert --runtime stub --use abort= --initialMemory 16 -o app/app.wasm
wasm2c app/app.wasm -n app -o build/app.c
F="-m32 -march=i586 -std=gnu99 -Os -ffreestanding -fno-pic -fno-stack-protector -fno-asynchronous-unwind-tables -fcf-protection=none -ffunction-sections -DNDEBUG -DWASM_RT_USE_STACK_DEPTH_COUNT=0 -w -Ibuild"
kolibri(){ out=$1; shift; ld -m elf_i386 --gc-sections -T connector/link.ld build/head.o "$@" -o build/$out.elf 2>/dev/null; objcopy -O binary -j .text build/$out.elf bin/$out; }
gcc -m32 -c connector/head.s -o build/head.o
gcc $F -c build/app.c -o build/app.o; gcc $F -c connector/host.c -o build/host.o; kolibri maddis build/app.o build/host.o
gcc $F -c server/hello.c -o build/hello.o; kolibri hello build/hello.o
gcc -Os -static -nostdlib -ffreestanding -fno-stack-protector -fno-asynchronous-unwind-tables -fcf-protection=none -Wl,-z,noseparate-code,--build-id=none -s server/linux.c -o server/hello-linux
python3 -c "import base64;t=open('web/template.html').read();open('web/index.html','w').write(t.replace('APP_WASM',base64.b64encode(open('app/app.wasm','rb').read()).decode()))"
ls -l bin app/app.wasm
