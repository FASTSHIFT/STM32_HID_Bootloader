#ifndef __CONFIG_H
#define __CONFIG_H
/*
 * Board configuration
 * -------------------
 * Build with -DBOOT_BOARD_CONFIG=\"/path/to/board.h\" (see "make board"), the board header only has to
 * define plain macros, see Boards/tridrive.h:
 *
 *   BOOT_LED_PORT / BOOT_LED_PIN / BOOT_LED_ACTIVE     status LED (optional)
 *   BOOT_KEY_PORT / BOOT_KEY_PIN / BOOT_KEY_ACTIVE     key that forces the bootloader (optional)
 *   BOOT_KEY_PULL                                      BOOT_PULL_NONE / BOOT_PULL_UP / BOOT_PULL_DOWN
 *   BOOT_MAGIC_BKP_DR / BOOT_MAGIC_VALUE               backup register and value that the
 *                                                      application writes to request the bootloader
 *   BOOT_BLINK_UNIT                                    length of one flash of the LED, in delay() loops
 *
 * PORT is the letter of the GPIO port (A, B, C ...), PIN is 0..15, ACTIVE is the logic level
 * (1 = high, 0 = low) of the "on" / "pressed" state.
 *
 * The USB D+ pull-up is inside the chip (USB_SOFEN), there is no switch to configure.
 */
#include "at32f403a.h"
#define BOOT_PULL_NONE		0
#define BOOT_PULL_UP		1
#define BOOT_PULL_DOWN		2
#define BOOT_CAT_(a, b)		a##b
#define BOOT_CAT(a, b)		BOOT_CAT_(a, b)
#define BOOT_GPIO(port)		BOOT_CAT(GPIO, port)
#define BOOT_GPIO_CLOCK(port)	BOOT_CAT(BOOT_CAT(RCC_APB2EN_GPIO, port), EN)
/* CNF[1:0] MODE[1:0] nibbles of the CTRLL / CTRLH registers */
#define BOOT_MODE_OUT_PP	0x3u	/* push-pull output, 50 MHz */
#define BOOT_MODE_IN_FLOAT	0x4u
#define BOOT_MODE_IN_PULL	0x8u	/* input with pull-up / pull-down */
#define BOOT_GPIO_SET_MODE(port, pin, mode) do { \
	volatile uint32_t *reg_ = ((pin) < 8) ? &BOOT_GPIO(port)->CTRLL : &BOOT_GPIO(port)->CTRLH; \
	MODIFY_REG(*reg_, 0xFu << (((pin) & 7) * 4), (uint32_t) (mode) << (((pin) & 7) * 4)); \
} while (0)
#define BOOT_GPIO_SET(port, pin)	WRITE_REG(BOOT_GPIO(port)->BSRE, 1u << (pin))
#define BOOT_GPIO_CLEAR(port, pin)	WRITE_REG(BOOT_GPIO(port)->BRE, 1u << (pin))
#ifndef BOOT_BOARD_CONFIG
#error "Build with BOOT_BOARD_CONFIG, for example make board BOARD_CONFIG=Boards/tridrive.h"
#endif
#include BOOT_BOARD_CONFIG
#ifdef BOOT_LED_PORT
	#define LED1_CLOCK	BOOT_GPIO_CLOCK(BOOT_LED_PORT)
	#define LED1_MODE	BOOT_GPIO_SET_MODE(BOOT_LED_PORT, BOOT_LED_PIN, BOOT_MODE_OUT_PP)
	#if BOOT_LED_ACTIVE
		#define LED1_ON		BOOT_GPIO_SET(BOOT_LED_PORT, BOOT_LED_PIN)
		#define LED1_OFF	BOOT_GPIO_CLEAR(BOOT_LED_PORT, BOOT_LED_PIN)
	#else
		#define LED1_ON		BOOT_GPIO_CLEAR(BOOT_LED_PORT, BOOT_LED_PIN)
		#define LED1_OFF	BOOT_GPIO_SET(BOOT_LED_PORT, BOOT_LED_PIN)
	#endif
#else
	#define LED1_CLOCK	0
	#define LED1_MODE
	#define LED1_ON
	#define LED1_OFF
#endif
#ifdef BOOT_KEY_PORT
	#define BOOT_KEY_CLOCK	BOOT_GPIO_CLOCK(BOOT_KEY_PORT)
	#if BOOT_KEY_PULL == BOOT_PULL_NONE
		#define BOOT_KEY_INIT() BOOT_GPIO_SET_MODE(BOOT_KEY_PORT, BOOT_KEY_PIN, BOOT_MODE_IN_FLOAT)
	#else
		#define BOOT_KEY_INIT() do { \
			BOOT_GPIO_SET_MODE(BOOT_KEY_PORT, BOOT_KEY_PIN, BOOT_MODE_IN_PULL); \
			if (BOOT_KEY_PULL == BOOT_PULL_UP) { \
				BOOT_GPIO_SET(BOOT_KEY_PORT, BOOT_KEY_PIN); \
			} else { \
				BOOT_GPIO_CLEAR(BOOT_KEY_PORT, BOOT_KEY_PIN); \
			} \
		} while (0)
	#endif
	#define BOOT_KEY_PRESSED() \
		(((BOOT_GPIO(BOOT_KEY_PORT)->IPTDT >> (BOOT_KEY_PIN)) & 1u) == (BOOT_KEY_ACTIVE))
#else
	/* No key: only the magic word or a missing application enters the bootloader */
	#define BOOT_KEY_CLOCK	0
	#define BOOT_KEY_INIT()
	#define BOOT_KEY_PRESSED() 0
#endif
/* Length of one LED flash while the bootloader waits for the host, in delay() loops */
#ifndef BOOT_BLINK_UNIT
#define BOOT_BLINK_UNIT			1000000L
#endif
/* Backup register and value that the application writes to request the bootloader */
#ifndef BOOT_MAGIC_BKP_DR
#define BOOT_MAGIC_BKP_DR		4
#endif
#ifndef BOOT_MAGIC_VALUE
#define BOOT_MAGIC_VALUE		0x424C
#endif
#define BOOT_MAGIC_DR(n)		BKP_DT(n)
#endif
