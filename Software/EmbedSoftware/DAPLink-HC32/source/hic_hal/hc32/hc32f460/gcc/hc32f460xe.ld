/**
 * @file    hc32f460xe.ld
 * @brief   default gcc linker script
 *
 * DAPLink Interface Firmware
 * Copyright 2016 Freescale Semiconductor, Inc.
 * Copyright 2016-2017 NXP
 * Copyright (c) 2021, Arm Limited
 * SPDX-License-Identifier: Apache-2.0
 *
 * Licensed under the Apache License, Version 2.0 (the "License"); you may
 * not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 * http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS, WITHOUT
 * WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */
/* OTP section implementation.
   You need to pay attention to the size of the specified OTP block.
   Take two OTP blocks for example. */
__OTP_DATA_BASE = 0x03000C00;
__OTP_LOCK_BASE = 0x03000FC0;
/* OTP block 0 */
__OTP_DATA_B0_START  = 0x03000C00;
__OTP_LOCK_B0_START  = 0x03000FC0;
__OTP_DATA_B0_OFFSET = __OTP_DATA_B0_START - __OTP_DATA_BASE;
__OTP_LOCK_B0_OFFSET = __OTP_LOCK_B0_START - __OTP_LOCK_BASE;
/* OTP block 1 */
__OTP_DATA_B1_START  = 0x03000C40;
__OTP_LOCK_B1_START  = 0x03000FC4;
__OTP_DATA_B1_OFFSET = __OTP_DATA_B1_START - __OTP_DATA_BASE;
__OTP_LOCK_B1_OFFSET = __OTP_LOCK_B1_START - __OTP_LOCK_BASE;

#include "daplink_addr.h"
#include "daplink_defaults.h"

/* Entry Point */
ENTRY(Reset_Handler)

HEAP_SIZE  = DEFINED(__heap_size__)  ? __heap_size__  : DAPLINK_HEAP_SIZE;
STACK_SIZE = DEFINED(__stack_size__) ? __stack_size__ : DAPLINK_STACK_SIZE;

/* Specify the memory areas */
MEMORY
{
  m_interrupts          (RX)  : ORIGIN = DAPLINK_ROM_APP_START, LENGTH = 0x400
  m_text                (RX)  : ORIGIN = DAPLINK_ROM_APP_START + 0x400, LENGTH = DAPLINK_ROM_APP_SIZE - 0x400
  m_cfgrom              (RX)  : ORIGIN = DAPLINK_ROM_CONFIG_USER_START, LENGTH = DAPLINK_ROM_CONFIG_USER_SIZE
  m_otp_data            (RX)  : ORIGIN = 0x03000C00, LENGTH = 960
  m_otp_lock            (RX)  : ORIGIN = 0x03000FC0, LENGTH = 60
  m_data                (RWX) : ORIGIN = DAPLINK_RAM_APP_START, LENGTH = DAPLINK_RAM_APP_SIZE
  m_cfgram              (RWX) : ORIGIN = DAPLINK_RAM_SHARED_START, LENGTH = DAPLINK_RAM_SHARED_SIZE
  m_ret_ram             (RWX) : ORIGIN = 0x200F0000, LENGTH = 4K
}

