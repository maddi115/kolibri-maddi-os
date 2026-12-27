; MONSOUND: lets the "sound" program reach the sound part of a graphics card, so sound can come out of the monitor.
; It does very little itself: it finds the card, keeps a piece of memory the card can read, and passes numbers along.
; The graphics card part only accepts the few settings that have to do with monitor sound. GPL, like KolibriOS.
format PE DLL native
entry START

        VERSION         = 1
        PAGES           = 130                   ; 128 pages of sound, one with the list of them, one for commands
        GPU_SPACE       = 0x700000

section '.flat' readable writable executable
include 'proc32.inc'
include 'struct.inc'
include 'macros.inc'

proc START c, reason:dword, cmdline:dword
        push    ebx esi edi
        cmp     [reason], 1
        jne     .fail
        invoke  RegService, my_name, service_proc
        pop     edi esi ebx
        ret
  .fail:
        pop     edi esi ebx
        xor     eax, eax
        ret
endp

; what the program asks for: 0 version, 1 open, 2 and 3 read and write the sound part, 4 and 5 the graphics part,
; 6 copy sound into our memory, 7 read our memory
proc service_proc stdcall, ioctl:dword
        push    ebx esi edi
        mov     edx, [ioctl]
        mov     eax, [edx+IOCTL.io_code]
        mov     esi, [edx+IOCTL.input]
        mov     edi, [edx+IOCTL.output]
        cmp     eax, 0
        je      .version
        cmp     eax, 1
        je      .open
        cmp     [hda], 0                        ; everything else only after open
        je      .fail
        cmp     eax, 2
        je      .peek
        cmp     eax, 3
        je      .poke
        cmp     eax, 4
        je      .gpeek
        cmp     eax, 5
        je      .gpoke
        cmp     eax, 6
        je      .copy
        cmp     eax, 7
        je      .look
  .fail:
        or      eax, -1
        jmp     .done
  .version:
        cmp     [edx+IOCTL.out_size], 4
        jne     .fail
        mov     dword [edi], VERSION
  .ok:
        xor     eax, eax
  .done:
        pop     edi esi ebx
        ret

  .open:
        cmp     [edx+IOCTL.out_size], 16+PAGES*4
        jne     .fail
        cmp     [hda], 0
        jne     @f
        push    edi
        call    find
        pop     edi
        test    eax, eax
        jz      .fail
     @@:
        mov     esi, info
        mov     ecx, 4+PAGES
        cld
        rep movsd
        jmp     .ok

  .peek:                                        ; in: where, size
        mov     eax, [esi]
        cmp     eax, 0x3FFC
        ja      .fail
        add     eax, [hda]
        cmp     dword [esi+4], 1
        je      .peek1
        cmp     dword [esi+4], 2
        je      .peek2
        mov     eax, [eax]
        jmp     .answer
  .peek1:
        movzx   eax, byte [eax]
        jmp     .answer
  .peek2:
        movzx   eax, word [eax]
  .answer:
        mov     [edi], eax
        jmp     .ok

  .poke:                                        ; in: where, size, value
        mov     eax, [esi]
        cmp     eax, 0x3FFC
        ja      .fail
        add     eax, [hda]
        mov     ecx, [esi+8]
        cmp     dword [esi+4], 1
        je      .poke1
        cmp     dword [esi+4], 2
        je      .poke2
        mov     [eax], ecx
        jmp     .ok
  .poke1:
        mov     [eax], cl
        jmp     .ok
  .poke2:
        mov     [eax], cx
        jmp     .ok

  .gpeek:
        cmp     [gpu], 0
        je      .fail
        mov     eax, [esi]
        test    eax, 3
        jnz     .fail
        cmp     eax, GPU_SPACE-4
        ja      .fail
        add     eax, [gpu]
        mov     eax, [eax]
        jmp     .answer

  .gpoke:                                       ; in: where, value
        cmp     [gpu], 0
        je      .fail
        mov     eax, [esi]
        test    eax, 3
        jnz     .fail
        cmp     eax, 0x6F0000                   ; what travels next to the picture: "this is HDMI", clocks
        jb      @f
        cmp     eax, 0x6F1000
        jb      .gok
     @@:
        cmp     eax, 0x10EC00                   ; what the sound part gets to know about the monitor
        jb      @f
        cmp     eax, 0x10ED80
        jb      .gok
     @@:
        cmp     eax, 0x616000                   ; per screen: which screen the sound goes with, and HDMI on
        jb      .fail
        cmp     eax, 0x618000
        jae     .fail
        mov     ecx, eax
        and     ecx, 0x7FF
        cmp     ecx, 0x528
        je      .gok
        cmp     ecx, 0x5C0
        jne     .fail
  .gok:
        add     eax, [gpu]
        mov     ecx, [esi+4]
        mov     [eax], ecx
        jmp     .ok

  .copy:                                        ; in: from, size, where
        mov     ecx, [esi+4]
        mov     edi, [esi+8]
        mov     esi, [esi]
        cmp     ecx, PAGES*4096
        ja      .fail
        cmp     edi, PAGES*4096
        ja      .fail
        lea     eax, [ecx+edi]
        cmp     eax, PAGES*4096
        ja      .fail
        test    esi, esi                        ; only from the program's own memory
        js      .fail
        lea     eax, [esi+ecx]
        test    eax, eax
        js      .fail
        add     edi, [buffer]
        cld
        rep movsb
        jmp     .ok
  .look:
        mov     eax, [esi]
        cmp     eax, PAGES*4096-4
        ja      .fail
        add     eax, [buffer]
        mov     eax, [eax]
        jmp     .answer
