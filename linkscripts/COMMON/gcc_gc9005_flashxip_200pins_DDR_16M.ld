/*
 * Copyright (c) 2019 Nuclei Limited. All rights reserved.
 *
 * SPDX-License-Identifier: Apache-2.0
 *
 * Licensed under the Apache License, Version 2.0 (the License); you may
 * not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 * www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an AS IS BASIS, WITHOUT
 * WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */
/******************************************************************************
 * @file     gcc_demosoc_flashxip.ld
 * @brief    GNU Linker Script for Nuclei N/NX based device in flashxip Download Mode
 * @version  V1.0.0
 * @date     17. Dec 2019
 ******************************************************************************/

/*********** Use Configuration Wizard in Context Menu *************************/

OUTPUT_ARCH( "riscv" )
/********************* Flash Configuration ************************************
 * <h> Flash Configuration
 * <o0> Flash Base Address <0x0-0xFFFFFFFF:8>
 * <o1> Flash Size (in Bytes) <0x0-0xFFFFFFFF:8>
 * </h>
 */
__TEXT_BASE = 0x20100000;
__TEXT_SIZE = 0x00280000;
/*--------------------- Embedded RAM Configuration ---------------------------
 * <h> RAM Configuration
 * <o0> RAM Base Address    <0x0-0xFFFFFFFF:8>
 * <o1> RAM Size (in Bytes) <0x0-0xFFFFFFFF:8>
 * </h>
*/
__RAM_BASE = 0x20380000;
__RAM_SIZE = 0x00280000;

__RAM_GCHEAP_BASE = 0x20600000;
__RAM_GCHEAP_SIZE = 0x00600000;

/********************* Stack / Heap Configuration ****************************
 * <h> Stack / Heap Configuration
 * <o0> Stack Size (in Bytes) <0x0-0xFFFFFFFF:8>
 * <o1> Heap Size (in Bytes) <0x0-0xFFFFFFFF:8>
 * </h>
 */
__STACK_SIZE = 0x0000B000;
__HEAP_SIZE  = 0x0000B000;

/**************************** end of configuration section ********************/

/* Define base address and length of flash and ram */
MEMORY
{
  /* 1M text */
  text (rxai!w) : ORIGIN = __TEXT_BASE, LENGTH = __TEXT_SIZE
  /* 14M RAM */
  ram (wxa!ri) : ORIGIN = __RAM_BASE, LENGTH = __RAM_SIZE
  /* 16M GCHEAP */
  ram_gcheap (wxa!ri) : ORIGIN = __RAM_GCHEAP_BASE, LENGTH = __RAM_GCHEAP_SIZE
}

REGION_ALIAS("REGION_TEXT",    text);
REGION_ALIAS("REGION_RODATA",  text);
REGION_ALIAS("REGION_DATA",    ram);
REGION_ALIAS("REGION_BSS",     ram);

/* Linker script to place sections and symbol values. Should be used together
 * with other linker script that defines memory regions FLASH,ILM and RAM.
 * It references following symbols, which must be defined in code:
 *   _Start : Entry of reset handler
 *
 * It defines following symbols, which code can use without definition:
 *   _ilm_lma
 *   _ilm
 *   __etext
 *   _etext
 *   etext
 *   _eilm
 *   __preinit_array_start
 *   __preinit_array_end
 *   __init_array_start
 *   __init_array_end
 *   __fini_array_start
 *   __fini_array_end
 *   _data_lma
 *   _edata
 *   edata
 *   __data_end__
 *   __bss_start
 *   __fbss
 *   _end
 *   end
 *   __heap_end
 *   __StackLimit
 *   __StackTop
 *   __STACK_SIZE
 */