/* Define output sections */
SECTIONS
{
  /* The startup code goes first into internal flash */
  .interrupts :
  {
    . = ALIGN(4);
    KEEP(*(.isr_vector))     /* Startup code */
    FILL(0xffffffff)
    . = ALIGN(4);
    . += LENGTH(m_interrupts) - (. - ORIGIN(m_interrupts)); /* pad out to end of m_interrupts */
  } > m_interrupts

#if defined(DAPLINK_BL)
  .icg_sec 0x00000400 : /* ICG for HC32F460 config at 0x00000400, 32Byte */
  {
    KEEP(*(.icg_sec))
    FILL(0xffffffff)
    . = ALIGN(64);      /* Aligned to 0x40 */
  } > m_text  
#endif

  /* The program code and other data goes into internal flash */
  .text :
  {
    . = ALIGN(4);
    *(.text)                 /* .text sections (code) */
    *(.text*)                /* .text* sections (code) */
    *(.rodata)               /* .rodata sections (constants, strings, etc.) */
    *(.rodata*)              /* .rodata* sections (constants, strings, etc.) */
    *(.glue_7)               /* glue arm to thumb code */
    *(.glue_7t)              /* glue thumb to arm code */
    *(.eh_frame)
    KEEP (*(.init))
    KEEP (*(.fini))
    . = ALIGN(4);
  } > m_text

  .rodata :
  {
    . = ALIGN(4);
    *(.rodata)
    *(.rodata*)
    . = ALIGN(4);
  } > m_text

  .ARM.extab :
  {
      *(.ARM.extab* .gnu.linkonce.armextab.*)
  } > m_text

  __exidx_start = .;
  .ARM.exidx :
  {
      *(.ARM.exidx* .gnu.linkonce.armexidx.*)
  } > m_text
  __exidx_end = .;

  .preinit_array :
  {
    PROVIDE_HIDDEN (__preinit_array_start = .);
    KEEP (*(.preinit_array*))
    PROVIDE_HIDDEN (__preinit_array_end = .);
  } > m_text

  .init_array :
  {
    PROVIDE_HIDDEN (__init_array_start = .);
    KEEP (*(SORT(.init_array.*)))
    KEEP (*(.init_array*))
    PROVIDE_HIDDEN (__init_array_end = .);
  } > m_text

  .fini_array :
  {
    PROVIDE_HIDDEN (__fini_array_start = .);
    KEEP (*(SORT(.fini_array.*)))
    KEEP (*(.fini_array*))
    PROVIDE_HIDDEN (__fini_array_end = .);
  } > m_text

  __etext = ALIGN(4);    /* define a global symbol at end of code */
  __DATA_ROM = ALIGN(4); /* Symbol is used by startup for data initialization */

  .data : AT(__DATA_ROM)
  {
    . = ALIGN(4);
    __DATA_RAM = .;
    __data_start__ = .;      /* create a global symbol at data start */
    *(.data)                 /* .data sections */
    *(.data*)                /* .data* sections */
    *(.ram_func)             /* RAM functions */
    KEEP(*(.jcr*))
    . = ALIGN(4);
    __data_end__ = .;        /* define a global symbol at data end */
  } > m_data

  __etext_ret_ram = __DATA_ROM + ALIGN (SIZEOF(.data), 4);
  /* __etext_ret_ram = __DATA_ROM + __data_end__ - __data_start__; */
  .ret_ram_data : AT (__etext_ret_ram)
  {
    . = ALIGN(4);
    __data_start_ret_ram__ = .;
    *(.ret_ram_data)
    *(.ret_ram_data*)
    . = ALIGN(4);
    __data_end_ret_ram__ = .;
  } > m_ret_ram

  __DATA_END = __etext_ret_ram +ALIGN (SIZEOF(.ret_ram_data), 4);
  /* __DATA_END = __etext_ret_ram + __data_start_ret_ram__ - __data_end_ret_ram__; */
  /* fill .text out to the end of the app */
  .fill __DATA_END :
  {
    FILL(0xffffffff)
    . = ALIGN(4);
    . += DAPLINK_ROM_APP_START + DAPLINK_ROM_APP_SIZE - __DATA_END - 4;
    /* Need some contents in this section or it won't be copied to bin or hex. The CRC will
     * be placed here by post_build_script.py. */
    LONG(0x55555555)
  } > m_text

  text_end = ORIGIN(m_text) + LENGTH(m_text);
  ASSERT(__DATA_END <= text_end, "region m_text overflowed with text and data")

  .otp_data :
  {
    . = ALIGN(4);
    . = ORIGIN(m_otp_data) + __OTP_DATA_B0_OFFSET;
    KEEP(*(.otp_b0_data*))
    . = ORIGIN(m_otp_data) + __OTP_DATA_B1_OFFSET;
    KEEP(*(.otp_b1_data*))
    . = ALIGN(4);
  } > m_otp_data

  .otp_lock :
  {
    . = ALIGN(4);
    . = ORIGIN(m_otp_lock) + __OTP_LOCK_B0_OFFSET;
    KEEP(*(.otp_b0_lock*))
    . = ORIGIN(m_otp_lock) + __OTP_LOCK_B1_OFFSET;
    KEEP(*(.otp_b1_lock*))
    . = ALIGN(4);
  } > m_otp_lock

  .cfgrom (NOLOAD) :
  {
    *(cfgrom)
  } > m_cfgrom

  /* Uninitialized data section */
  .bss :
  {
    /* This is used by the startup in order to initialize the .bss section */
    . = ALIGN(4);
    __START_BSS = .;
    __bss_start__ = .;
    *(.bss)
    *(.bss*)
    *(COMMON)
    . = ALIGN(4);
    __bss_end__ = .;
    __END_BSS = .;
  } > m_data

  .ret_ram_bss :
  {
    . = ALIGN(4);
    __bss_start_ret_ram__ = .;
    *(.ret_ram_bss)
    *(.ret_ram_bss*)
    . = ALIGN(4);
    __bss_end_ret_ram__ = .;
  } > m_ret_ram

  .heap :
  {
    . = ALIGN(8);
    __end__ = .;
    PROVIDE(end = .);
    __HeapBase = .;
    . += HEAP_SIZE;
    __HeapLimit = .;
    __heap_limit = .; /* Add for _sbrk */
  } > m_data

  .stack :
  {
    . = ALIGN(8);
    . += STACK_SIZE;
  } > m_data

  .cfgram (NOLOAD) :
  {
    *(cfgram)
  } > m_cfgram

  /* Initializes stack on the end of block */
  __StackTop   = ORIGIN(m_data) + LENGTH(m_data);
  __StackLimit = __StackTop - STACK_SIZE;
  PROVIDE(__stack = __StackTop);

  .ARM.attributes 0 : { *(.ARM.attributes) }

  ASSERT(__StackLimit >= __HeapLimit, "region overflowed with stack and heap")
}


