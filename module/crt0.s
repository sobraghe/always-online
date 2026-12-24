.section .crt0,"ax",%progbits
.global _start
_start:
    b 1f
    .word __mod0 - _start
    .org _start+0x80
1:
    cbz x0, 2f
    mov w0, #0xF801            // eccezione: lasciala gestire al sistema
    svc #0x28
2:
    adrp x0, __bss_start__
    add  x0, x0, :lo12:__bss_start__
    adrp x1, __bss_end__
    add  x1, x1, :lo12:__bss_end__
3:  cmp  x0, x1
    b.hs 4f
    str  xzr, [x0], #8
    b    3b
4:  bl   principale
    svc  #0x7                  // ExitProcess
.balign 4
.global __mod0
__mod0:
    .ascii "MOD0"
    .word _DYNAMIC - __mod0
    .word __bss_start__ - __mod0
    .word __bss_end__ - __mod0
    .word 0
    .word 0
    .word 0
