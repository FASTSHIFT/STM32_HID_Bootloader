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
* Modified 20 April 2018
*	by Vassilis Serasidis <info@serasidis.gr>
*	This HID bootloader works with STM32F103 + STM32duino + Arduino IDE <http://www.stm32duino.com/>
*
* Modified January 2019
*	by Michel Stempin <michel.stempin@wanadoo.fr>
*	Cleanup and optimizations
*
*/

#include "at32f403a.h"
#include <stdbool.h>
#include "usb.h"
#include "config.h"
#include "hid.h"
#include "led.h"

/* Bootloader size */
#define BOOTLOADER_SIZE			(2 * 1024)

/* SRAM size: 96 KB, the default of the AT32F403A (the chip can extend it to 224 KB) */
#define SRAM_SIZE			(96 * 1024)

/* SRAM end (bottom of stack) */
#define SRAM_END			(SRAM_BASE + SRAM_SIZE)

/* HID Bootloader takes 2 kb flash. */
#define USER_PROGRAM			(FLASH_BASE + BOOTLOADER_SIZE)

/* Initial stack pointer index in vector table*/
#define INITIAL_MSP			0

/* Reset handler index in vector table*/
#define RESET_HANDLER			1

/* USB Low-Priority and CAN1 RX0 IRQ handler idnex in vector table */
#define USB_LP_CAN1_RX0_IRQ_HANDLER	36

/* Simple function pointer type to call user program */
typedef void (*funct_ptr)(void);

/* The bootloader entry point function prototype */
void Reset_Handler(void);

/* Minimal initial Flash-based vector table */
/* 'used': with -flto nothing references the table and it would be dropped */
uint32_t *VectorTable[] __attribute__((used, section(".isr_vector"))) = {

	/* Initial stack pointer (MSP) */
	(uint32_t *) SRAM_END,

	/* Initial program counter (PC): Reset handler */
	(uint32_t *) Reset_Handler
};

static void delay(uint32_t timeout)
{
	for (uint32_t i = 0; i < timeout; i++) {
		__NOP();
	}
}

static bool check_flash_complete(void)
{
	if (UploadFinished == true) {
		return true;
	}
	if (UploadStarted == false) {

		/* Waiting for the host: three short flashes and a pause, so the
		 * bootloader is easy to tell from a blinking application
		 */
		for (int i = 0; i < 3; i++) {
			LED1_ON;
			delay(BOOT_BLINK_UNIT);
			LED1_OFF;
			delay(BOOT_BLINK_UNIT);
		}
		delay(BOOT_BLINK_UNIT * 6);
	}
	return false;
}

static bool check_user_code(uint32_t user_address)
{
	uint32_t sp = *(volatile uint32_t *) user_address;

	/* Check if the stack pointer in the vector table points
	   somewhere in the first 256 KB of SRAM */
	return ((sp & 0x2FFC0000) == SRAM_BASE) ? true : false;
}

static uint16_t get_and_clear_magic_word(void)
{
	/* Enable the power and backup interface clocks */
	SET_BIT(RCC_APB1EN, RCC_APB1EN_BKPEN | RCC_APB1EN_PWREN);

	uint16_t value = READ_REG(BOOT_MAGIC_DR(BOOT_MAGIC_BKP_DR));

	if (value) {
		/* Enable write access to the backup registers and the
		 * RTC.
		 */
		SET_BIT(PWR_CTRL, PWR_CTRL_DBP);
		WRITE_REG(BOOT_MAGIC_DR(BOOT_MAGIC_BKP_DR), 0x0000);
		CLEAR_BIT(PWR_CTRL, PWR_CTRL_DBP);
	}

	CLEAR_BIT(RCC_APB1EN, RCC_APB1EN_BKPEN | RCC_APB1EN_PWREN);

	return value;
}

static void set_sysclock_to_48_mhz(void)
{
	/* No crystal: the 8 MHz internal clock (HICK) times 6 is the clock of the
	 * system and of the USB. The ACC trims it against the start of frame
	 * packets of the host when USB_Init() has started it.
	 */
	SET_BIT(RCC_MISC, RCC_MISC_HSI_DIV_EN);
	SET_BIT(RCC_MISC2, RCC_MISC2_HSI_FOR_USB | RCC_MISC2_HSI_SYS_CTRL);
}

void Reset_Handler(void)
{
	volatile uint32_t *const ram_vectors =
		(volatile uint32_t *const) SRAM_BASE;

	/* Setup the system clock and the USB clock */
	set_sysclock_to_48_mhz();

	/* Setup a temporary vector table into SRAM, so we can handle
	 * USB IRQs
	 */
	ram_vectors[INITIAL_MSP] = SRAM_END;
	ram_vectors[RESET_HANDLER] = (uint32_t) Reset_Handler;
	ram_vectors[USB_LP_CAN1_RX0_IRQ_HANDLER] =
		(uint32_t) USB_LP_CAN1_RX0_IRQHandler;
	WRITE_REG(SCB->VTOR, (volatile uint32_t) ram_vectors);

	/* Check for a magic word in BACKUP memory */
	uint16_t magic_word = get_and_clear_magic_word();

	/* Initialize GPIOs */
	pins_init();

	/* Let the pull-up of the key settle */
	delay(480);


	UploadStarted = false;
	UploadFinished = false;
	funct_ptr UserProgram =
		(funct_ptr) *(volatile uint32_t *) (USER_PROGRAM + 0x04);

	/* If:
	 *  - the boot key is pressed or
	 *  - no User Code is uploaded to the MCU or
	 *  - a magic word was stored in the battery-backed RAM
	 *    registers from the Arduino IDE
	 * then enter HID bootloader...
	 */
	if ((magic_word == BOOT_MAGIC_VALUE) ||
		BOOT_KEY_PRESSED() ||
		(check_user_code(USER_PROGRAM) == false)) {
		if (magic_word == BOOT_MAGIC_VALUE) {

			/* If a magic word was stored in the
			 * battery-backed RAM registers from the
			 * Arduino IDE, exit from USB Serial mode and
			 * go to HID mode...
			 */
			USB_Shutdown();
			delay(4000000L);
		}
		USB_Init();
		while (check_flash_complete() == false) {
			delay(400L);
		};

		/* Reset the USB */
		USB_Shutdown();

		/* Reset the MCU */
		NVIC_SystemReset();

		/* Never reached */
		for (;;) {
			;
		}
	}
	/* Turn GPIO clocks off */
	CLEAR_BIT(RCC_APB2EN, LED1_CLOCK | BOOT_KEY_CLOCK);

	/* Back to the 8 MHz of the reset state: the application builds its
	 * 72 MHz from it with the PLL and would get 432 MHz from the 48 MHz
	 */
	CLEAR_BIT(RCC_MISC2, RCC_MISC2_HSI_FOR_USB | RCC_MISC2_HSI_SYS_CTRL);
	CLEAR_BIT(RCC_MISC, RCC_MISC_HSI_DIV_EN);

	/* Setup the vector table to the final user-defined one in Flash
	 * memory
	 */
	WRITE_REG(SCB->VTOR, USER_PROGRAM);

	/* Setup the stack pointer to the user-defined one */
	__set_MSP((*(volatile uint32_t *) USER_PROGRAM));

	/* Jump to the user firmware entry point */
	UserProgram();

	/* Never reached */
	for (;;) {
		;
	}
}
