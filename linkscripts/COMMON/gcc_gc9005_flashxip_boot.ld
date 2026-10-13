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
 * @file     gcc_demosoc_flash.ld
 * @brief    GNU Linker Script for Nuclei N/NX based device in flash Download Mode
 * @version  V1.0.0
 * @date     17. Dec 2019
 ******************************************************************************/
OUTPUT_ARCH( "riscv" )

ENTRY( _start )

MEMORY
{
  flash (rxai!w)    : ORIGIN = 0xA0000000, LENGTH = 448K     /* for code flash */
/*flash (rxai!w)    : ORIGIN = 0x201FD800, LENGTH = 448K*/   /* for SD card */
  ilm_init1 (rwxai) : ORIGIN = 0x00080000, LENGTH =   2K
  ilm_init2 (rwxai) : ORIGIN = 0x00080800, LENGTH =  20K
  ilm_noinit(rwxa!i): ORIGIN = 0x00088000, LENGTH =   1K
  ilm (rwxai)       : ORIGIN = 0x20400000, LENGTH = 426K
  ram (rwxai)       : ORIGIN = 0x20480000, LENGTH = 512K
  dlm (rwai!x)      : ORIGIN = 0x00100000, LENGTH =  16K
}

REGION_ALIAS("REGION_FLASH",   flash);
REGION_ALIAS("REGION_TEXT",    ilm);
REGION_ALIAS("REGION_RODATA",  flash);
REGION_ALIAS("REGION_INIT1",   ilm_init1);
REGION_ALIAS("REGION_INIT2",   ilm_init2);
REGION_ALIAS("REGION_NOINIT",  ilm_noinit);
REGION_ALIAS("REGION_DATA",    ram);
REGION_ALIAS("REGION_BSS",     ram);
REGION_ALIAS("REGION_NOCACHE", dlm);


