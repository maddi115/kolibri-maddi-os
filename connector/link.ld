OUTPUT_FORMAT(elf32-i386) ENTRY(go)
SECTIONS { . = 0; .text : { KEEP(*(.head)) *(.text*) *(.rodata*) *(.data*) } . = ALIGN(4); __file_end = .;
 .bss : { *(.bss*) *(COMMON) } . = ALIGN(16); . += DEFINED(BIGSTACK) ? 262144 : 16384; __mem_end = .; /DISCARD/ : { *(.note*) *(.comment*) *(.eh_frame*) } }
