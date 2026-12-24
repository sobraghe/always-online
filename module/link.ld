OUTPUT_ARCH(aarch64)
ENTRY(_start)
PHDRS { code PT_LOAD FLAGS(5); rodata PT_LOAD FLAGS(4); data PT_LOAD FLAGS(6); dyn PT_DYNAMIC FLAGS(6); }
SECTIONS {
  . = 0;
  .text : { KEEP(*(.crt0)) *(.text .text.*) . = ALIGN(8); } :code
  . = ALIGN(0x1000);
  .rodata : { *(.rodata .rodata.*) . = ALIGN(8); } :rodata
  .rela.dyn : { *(.rela.*) } :rodata
  .hash : { *(.hash) } :rodata
  .gnu.hash : { *(.gnu.hash) } :rodata
  .dynsym : { *(.dynsym) } :rodata
  .dynstr : { *(.dynstr) } :rodata
  . = ALIGN(0x1000);
  .dynamic : { *(.dynamic) } :data :dyn
  .got : { *(.got) *(.got.plt) } :data
  .data : { *(.data .data.*) . = ALIGN(8); } :data
  .bss : { . = ALIGN(8); __bss_start__ = .; *(.bss .bss.* COMMON) . = ALIGN(8); __bss_end__ = .; } :data
  /DISCARD/ : { *(.comment .note* .eh_frame* .ARM.*) }
}
