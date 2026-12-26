.section .head,"ax"
.ascii "MENUET01"
.long 1, go, __file_end, __mem_end, __mem_end, params, 0
go: call main_
.section .bss
.global params
params: .skip 256
.section .note.GNU-stack,"",%progbits
