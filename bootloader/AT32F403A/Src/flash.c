/*
* STM32 HID Bootloader - USB HID bootloader for STM32F10X
* Copyright (c) 2018 Bruno Freitas - bruno@brunofreitas.com
*
* This program is free software: you can redistribute it and/or modify
* it under the terms of the GNU General Public License as published by
* the Free Software Foundation, either version 3 of the License, or
* (at your option) any later version.
*
* This program is distributed in the hope that it will be useful,
* but WITHOUT ANY WARRANTY; without even the implied warranty of
* MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
* GNU General Public License for more details.
*
* You should have received a copy of the GNU General Public License
* along with this program.  If not, see <http://www.gnu.org/licenses/>.
*
* Split January 2019 from hid.c
*	by Michel Stempin <michel.stempin@wanadoo.fr>
*/

#include "at32f403a.h"
#include "flash.h"

/* Erases the page (2 KB on the AT32F403A) and writes half words. Bank 1, the first 512 KB, only */
void FLASH_WritePage(uint16_t *page, uint16_t *data, uint16_t size)
{
	/* Unlock Flash with magic keys */
	WRITE_REG(FLASH_FCKEY, FLASH_KEY1);
	WRITE_REG(FLASH_FCKEY, FLASH_KEY2);

	while (READ_BIT(FLASH_STS, FLASH_STS_BSY)) {
		;
	}

	/* Format page */
	SET_BIT(FLASH_CTRL, FLASH_CTRL_PGERS);
	WRITE_REG(FLASH_ADDR, (uint32_t) page);
	SET_BIT(FLASH_CTRL, FLASH_CTRL_STRT);

	while (READ_BIT(FLASH_STS, FLASH_STS_BSY)) {
		;
	}

	CLEAR_BIT(FLASH_CTRL, FLASH_CTRL_PGERS);

	/* Write page data */
	while (READ_BIT(FLASH_STS, FLASH_STS_BSY)) {
		;
	}

	SET_BIT(FLASH_CTRL, FLASH_CTRL_PRGM);

	for (uint16_t i = 0; i < size; i++) {
		page[i] = data[i];

		while (READ_BIT(FLASH_STS, FLASH_STS_BSY)) {
			;
		}
	}

	CLEAR_BIT(FLASH_CTRL, FLASH_CTRL_PRGM);

	/* Lock Flash */
	SET_BIT(FLASH_CTRL, FLASH_CTRL_LCK);
}