endp

proc find                                       ; 1 = found it, and everything is ready
locals
        last    dd ?
        bus     dd ?
        devfn   dd ?
        test_   dd ?
endl
        mov     [test_], 0
  .again:
        mov     [bus], 0
        mov     eax, 1
        invoke  PciApi
        cmp     eax, -1
        je      .no
        and     eax, 0xFF
        mov     [last], eax
  .bus:
        mov     [devfn], 0
  .dev:
        invoke  PciRead32, [bus], [devfn], 0
        cmp     [test_], 1
        je      .testing
        cmp     ax, 0x10DE                      ; NVIDIA
        jne     .next
        mov     [info], eax
        invoke  PciRead32, [bus], [devfn], 8
        shr     eax, 16
        cmp     eax, 0x0403                     ; sound
        jne     .next
        mov     ecx, [devfn]
        and     ecx, 0xF8
        invoke  PciRead32, [bus], ecx, 0        ; and it sits on a graphics card
        cmp     ax, 0x10DE
        jne     .next
        mov     [info+4], eax
        mov     ecx, [devfn]
        and     ecx, 0xF8
        invoke  PciRead32, [bus], ecx, 8
        shr     eax, 24
        cmp     eax, 3
        jne     .next
        jmp     .found
  .testing:
        cmp     eax, 0x26688086                 ; the pretend sound card in a test PC (QEMU)
        jne     .next
        mov     [info], eax
        jmp     .found
  .next:
        inc     [devfn]
        cmp     [devfn], 256
        jb      .dev
        inc     [bus]
        mov     eax, [bus]
        cmp     eax, [last]
        jbe     .bus
        cmp     [test_], 1
        je      .no
        mov     [test_], 1
        jmp     .again
  .no:
        xor     eax, eax
        ret

  .found:
        invoke  PciRead32, [bus], [devfn], 4
        and     eax, 0xFFFF
        or      eax, 0x406                      ; memory, may read memory itself, no interrupts
        invoke  PciWrite32, [bus], [devfn], 4, eax
        invoke  PciRead32, [bus], [devfn], 0x10
        test    eax, 1
        jnz     .no
        mov     edx, eax
        and     edx, 6
        cmp     edx, 4
        jne     @f
        push    eax
        invoke  PciRead32, [bus], [devfn], 0x14
        test    eax, eax
        pop     eax
        jnz     .no                             ; above 4 GB: KolibriOS can't reach it
     @@:
        and     eax, 0xFFFFFFF0
        jz      .no
        mov     [info+8], eax
        cmp     [test_], 1
        je      .memory
        invoke  PciRead8, [bus], [devfn], 0x4E  ; NVIDIA: look in the processor's cache too, not only in memory
        or      al, 0x0F
        movzx   eax, al
        invoke  PciWrite8, [bus], [devfn], 0x4E, eax
        invoke  PciRead8, [bus], [devfn], 0x4D
        or      al, 1
        movzx   eax, al
        invoke  PciWrite8, [bus], [devfn], 0x4D, eax
        invoke  PciRead8, [bus], [devfn], 0x4C
        or      al, 1
        movzx   eax, al
        invoke  PciWrite8, [bus], [devfn], 0x4C, eax
        mov     ecx, [devfn]
        and     ecx, 0xF8
        invoke  PciRead32, [bus], ecx, 0x10
        and     eax, 0xFFFFFFF0
        jz      .no
        mov     [info+12], eax
        cmp     [gpu], 0
        jne     .memory
        invoke  MapIoMem, eax, GPU_SPACE, 0x1B  ; ours only, and never from the cache
        test    eax, eax
        jz      .no
        mov     [gpu], eax
  .memory:
        cmp     [buffer], 0
        jne     .map
        invoke  KernelAlloc, PAGES*4096
        test    eax, eax
        jz      .no
        mov     [buffer], eax
        mov     edi, eax
        xor     eax, eax
        mov     ecx, PAGES*1024
        cld
        rep stosd
        xor     esi, esi
  .page:
        mov     eax, esi
        shl     eax, 12
        add     eax, [buffer]
        invoke  GetPgAddr, eax
        and     eax, 0xFFFFF000
        mov     [info+16+esi*4], eax
        inc     esi
        cmp     esi, PAGES
        jb      .page
  .map:
        invoke  MapIoMem, [info+8], 0x4000, 0x1B
        test    eax, eax
        jz      .no
        mov     [hda], eax
        mov     eax, 1
        ret
endp

my_name db 'MONSOUND',0
align 4
hda     dd 0
gpu     dd 0
buffer  dd 0
info    rd 4+PAGES                              ; ids of the sound and graphics part, their addresses, and our pages

data fixups
end data
include 'peimport.inc'
