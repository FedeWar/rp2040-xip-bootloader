/*
 * bootloader.h
 *
 *  Created on: 22 nov 2026
 *      Author: feder
 */
#pragma once
// Project
// C++
// ARM

#define BOOT_FUNC extern "C" __attribute__((section(".boot_utils")))
#define BOOT_FUNC_INLINE extern "C" __attribute__((section(".boot_utils"))) __force_inline
#define BOOT_ENTRY extern "C" __attribute__((section(".boot_entry"), noreturn))

#define FLASH_DEST 0x10000100L

BOOT_FUNC void setup_xip();
