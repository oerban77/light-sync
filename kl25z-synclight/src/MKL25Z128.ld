/* Linker script MKL25Z128VLK4 - Flash 128 KB, RAM 16 KB.
 * Flash 0x00000000-0x0001FFFF, RAM 0x1FFFF000-0x20002FFF.
 * Flash Configuration Field ditempatkan di 0x400 (lihat startup).
 * Hanya untuk build GCC/Makefile. Untuk MCUXpresso IDE, pakai linker
 * script bawaan wizard IDE.
 */
MEMORY
{
  FLASH (rx) : ORIGIN = 0x00000000, LENGTH = 128K
  RAM (rwx)  : ORIGIN = 0x1FFFF000, LENGTH = 16K
}

_estack = ORIGIN(RAM) + LENGTH(RAM);

SECTIONS
{
  .isr_vector :
  {
    . = ALIGN(4);
    KEEP(*(.isr_vector))
    . = ALIGN(4);
  } > FLASH

  /* Flash Configuration Field harus tepat di 0x400. */
  .flash_config 0x400 :
  {
    . = ALIGN(4);
    KEEP(*(.flash_config))
    . = ALIGN(4);
  } > FLASH

  .text :
  {
    . = ALIGN(4);
    *(.text)
    *(.text.*)
    *(.rodata)
    *(.rodata.*)
    . = ALIGN(4);
    _etext = .;
  } > FLASH

  _sidata = LOADADDR(.data);

  .data :
  {
    . = ALIGN(4);
    _sdata = .;
    *(.data)
    *(.data.*)
    . = ALIGN(4);
    _edata = .;
  } > RAM AT > FLASH

  .bss :
  {
    . = ALIGN(4);
    _sbss = .;
    *(.bss)
    *(.bss.*)
    *(COMMON)
    . = ALIGN(4);
    _ebss = .;
  } > RAM

  /DISCARD/ :
  {
    *(.ARM.attributes)
    *(.comment)
  }
}