/* Define entry label of program */
ENTRY(_start)
SECTIONS
{
  __STACK_SIZE = DEFINED(__STACK_SIZE) ? __STACK_SIZE : 2K;

  .ilalign         :
  {
    . = ALIGN(4);
    /* Create a section label as _ilm_lma which located at flash */
    PROVIDE( _ilm_lma = . );
  } >REGION_TEXT AT>REGION_TEXT

  .ialign         :
  {
    /* Create a section label as _ilm which located at flash */
    PROVIDE( _ilm = . );
  } >REGION_TEXT AT>REGION_TEXT
  
  

  /* Code section located at flash */
  .text           :
  {
    *(.vtable_ilm)
    FILL(0xF0A50F5A);
    . = 0x00000200;
    KEEP (*(SORT_NONE(.version)))
    KEEP (*(SORT_NONE(.compiledate)))
    KEEP (*(SORT_NONE(.compiletime)))
    . = ALIGN(16);
    KEEP (*(SORT_NONE(.init)))
    . = ALIGN(16);
    *(.text.unlikely .text.unlikely.*)
    *(.text.startup .text.startup.*)
    *(.text .text.*)
    *(.gnu.linkonce.t.*)
    
    /* section information for initial. */
    . = ALIGN(4);
    __rt_init_start = .;
    KEEP(*(SORT(.rti_fn*)))
    __rt_init_end = .;
    
    /* section information for finsh shell */
    . = ALIGN(4);
    __fsymtab_start = .;
    KEEP(*(FSymTab))
    __fsymtab_end = .;
    . = ALIGN(4);
    __vsymtab_start = .;
    KEEP(*(VSymTab))
    __vsymtab_end = .;
    
    . = ALIGN(4);
    PROVIDE(__ctors_start__ = .);
    KEEP (*(SORT(.init_array.*)))
    KEEP (*(.init_array))
    PROVIDE(__ctors_end__ = .);
    
    /* section information for usbh class */
    . = ALIGN(4);
    __usbh_class_info_start__ = .;
    KEEP(*(.usbh_class_info))
    __usbh_class_info_end__ = .;
    . = ALIGN(16);
  } >REGION_TEXT AT>REGION_TEXT

  /* .RISCV.exidx is sorted, so has to go in its own output section.  */
  __exidx_start = .;
  .RISCV.exidx :
  {
    *(.RISCV.exidx* .gnu.linkonce.armexidx.*)
	. = ALIGN(16);
    /* This is used by the startup in order to initialize the .data secion */
    _sidata = .;
  } >REGION_TEXT AT>REGION_TEXT
  __exidx_end = .;
  
  .rodata : ALIGN(4)
  {
    . = ALIGN(4);
    *(.rdata)
    *(.rodata .rodata.*)
    *(.gnu.linkonce.r.*)
    . = ALIGN(8);
    *(.srodata.cst16)
    *(.srodata.cst8)
    *(.srodata.cst4)
    *(.srodata.cst2)
    *(.srodata .srodata.*)
    . = ALIGN(16);
  } >REGION_TEXT AT>REGION_TEXT

  .fini           :
  {
    KEEP (*(SORT_NONE(.fini)))
    . = ALIGN(16);
  } >REGION_TEXT AT>REGION_TEXT

  . = ALIGN(4);

  PROVIDE (__etext = .);
  PROVIDE (_etext = .);
  PROVIDE (etext = .);

  .preinit_array  :
  {
    PROVIDE_HIDDEN (__preinit_array_start = .);
    KEEP (*(.preinit_array))
    PROVIDE_HIDDEN (__preinit_array_end = .);
    . = ALIGN(16);
  } >REGION_TEXT AT>REGION_TEXT

  .init_array     :
  {
    PROVIDE_HIDDEN (__init_array_start = .);
    KEEP (*(SORT_BY_INIT_PRIORITY(.init_array.*) SORT_BY_INIT_PRIORITY(.ctors.*)))
    KEEP (*(.init_array EXCLUDE_FILE (*crtbegin.o *crtbegin?.o *crtend.o *crtend?.o ) .ctors))
    PROVIDE_HIDDEN (__init_array_end = .);
    . = ALIGN(16);
  } >REGION_TEXT AT>REGION_TEXT

  .fini_array     :
  {
    PROVIDE_HIDDEN (__fini_array_start = .);
    KEEP (*(SORT_BY_INIT_PRIORITY(.fini_array.*) SORT_BY_INIT_PRIORITY(.dtors.*)))
    KEEP (*(.fini_array EXCLUDE_FILE (*crtbegin.o *crtbegin?.o *crtend.o *crtend?.o ) .dtors))
    PROVIDE_HIDDEN (__fini_array_end = .);
    . = ALIGN(16);
  } >REGION_TEXT AT>REGION_TEXT

  .ctors          :
  {
    /* gcc uses crtbegin.o to find the start of
     * the constructors, so we make sure it is
     * first.  Because this is a wildcard, it
     * doesn't matter if the user does not
     * actually link against crtbegin.o; the
     * linker won't look for a file to match a
     * wildcard.  The wildcard also means that it
     * doesn't matter which directory crtbegin.o
     * is in.
     */
    KEEP (*crtbegin.o(.ctors))
    KEEP (*crtbegin?.o(.ctors))
    /* We don't want to include the .ctor section from
     * the crtend.o file until after the sorted ctors.
     * The .ctor section from the crtend file contains the
     * end of ctors marker and it must be last
     */
    KEEP (*(EXCLUDE_FILE (*crtend.o *crtend?.o ) .ctors))
    KEEP (*(SORT(.ctors.*)))
    KEEP (*(.ctors))
    . = ALIGN(16);
  } >REGION_TEXT AT>REGION_TEXT

  .dtors          :
  {
    KEEP (*crtbegin.o(.dtors))
    KEEP (*crtbegin?.o(.dtors))
    KEEP (*(EXCLUDE_FILE (*crtend.o *crtend?.o ) .dtors))
    KEEP (*(SORT(.dtors.*)))
    KEEP (*(.dtors))
    . = ALIGN(16);
  } >REGION_TEXT AT>REGION_TEXT
  
  .itextalign         :
  {
    . = ALIGN(4);
    PROVIDE( _eilm = . );
  } >REGION_TEXT AT>REGION_TEXT

  .lalign         :
  {
    . = ALIGN(4);
    PROVIDE( _data_lma = . );
  } >REGION_TEXT AT>REGION_TEXT

  .dalign         :
  {
    . = ALIGN(4);
    PROVIDE( _data = . );
  } >REGION_DATA AT>REGION_TEXT

  /* Define data section virtual address is ram and physical address is flash */
  .data          :
  {
    *(.data .data.*)
    *(.gnu.linkonce.d.*)
    . = ALIGN(8);
    PROVIDE( __global_pointer$ = . + 0x800 );
    *(.sdata .sdata.* .sdata*)
    *(.gnu.linkonce.s.*)
    . = ALIGN(16);
  } >REGION_DATA AT>REGION_TEXT

  . = ALIGN(4);
  PROVIDE( _edata = . );
  PROVIDE( edata = . );

  PROVIDE( _fbss = . );
  PROVIDE( __bss_start = . );
  .bss   (NOLOAD)         :
  {
    *(.sbss*)
    *(.gnu.linkonce.sb.*)
    *(.bss .bss.*)
    *(.gnu.linkonce.b.*)
    *(COMMON)
    . = ALIGN(0x2000);
    *(.sbdata)
    . = ALIGN(16);
  } >REGION_BSS AT>REGION_BSS

  . = ALIGN(8);
    
  . = ALIGN(4);
  PROVIDE( _end = . );
  PROVIDE( end = . );
  /* Define stack and head location at ram */
  .stack ORIGIN(ram) + LENGTH(ram) - __STACK_SIZE (NOLOAD):
  {
    PROVIDE( _heap_end = . );
    . = __STACK_SIZE;
    PROVIDE( _sp = . );
    . = ALIGN(16);
  } >REGION_BSS AT>REGION_BSS
  
  .bss   (NOLOAD)         :
  {
    . = ALIGN(0x4) ;
    __gcheap_start = .;
    *(.gcheap)
    . = ALIGN(0x4) ;
    __gcheap_end = .;
  } >ram_gcheap AT>ram_gcheap
}