SECTIONS
{
  __stack_size = DEFINED(__stack_size) ? __stack_size : 8K;

  .initstage1 :
  {
    tcm_start = .;
    LONG(0x00080004)  /*must have this flag in boot code*/
    *(SORT_NONE(.init))
    *(.initstage1)
    . = ALIGN(4);
    tcm_end = .;

    FILL(0xF0A50F5A);
    
    . = 0x000007F4;
    LONG(tcm_start); 
    LONG(tcm_end);
    LONG(tcm_end - tcm_start);  
  } >REGION_INIT1 AT>REGION_FLASH
  
  .initalign :
  {
    PROVIDE( _initstage2_start_addr = . );
  } >REGION_FLASH AT>REGION_FLASH
  
  .initstage2 :
  {
    stage2code_start = .;
    KEEP (*(SORT_NONE(.initstage2)))
    . = ALIGN(4);
    KEEP (*(SORT_NONE(.cpu1code)))
    . = ALIGN(4);
    KEEP (*(SORT_NONE(.dramcachecode)))
    . = ALIGN(4);
    *(.text.trap);
    . = ALIGN(4);
    *(.text._ZSt9terminatev)
    . = ALIGN(4);
    stage2code_end = .;
    
    FILL(0xF0A50F5A);
    
    . = 0x00004FF4;
    LONG(stage2code_start); 
    LONG(stage2code_end);
    LONG(stage2code_end - stage2code_start);
  } >REGION_INIT2 AT>REGION_FLASH


  .ilalign :
  {
    . = ALIGN(4);
    PROVIDE( _ilm_lma = . );
  } >REGION_FLASH AT>REGION_FLASH

  .ialign :
  {
    PROVIDE( _ilm = . );
  } >REGION_TEXT AT>REGION_FLASH

  .text :
  {
    *(.vtable_ilm)
    FILL(0xF0A50F5A);
    . = 0x00000200;
    KEEP (*(SORT_NONE(.version)))
    KEEP (*(SORT_NONE(.compiledate)))
    KEEP (*(SORT_NONE(.compiletime)))
    . = ALIGN(16);
    *(.text.unlikely .text.unlikely.*)
    *(.text.startup .text.startup.*)
    *(.text .text.*)
    *(.gnu.linkonce.t.*)
    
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
  } >REGION_TEXT AT>REGION_FLASH

  .fini :
  {
    KEEP (*(SORT_NONE(.fini)))
  } >REGION_TEXT AT>REGION_FLASH

  . = ALIGN(4);

  PROVIDE (__etext = .);
  PROVIDE (_etext = .);
  PROVIDE (etext = .);
  PROVIDE( _eilm = . );

  .preinit_array :
  {
    PROVIDE_HIDDEN (__preinit_array_start = .);
    KEEP (*(.preinit_array))
    PROVIDE_HIDDEN (__preinit_array_end = .);
  } >REGION_TEXT AT>REGION_FLASH

  .init_array :
  {
    PROVIDE_HIDDEN (__init_array_start = .);
    KEEP (*(SORT_BY_INIT_PRIORITY(.init_array.*) SORT_BY_INIT_PRIORITY(.ctors.*)))
    KEEP (*(.init_array EXCLUDE_FILE (*crtbegin.o *crtbegin?.o *crtend.o *crtend?.o ) .ctors))
    PROVIDE_HIDDEN (__init_array_end = .);
  } >REGION_TEXT AT>REGION_FLASH

  .fini_array :
  {
    PROVIDE_HIDDEN (__fini_array_start = .);
    KEEP (*(SORT_BY_INIT_PRIORITY(.fini_array.*) SORT_BY_INIT_PRIORITY(.dtors.*)))
    KEEP (*(.fini_array EXCLUDE_FILE (*crtbegin.o *crtbegin?.o *crtend.o *crtend?.o ) .dtors))
    PROVIDE_HIDDEN (__fini_array_end = .);
  } >REGION_TEXT AT>REGION_FLASH

  .ctors :
  {
    /* gcc uses crtbegin.o to find the start of
       the constructors, so we make sure it is
       first.  Because this is a wildcard, it
       doesn't matter if the user does not
       actually link against crtbegin.o; the
       linker won't look for a file to match a
       wildcard.  The wildcard also means that it
       doesn't matter which directory crtbegin.o
       is in.  */
    KEEP (*crtbegin.o(.ctors))
    KEEP (*crtbegin?.o(.ctors))
    /* We don't want to include the .ctor section from
       the crtend.o file until after the sorted ctors.
       The .ctor section from the crtend file contains the
       end of ctors marker and it must be last */
    KEEP (*(EXCLUDE_FILE (*crtend.o *crtend?.o ) .ctors))
    KEEP (*(SORT(.ctors.*)))
    KEEP (*(.ctors))
  } >REGION_TEXT AT>REGION_FLASH

  .dtors :
  {
    KEEP (*crtbegin.o(.dtors))
    KEEP (*crtbegin?.o(.dtors))
    KEEP (*(EXCLUDE_FILE (*crtend.o *crtend?.o ) .dtors))
    KEEP (*(SORT(.dtors.*)))
    KEEP (*(.dtors))
  } >REGION_TEXT AT>REGION_FLASH


  .lalign :
  {
    . = ALIGN(4);
    PROVIDE( _data_lma = . );
  } >REGION_FLASH AT>REGION_FLASH

  .dalign :
  {
    . = ALIGN(4);
    PROVIDE( _data = . );
  } >REGION_DATA AT>REGION_FLASH

  .data :
  {
    *(.data .data.*)
    *(.gnu.linkonce.d.*)
    . = ALIGN(8);
    PROVIDE( __global_pointer$ = . + 0x800 );
    *(.sdata .sdata.* .sdata*)
    *(.gnu.linkonce.s.*)
    . = ALIGN(8);
    *(.srodata.cst16)
    *(.srodata.cst8)
    *(.srodata.cst4)
    *(.srodata.cst2)
    *(.srodata .srodata.*)
    . = ALIGN(4);
    *(.rdata)
    *(.rodata .rodata.*)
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
    *(.gnu.linkonce.r.*)
  } >REGION_DATA AT>REGION_FLASH

  . = ALIGN(4);
  PROVIDE( _edata = . );
  PROVIDE( edata = . );

  PROVIDE( _fbss = . );
  PROVIDE( __bss_start = . );
  .bss :
  {
    *(.sbss*)
    *(.gnu.linkonce.sb.*)
    *(.bss .bss.*)
    *(.gnu.linkonce.b.*)
    *(COMMON)
    . = ALIGN(4);
  } >REGION_BSS

  . = ALIGN(8);
  PROVIDE( _end = . );
  PROVIDE( end = . );

  .stack ORIGIN(ram) + LENGTH(ram) - __stack_size :
  {
    PROVIDE( _heap_end = . );
    . = __stack_size;
    PROVIDE( _sp = . );
  } >REGION_BSS
  
  .noncacheable (NOLOAD) :
  {
    PROVIDE(_dlm_start = .);
    *(.noncacheable*)
    . = ALIGN(4);
    PROVIDE(_dlm_end = .);
  } >REGION_NOCACHE
  
  .bss_data_noinit (NOLOAD) :
  {
    *(.bss_data_noinit)
  } >REGION_NOINIT
}
