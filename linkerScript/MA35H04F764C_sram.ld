MEMORY
{
  UNPLACED_SECTIONS (wx) : ORIGIN = 0x100000000, LENGTH = 0
  FLASH1 (rx) : ORIGIN = 0x00000000, LENGTH = 0x00100000
  RAM1 (wx) : ORIGIN = 0x28000000, LENGTH = 0x00040000
}

SECTIONS
{
  __FLASH1_segment_start__ = 0x00000000;
  __FLASH1_segment_end__ = 0x00100000;
  __FLASH1_segment_size__ = 0x00100000;
  __RAM1_segment_start__ = 0x28000000;
  __RAM1_segment_end__ = 0x28040000;
  __RAM1_segment_size__ = 0x00040000;

  __HEAPSIZE__ = 64 * 1024;
  __SEGGER_RTL_vfprintf = __SEGGER_RTL_vfprintf_int_nwp;
  __SEGGER_RTL_vfscanf = __SEGGER_RTL_vfscanf_int;
  /* Core 0 exception-level stack sizes (EL3 expanded to 8 KB for deeper interrupt/driver call stacks) */
  __CORE0_EL3_STACKSIZE__ = 8 * 1024;
  __CORE0_EL1_STACKSIZE__ = 4 * 1024;
  __CORE0_EL0_STACKSIZE__ = 4 * 1024;

  /* Core 1 exception-level stack sizes (EL3 expanded to 8 KB to match Core 0) */
  __CORE1_EL3_STACKSIZE__ = 8 * 1024;
  __CORE1_EL1_STACKSIZE__ = 4 * 1024;
  __CORE1_EL0_STACKSIZE__ = 4 * 1024;


  __vectors_load_start__ = __RAM1_segment_start__;
  .vectors __RAM1_segment_start__ : AT(__RAM1_segment_start__)
  {
    __vectors_start__ = .;
    *(.vectors .vectors.*)
  }
  __vectors_end__ = __vectors_start__ + SIZEOF(.vectors);
  __vectors_size__ = SIZEOF(.vectors);
  __vectors_load_end__ = __vectors_end__;

  . = ASSERT(__vectors_start__ == __vectors_end__ || (__vectors_end__ - __RAM1_segment_start__) <= __RAM1_segment_size__ , "error: .vectors is too large to fit in RAM1 memory segment");

  __fast_load_start__ = ALIGN(__vectors_end__ , 4);
  .fast ALIGN(__vectors_end__ , 4) : AT(ALIGN(__vectors_end__ , 4))
  {
    __fast_start__ = .;
    *(.fast .fast.*)
  }
  __fast_end__ = __fast_start__ + SIZEOF(.fast);
  __fast_size__ = SIZEOF(.fast);
  __fast_load_end__ = __fast_end__;

  . = ASSERT(__fast_start__ == __fast_end__ || (__fast_end__ - __RAM1_segment_start__) <= __RAM1_segment_size__ , "error: .fast is too large to fit in RAM1 memory segment");

  __init_load_start__ = ALIGN(__fast_end__ , 4);
  .init ALIGN(__fast_end__ , 4) : AT(ALIGN(__fast_end__ , 4))
  {
    __init_start__ = .;
    *(.init .init.*)
  }
  __init_end__ = __init_start__ + SIZEOF(.init);
  __init_size__ = SIZEOF(.init);
  __init_load_end__ = __init_end__;

  . = ASSERT(__init_start__ == __init_end__ || (__init_end__ - __RAM1_segment_start__) <= __RAM1_segment_size__ , "error: .init is too large to fit in RAM1 memory segment");

  __init_rodata_load_start__ = ALIGN(__init_end__ , 4);
  .init_rodata ALIGN(__init_end__ , 4) : AT(ALIGN(__init_end__ , 4))
  {
    __init_rodata_start__ = .;
    *(.init_rodata .init_rodata.*)
  }
  __init_rodata_end__ = __init_rodata_start__ + SIZEOF(.init_rodata);
  __init_rodata_size__ = SIZEOF(.init_rodata);
  __init_rodata_load_end__ = __init_rodata_end__;

  . = ASSERT(__init_rodata_start__ == __init_rodata_end__ || (__init_rodata_end__ - __RAM1_segment_start__) <= __RAM1_segment_size__ , "error: .init_rodata is too large to fit in RAM1 memory segment");

  __text_load_start__ = ALIGN(__init_rodata_end__ , 4);
  .text ALIGN(__init_rodata_end__ , 4) : AT(ALIGN(__init_rodata_end__ , 4))
  {
    __text_start__ = .;
    *(.text .text.* .gnu.linkonce.t.* .glue_7t .glue_7 .gcc_except_table .ARM.extab* .gnu.linkonce.armextab.*)
  }
  __text_end__ = __text_start__ + SIZEOF(.text);
  __text_size__ = SIZEOF(.text);
  __text_load_end__ = __text_end__;

  . = ASSERT(__text_start__ == __text_end__ || (__text_end__ - __RAM1_segment_start__) <= __RAM1_segment_size__ , "error: .text is too large to fit in RAM1 memory segment");

  __dtors_load_start__ = ALIGN(__text_end__ , 8);
  .dtors ALIGN(__text_end__ , 8) : AT(ALIGN(__text_end__ , 8))
  {
    __dtors_start__ = .;
    KEEP (*(SORT(.dtors.*))) KEEP (*(.dtors)) KEEP (*(.fini_array)) KEEP (*(SORT(.fini_array.*)))
  }
  __dtors_end__ = __dtors_start__ + SIZEOF(.dtors);
  __dtors_size__ = SIZEOF(.dtors);
  __dtors_load_end__ = __dtors_end__;

  . = ASSERT(__dtors_start__ == __dtors_end__ || (__dtors_end__ - __RAM1_segment_start__) <= __RAM1_segment_size__ , "error: .dtors is too large to fit in RAM1 memory segment");

  __ctors_load_start__ = ALIGN(__dtors_end__ , 8);
  .ctors ALIGN(__dtors_end__ , 8) : AT(ALIGN(__dtors_end__ , 8))
  {
    __ctors_start__ = .;
    KEEP (*(SORT(.ctors.*))) KEEP (*(.ctors)) KEEP (*(.init_array)) KEEP (*(SORT(.init_array.*)))
  }
  __ctors_end__ = __ctors_start__ + SIZEOF(.ctors);
  __ctors_size__ = SIZEOF(.ctors);
  __ctors_load_end__ = __ctors_end__;

  . = ASSERT(__ctors_start__ == __ctors_end__ || (__ctors_end__ - __RAM1_segment_start__) <= __RAM1_segment_size__ , "error: .ctors is too large to fit in RAM1 memory segment");

  __data_load_start__ = ALIGN(__ctors_end__ , 4);
  .data ALIGN(__ctors_end__ , 4) : AT(ALIGN(__ctors_end__ , 4))
  {
    __data_start__ = .;
    *(.data .data.* .gnu.linkonce.d.*)
  }
  __data_end__ = __data_start__ + SIZEOF(.data);
  __data_size__ = SIZEOF(.data);
  __data_load_end__ = __data_end__;

  . = ASSERT(__data_start__ == __data_end__ || (__data_end__ - __RAM1_segment_start__) <= __RAM1_segment_size__ , "error: .data is too large to fit in RAM1 memory segment");

  __rodata_load_start__ = ALIGN(__data_end__ , 4);
  .rodata ALIGN(__data_end__ , 4) : AT(ALIGN(__data_end__ , 4))
  {
    __rodata_start__ = .;
    *(.rodata .rodata.* .gnu.linkonce.r.* .data.rel.ro .data.rel.ro.*)
  }
  __rodata_end__ = __rodata_start__ + SIZEOF(.rodata);
  __rodata_size__ = SIZEOF(.rodata);
  __rodata_load_end__ = __rodata_end__;

  . = ASSERT(__rodata_start__ == __rodata_end__ || (__rodata_end__ - __RAM1_segment_start__) <= __RAM1_segment_size__ , "error: .rodata is too large to fit in RAM1 memory segment");

  __eh_frame_hdr_load_start__ = ALIGN(__rodata_end__ , 8);
  .eh_frame_hdr ALIGN(__rodata_end__ , 8) : AT(ALIGN(__rodata_end__ , 8))
  {
    __eh_frame_hdr_start__ = .;
    KEEP(*(.eh_frame_hdr .eh_frame_hdr.*))
  }
  __eh_frame_hdr_end__ = __eh_frame_hdr_start__ + SIZEOF(.eh_frame_hdr);
  __eh_frame_hdr_size__ = SIZEOF(.eh_frame_hdr);
  __eh_frame_hdr_load_end__ = __eh_frame_hdr_end__;

  . = ASSERT(__eh_frame_hdr_start__ == __eh_frame_hdr_end__ || (__eh_frame_hdr_end__ - __RAM1_segment_start__) <= __RAM1_segment_size__ , "error: .eh_frame_hdr is too large to fit in RAM1 memory segment");

  __eh_frame_load_start__ = ALIGN(__eh_frame_hdr_end__ , 8);
  .eh_frame ALIGN(__eh_frame_hdr_end__ , 8) : AT(ALIGN(__eh_frame_hdr_end__ , 8))
  {
    __eh_frame_start__ = .;
    KEEP(*(.eh_frame .eh_frame.*))
  }
  __eh_frame_end__ = __eh_frame_start__ + SIZEOF(.eh_frame);
  __eh_frame_size__ = SIZEOF(.eh_frame);
  __eh_frame_load_end__ = __eh_frame_end__;

  . = ASSERT(__eh_frame_start__ == __eh_frame_end__ || (__eh_frame_end__ - __RAM1_segment_start__) <= __RAM1_segment_size__ , "error: .eh_frame is too large to fit in RAM1 memory segment");

  __gcc_except_table_load_start__ = ALIGN(__eh_frame_end__ , 8);
  .gcc_except_table ALIGN(__eh_frame_end__ , 8) : AT(ALIGN(__eh_frame_end__ , 8))
  {
    __gcc_except_table_start__ = .;
    KEEP(*(.gcc_except_table .gcc_except_table.*))
  }
  __gcc_except_table_end__ = __gcc_except_table_start__ + SIZEOF(.gcc_except_table);
  __gcc_except_table_size__ = SIZEOF(.gcc_except_table);
  __gcc_except_table_load_end__ = __gcc_except_table_end__;

  . = ASSERT(__gcc_except_table_start__ == __gcc_except_table_end__ || (__gcc_except_table_end__ - __RAM1_segment_start__) <= __RAM1_segment_size__ , "error: .gcc_except_table is too large to fit in RAM1 memory segment");

  __bss_load_start__ = ALIGN(__gcc_except_table_end__ , 4);
  .bss ALIGN(__gcc_except_table_end__ , 4) (NOLOAD) : AT(ALIGN(__gcc_except_table_end__ , 4))
  {
    __bss_start__ = .;
    *(.bss .bss.* .gnu.linkonce.b.*) *(COMMON)
  }
  __bss_end__ = __bss_start__ + SIZEOF(.bss);
  __bss_size__ = SIZEOF(.bss);
  __bss_load_end__ = __bss_end__;

  . = ASSERT(__bss_start__ == __bss_end__ || (__bss_end__ - __RAM1_segment_start__) <= __RAM1_segment_size__ , "error: .bss is too large to fit in RAM1 memory segment");

  __non_init_load_start__ = ALIGN(__bss_end__ , 4);
  .non_init ALIGN(__bss_end__ , 4) (NOLOAD) : AT(ALIGN(__bss_end__ , 4))
  {
    __non_init_start__ = .;
    *(.non_init .non_init.*)
  }
  __non_init_end__ = __non_init_start__ + SIZEOF(.non_init);
  __non_init_size__ = SIZEOF(.non_init);
  __non_init_load_end__ = __non_init_end__;

  . = ASSERT(__non_init_start__ == __non_init_end__ || (__non_init_end__ - __RAM1_segment_start__) <= __RAM1_segment_size__ , "error: .non_init is too large to fit in RAM1 memory segment");

  __heap_load_start__ = ALIGN(__non_init_end__ , 8);
  .heap ALIGN(__non_init_end__ , 8) (NOLOAD) : AT(ALIGN(__non_init_end__ , 8))
  {
    __heap_start__ = .;
    *(.heap .heap.*)
    . = ALIGN(MAX(__heap_start__ + __HEAPSIZE__ , .), 8);
  }
  __heap_end__ = __heap_start__ + SIZEOF(.heap);
  __heap_size__ = SIZEOF(.heap);
  __heap_load_end__ = __heap_end__;

  . = ASSERT(__heap_start__ == __heap_end__ || (__heap_end__ - __RAM1_segment_start__) <= __RAM1_segment_size__ , "error: .heap is too large to fit in RAM1 memory segment");

  . = ASSERT(__HEAPSIZE__  == ALIGN(__HEAPSIZE__, 8), "error: .heap section size does not match alignment");

  . = ASSERT(__heap_size__ <= __HEAPSIZE__ , "error: .heap section is larger than specified size");

  __stack_core0_el3_load_start__ = ALIGN(__heap_end__ , 16);
  .stack_core0_el3 ALIGN(__heap_end__ , 16) (NOLOAD) : AT(ALIGN(__heap_end__ , 16))
  {
    __stack_core0_el3_start__ = .;
    *(.stack_core0_el3 .stack_core0_el3.*)
    . = ALIGN(MAX(__stack_core0_el3_start__ + __CORE0_EL3_STACKSIZE__ , .), 16);
  }
  __stack_core0_el3_end__ = __stack_core0_el3_start__ + SIZEOF(.stack_core0_el3);
  __stack_end__ = __stack_core0_el3_end__;
  __stack_core0_el3_size__ = SIZEOF(.stack_core0_el3);
  __stack_core0_el3_load_end__ = __stack_core0_el3_end__;

  . = ASSERT(__stack_core0_el3_start__ == __stack_core0_el3_end__ || (__stack_core0_el3_end__ - __RAM1_segment_start__) <= __RAM1_segment_size__ , "error: .stack is too large to fit in RAM1 memory segment");

  . = ASSERT(__CORE0_EL3_STACKSIZE__  == ALIGN(__CORE0_EL3_STACKSIZE__, 16), "error: .stack_core0_el3 section size does not match alignment");

  . = ASSERT(__stack_core0_el3_size__ <= __CORE0_EL3_STACKSIZE__ , "error: .stack_core0_el3 section is larger than specified size");

  __stack_core0_el1_load_start__ = ALIGN(__stack_core0_el3_end__ , 16);
  .stack_core0_el1 ALIGN(__stack_core0_el3_end__ , 16) (NOLOAD) : AT(ALIGN(__stack_core0_el3_end__ , 16))
  {
    __stack_core0_el1_start__ = .;
    *(.stack_core0_el1 .stack_core0_el1.*)
	. = ALIGN(MAX(__stack_core0_el1_start__ + __CORE0_EL1_STACKSIZE__ , .), 16);
  }
  __stack_core0_el1_end__ = __stack_core0_el1_start__ + SIZEOF(.stack_core0_el1);
  __stack_core0_el1_size__ = SIZEOF(.stack_core0_el1);
  __stack_core0_el1_load_end__ = __stack_core0_el1_end__;

  . = ASSERT(__stack_core0_el1_start__ == __stack_core0_el1_end__ || (__stack_core0_el1_end__ - __RAM1_segment_start__) <= __RAM1_segment_size__ , "error: .stack_core0_el1 is too large to fit in RAM1 memory segment");

  . = ASSERT(__CORE0_EL1_STACKSIZE__ == ALIGN(__CORE0_EL1_STACKSIZE__, 16), "error: .stack_core0_el1 section size does not match alignment");

  . = ASSERT(__stack_core0_el1_size__ <= __CORE0_EL1_STACKSIZE__ , "error: .stack_core0_el1 section is larger than specified size");

  __stack_core0_el0_load_start__ = ALIGN(__stack_core0_el1_end__ , 16);
  .stack_core0_el0 ALIGN(__stack_core0_el1_end__ , 16) (NOLOAD) : AT(ALIGN(__stack_core0_el1_end__ , 16))
  {
    __stack_core0_el0_start__ = .;
    *(.stack_core0_el0 .stack_core0_el0.*)
	. = ALIGN(MAX(__stack_core0_el0_start__ + __CORE0_EL0_STACKSIZE__ , .), 16);
  }
  __stack_core0_el0_end__ = __stack_core0_el0_start__ + SIZEOF(.stack_core0_el0);
  __stack_core0_el0_size__ = SIZEOF(.stack_core0_el0);
  __stack_core0_el0_load_end__ = __stack_core0_el0_end__;

  . = ASSERT(__stack_core0_el0_start__ == __stack_core0_el0_end__ || (__stack_core0_el0_end__ - __RAM1_segment_start__) <= __RAM1_segment_size__ , "error: .stack_core0_el0 is too large to fit in RAM1 memory segment");

  . = ASSERT(__CORE0_EL0_STACKSIZE__ == ALIGN(__CORE0_EL0_STACKSIZE__, 16), "error: .stack_core0_el0 section size does not match alignment");

  . = ASSERT(__stack_core0_el0_size__ <= __CORE0_EL0_STACKSIZE__ , "error: .stack_core0_el0 section is larger than specified size");

  __stack_core1_el3_load_start__ = ALIGN(__stack_core0_el0_load_end__ , 16);
  .stack_core1_el3 ALIGN(__stack_core0_el0_load_end__ , 16) (NOLOAD) : AT(ALIGN(__stack_core0_el0_load_end__ , 16))
  {
    __stack_core1_el3_start__ = .;
    *(.stack_core1_el3 .stack_core1_el3.*)
    . = ALIGN(MAX(__stack_core1_el3_start__ + __CORE1_EL3_STACKSIZE__ , .), 16);
  }
  __stack_core1_el3_end__ = __stack_core1_el3_start__ + SIZEOF(.stack_core1_el3);
  __stack_core1_el3_size__ = SIZEOF(.stack_core1_el3);
  __stack_core1_el3_load_end__ = __stack_core1_el3_end__;

  . = ASSERT(__stack_core1_el3_start__ == __stack_core1_el3_end__ || (__stack_core1_el3_end__ - __RAM1_segment_start__) <= __RAM1_segment_size__ , "error: .stack is too large to fit in RAM1 memory segment");

  . = ASSERT(__CORE1_EL3_STACKSIZE__  == ALIGN(__CORE1_EL3_STACKSIZE__, 16), "error: .stack_core1_el3 section size does not match alignment");

  . = ASSERT(__stack_core1_el3_size__ <= __CORE1_EL3_STACKSIZE__ , "error: .stack_core1_el3 section is larger than specified size");

  __stack_core1_el1_load_start__ = ALIGN(__stack_core1_el3_end__ , 16);
  .stack_core1_el1 ALIGN(__stack_core1_el3_end__ , 16) (NOLOAD) : AT(ALIGN(__stack_core1_el3_end__ , 16))
  {
    __stack_core1_el1_start__ = .;
    *(.stack_core1_el1 .stack_core1_el1.*)
	. = ALIGN(MAX(__stack_core1_el1_start__ + __CORE1_EL1_STACKSIZE__ , .), 16);
  }
  __stack_core1_el1_end__ = __stack_core1_el1_start__ + SIZEOF(.stack_core1_el1);
  __stack_core1_el1_size__ = SIZEOF(.stack_core1_el1);
  __stack_core1_el1_load_end__ = __stack_core1_el1_end__;

  . = ASSERT(__stack_core1_el1_start__ == __stack_core1_el1_end__ || (__stack_core1_el1_end__ - __RAM1_segment_start__) <= __RAM1_segment_size__ , "error: .stack_core1_el1 is too large to fit in RAM1 memory segment");

  . = ASSERT(__CORE1_EL1_STACKSIZE__ == ALIGN(__CORE1_EL1_STACKSIZE__, 16), "error: .stack_core1_el1 section size does not match alignment");

  . = ASSERT(__stack_core1_el1_size__ <= __CORE1_EL1_STACKSIZE__ , "error: .stack_core1_el1 section is larger than specified size");

  __stack_core1_el0_load_start__ = ALIGN(__stack_core1_el1_end__ , 16);
  .stack_core1_el0 ALIGN(__stack_core1_el1_end__ , 16) (NOLOAD) : AT(ALIGN(__stack_core1_el1_end__ , 16))
  {
    __stack_core1_el0_start__ = .;
    *(.stack_core1_el0 .stack_core1_el0.*)
	. = ALIGN(MAX(__stack_core1_el0_start__ + __CORE1_EL0_STACKSIZE__ , .), 16);
  }
  __stack_core1_el0_end__ = __stack_core1_el0_start__ + SIZEOF(.stack_core1_el0);
  __stack_core1_el0_size__ = SIZEOF(.stack_core1_el0);
  __stack_core1_el0_load_end__ = __stack_core1_el0_end__;

  . = ASSERT(__stack_core1_el0_start__ == __stack_core1_el0_end__ || (__stack_core1_el0_end__ - __RAM1_segment_start__) <= __RAM1_segment_size__ , "error: .stack_core1_el0 is too large to fit in RAM1 memory segment");

  . = ASSERT(__CORE1_EL0_STACKSIZE__ == ALIGN(__CORE1_EL0_STACKSIZE__, 16), "error: .stack_core1_el0 section size does not match alignment");

  . = ASSERT(__stack_core1_el0_size__ <= __CORE1_EL0_STACKSIZE__ , "error: .stack_core1_el0 section is larger than specified size");

  __tbss_load_start__ = ALIGN(__stack_core1_el0_end__ , 4);
  .tbss ALIGN(__stack_core1_el0_end__ , 4) (NOLOAD) : AT(ALIGN(__stack_core1_el0_end__ , 4))
  {
    __tbss_start__ = .;
    *(.tbss .tbss.*)
  }
  __tbss_end__ = __tbss_start__ + SIZEOF(.tbss);
  __tbss_size__ = SIZEOF(.tbss);
  __tbss_load_end__ = __tbss_end__;

  . = ASSERT(__tbss_start__ == __tbss_end__ || (__tbss_end__ - __RAM1_segment_start__) <= __RAM1_segment_size__ , "error: .tbss is too large to fit in RAM1 memory segment");

  __tdata_load_start__ = ALIGN(__tbss_end__ , 4);
  .tdata ALIGN(__tbss_end__ , 4) : AT(ALIGN(__tbss_end__ , 4))
  {
    __tdata_start__ = .;
    *(.tdata .tdata.*)
  }
  __tdata_end__ = __tdata_start__ + SIZEOF(.tdata);
  __tdata_size__ = SIZEOF(.tdata);
  __tdata_load_end__ = __tdata_end__;

  . = ASSERT(__tdata_start__ == __tdata_end__ || (__tdata_end__ - __RAM1_segment_start__) <= __RAM1_segment_size__ , "error: .tdata is too large to fit in RAM1 memory segment");

  __mmu_load_start__ = ALIGN(__tdata_end__ , 16384);
  .mmu ALIGN(__tdata_end__ , 16384) (NOLOAD) : AT(ALIGN(__tdata_end__ , 16384))
  {
    __mmu_start__ = .;
    *(.mmu .mmu.*)
  }
  __mmu_end__ = __mmu_start__ + SIZEOF(.mmu);
  __mmu_size__ = SIZEOF(.mmu);
  __mmu_load_end__ = __mmu_end__;

  __RAM1_segment_used_end__ = ALIGN(__tdata_end__ , 16384) + SIZEOF(.mmu);
  __RAM1_segment_used_size__ = __RAM1_segment_used_end__ - __RAM1_segment_start__;

  . = ASSERT(__mmu_start__ == __mmu_end__ || (__mmu_end__ - __RAM1_segment_start__) <= __RAM1_segment_size__ , "error: .mmu is too large to fit in RAM1 memory segment");

}

