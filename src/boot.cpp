/*
 * boot.cpp
 *
 *  Created on: 22 nov 2026
 *      Author: feder
 */
// Project
#include "bootloader.h"

BOOT_ENTRY void boot()
{
	setup_xip();

	void (*main)(void) = (void (*)()) (FLASH_DEST | 1);
	main();

	__builtin_trap();
}
