#ifndef __CONFIG_H
#define __CONFIG_H

/*
 * Generic board configuration
 * ---------------------------
 * Build with -DBOOT_BOARD_CONFIG=\"/path/to/board.h\" (see "make board") and
 * the board header only has to define plain macros, see Boards/tridrive.h:
 *
 *   BOOT_LED_PORT / BOOT_LED_PIN / BOOT_LED_ACTIVE     status LED (optional)
 *   BOOT_KEY_PORT / BOOT_KEY_PIN / BOOT_KEY_ACTIVE     key that forces the bootloader (optional)
 *   BOOT_KEY_PULL                                      BOOT_PULL_NONE / BOOT_PULL_UP / BOOT_PULL_DOWN
 *   BOOT_DISC_PORT / BOOT_DISC_PIN / BOOT_DISC_LEVEL   pin driven at start for a USB D+ pull-up switch (optional)
 *   BOOT_MAGIC_BKP_DR / BOOT_MAGIC_VALUE               backup register and value that the
 *                                                      application writes to request the bootloader
 *
 * PORT is the letter of the GPIO port (A, B, C ...), PIN is 0..15, ACTIVE is the logic level
 * (1 = high, 0 = low) of the "on" / "pressed" state.
 */
#define BOOT_PULL_NONE		0
#define BOOT_PULL_UP		1
#define BOOT_PULL_DOWN		2

#define BOOT_CAT_(a, b)		a##b
#define BOOT_CAT(a, b)		BOOT_CAT_(a, b)
#define BOOT_GPIO(port)		BOOT_CAT(GPIO, port)
#define BOOT_GPIO_CLOCK(port)	BOOT_CAT(BOOT_CAT(RCC_APB2ENR_IOP, port), EN)

/* CNF[1:0] MODE[1:0] nibbles of the CRL / CRH registers */
#define BOOT_MODE_OUT_PP	0x3u	/* push-pull output, 50 MHz */
#define BOOT_MODE_IN_FLOAT	0x4u
#define BOOT_MODE_IN_PULL	0x8u	/* input with pull-up / pull-down */

#define BOOT_GPIO_SET_MODE(port, pin, mode) do { \
	volatile uint32_t *reg_ = ((pin) < 8) ? &BOOT_GPIO(port)->CRL : &BOOT_GPIO(port)->CRH; \
	MODIFY_REG(*reg_, 0xFu << (((pin) & 7) * 4), (uint32_t) (mode) << (((pin) & 7) * 4)); \
} while (0)
#define BOOT_GPIO_SET(port, pin)	WRITE_REG(BOOT_GPIO(port)->BSRR, 1u << (pin))
#define BOOT_GPIO_CLEAR(port, pin)	WRITE_REG(BOOT_GPIO(port)->BRR, 1u << (pin))

#if defined BOOT_BOARD_CONFIG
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
	#endif

	#ifdef BOOT_DISC_PORT
		/* Optional USB D+ pull-up switch. The pin is driven to BOOT_DISC_LEVEL (default 0, as
		 * the upstream boards do) when the bootloader starts and is never changed later.
		 * led.c runs DISC_LOW for that, the name is kept from the upstream boards. */
		#ifndef BOOT_DISC_LEVEL
		#define BOOT_DISC_LEVEL	0
		#endif
		#define DISC_CLOCK	BOOT_GPIO_CLOCK(BOOT_DISC_PORT)
		#define DISC_MODE	BOOT_GPIO_SET_MODE(BOOT_DISC_PORT, BOOT_DISC_PIN, BOOT_MODE_OUT_PP)
		#if BOOT_DISC_LEVEL
			#define DISC_HIGH	BOOT_GPIO_CLEAR(BOOT_DISC_PORT, BOOT_DISC_PIN)
			#define DISC_LOW	BOOT_GPIO_SET(BOOT_DISC_PORT, BOOT_DISC_PIN)
		#else
			#define DISC_HIGH	BOOT_GPIO_SET(BOOT_DISC_PORT, BOOT_DISC_PIN)
			#define DISC_LOW	BOOT_GPIO_CLEAR(BOOT_DISC_PORT, BOOT_DISC_PIN)
		#endif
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
			(((BOOT_GPIO(BOOT_KEY_PORT)->IDR >> (BOOT_KEY_PIN)) & 1u) == (BOOT_KEY_ACTIVE))
	#else
		/* No key: only the magic word or a missing application enters the bootloader */
		#define BOOT_KEY_CLOCK	0
		#define BOOT_KEY_INIT()
		#define BOOT_KEY_PRESSED() 0
	#endif

#elif defined TARGET_MAPLE_MINI
	#define LED1_CLOCK		RCC_APB2ENR_IOPBEN
	#define LED1_BIT_0		//CLEAR_BIT(GPIOB->CRL, GPIO_CRL_CNF1_0)
	#define LED1_BIT_1		//CLEAR_BIT(GPIOB->CRL, GPIO_CRL_CNF1_1)
	#define LED1_MODE		SET_BIT(GPIOB->CRL, GPIO_CRL_MODE1)
	#define LED1_ON			WRITE_REG(GPIOB->BSRR, GPIO_BSRR_BS1)
	#define LED1_OFF		WRITE_REG(GPIOB->BRR, GPIO_BRR_BR1)
	
	#define DISC_CLOCK		RCC_APB2ENR_IOPBEN
	#define DISC_BIT_0		SET_BIT(GPIOB->CRH, GPIO_CRH_CNF9_0 | GPIO_CRH_MODE9)
	#define DISC_BIT_1		//CLEAR_BIT(GPIOB->CRH, GPIO_CRH_CNF9_1)
	#define DISC_MODE
	#define DISC_HIGH		WRITE_REG(GPIOB->BSRR, GPIO_BSRR_BS9)
	#define DISC_LOW		WRITE_REG(GPIOB->BRR, GPIO_BRR_BR9)

	// Enable the internal pull-down on PB2 pin. By default, PB2
	// is in FLOATING input mode.
	#define PB2_PULLDOWN

#elif defined TARGET_GENERIC_F103_PC13
	#define LED1_CLOCK		RCC_APB2ENR_IOPCEN
	#define LED1_BIT_0		SET_BIT(GPIOC->CRH, GPIO_CRH_CNF13_0 | GPIO_CRH_MODE13)
	#define LED1_BIT_1		//CLEAR_BIT(GPIOC->CRH, GPIO_CRH_CNF13_1)
	#define LED1_MODE
	#define LED1_OFF		WRITE_REG(GPIOC->BSRR, GPIO_BSRR_BS13)
	#define LED1_ON			WRITE_REG(GPIOC->BRR, GPIO_BRR_BR13)

	//Second LED feature is not currently used.
	#define LED2_CLOCK		0 //RCC_APB2ENR_IOPBEN
	#define LED2_BIT_0		//CLEAR_BIT(GPIOB->CRL, GPIO_CRL_CNF1_0)
	#define LED2_BIT_1		//CLEAR_BIT(GPIOB->CRL, GPIO_CRL_CNF1_1)
	#define LED2_MODE		//SET_BIT(G1PIOB->CRL, GPIO_CRL_MODE1)
	#define LED2_ON			//WRITE_REG(GPIOB->BSRR, GPIO_BSRR_BS1)
	#define LED2_OFF		//WRITE_REG(GPIOB->BRR, GPIO_BRR_BR1)

	//#define PB2_PULLDOWN

#elif defined TARGET_GENERIC_F103_PD2
	#define LED1_CLOCK		RCC_APB2ENR_IOPDEN
	#define LED1_BIT_0		SET_BIT(GPIOD->CRL, GPIO_CRL_CNF2_0 | GPIO_CRL_MODE2)
	#define LED1_BIT_1		//CLEAR_BIT(GPIOD->CRL, GPIO_CRL_CNF2_1)
	#define LED1_MODE
	#define LED1_OFF		WRITE_REG(GPIOD->BSRR, GPIO_BSRR_BS2)
	#define LED1_ON			WRITE_REG(GPIOD->BRR, GPIO_BRR_BR2)

#elif defined TARGET_GENERIC_F103_PD1
	#define LED1_CLOCK		RCC_APB2ENR_IOPDEN
	#define LED1_BIT_0		SET_BIT(GPIOD->CRL, GPIO_CRL_CNF1_0 | GPIO_CRL_MODE1)
	#define LED1_BIT_1		//CLEAR_BIT(GPIOD->CRL, GPIO_CRL_CNF1_1)
	#define LED1_MODE
	#define LED1_OFF		WRITE_REG(GPIOD->BSRR, GPIO_BSRR_BS1)
	#define LED1_ON			WRITE_REG(GPIOD->BRR, GPIO_BRR_BR1)

#elif defined TARGET_GENERIC_F103_PA1
	#define LED1_CLOCK		RCC_APB2ENR_IOPAEN
	#define LED1_BIT_0		SET_BIT(GPIOA->CRL, GPIO_CRL_CNF1_0 | GPIO_CRL_MODE1)
	#define LED1_BIT_1		//CLEAR_BIT(GPIOA->CRL, GPIO_CRL_CNF1_1)
	#define LED1_MODE
	#define LED1_OFF		WRITE_REG(GPIOA->BSRR, GPIO_BSRR_BS1)
	#define LED1_ON			WRITE_REG(GPIOA->BRR, GPIO_BRR_BR1)

#elif defined TARGET_GENERIC_F103_PB9
	#define LED1_CLOCK		RCC_APB2ENR_IOPBEN
	#define LED1_BIT_0		SET_BIT(GPIOB->CRH, GPIO_CRH_CNF9_0 | GPIO_CRH_MODE9)
	#define LED1_BIT_1		//CLEAR_BIT(GPIOB->CRH, GPIO_CRH_CNF9_1)
	#define LED1_MODE
	#define LED1_OFF		WRITE_REG(GPIOB->BSRR, GPIO_BSRR_BS9)
	#define LED1_ON			WRITE_REG(GPIOB->BRR, GPIO_BRR_BR9)

#elif defined TARGET_GENERIC_F103_PE2
	#define LED1_CLOCK		RCC_APB2ENR_IOPEEN
	#define LED1_BIT_0		SET_BIT(GPIOE->CRL, GPIO_CRL_CNF2_0 | GPIO_CRL_MODE2)
	#define LED1_BIT_1		//CLEAR_BIT(GPIOE->CRL, GPIO_CRL_CNF2_1)
	#define LED1_MODE
	#define LED1_OFF		WRITE_REG(GPIOE->BSRR, GPIO_BSRR_BS2)
	#define LED1_ON			WRITE_REG(GPIOE->BRR, GPIO_BRR_BR2)

#elif defined TARGET_GENERIC_F103_PA9
	#define LED1_CLOCK		RCC_APB2ENR_IOPAEN
	#define LED1_BIT_0		SET_BIT(GPIOA->CRH, GPIO_CRH_CNF9_0 | GPIO_CRH_MODE9)
	#define LED1_BIT_1		//CLEAR_BIT(GPIOA->CRH, GPIO_CRH_CNF9_1)
	#define LED1_MODE
	#define LED1_OFF		WRITE_REG(GPIOA->BSRR, GPIO_BSRR_BS9)
	#define LED1_ON			WRITE_REG(GPIOA->BRR, GPIO_BRR_BR9)

#elif defined TARGET_GENERIC_F103_PE5
	#define LED1_CLOCK		RCC_APB2ENR_IOPEEN
	#define LED1_BIT_0		SET_BIT(GPIOE->CRL, GPIO_CRL_CNF5_0 | GPIO_CRL_MODE5)
	#define LED1_BIT_1		//CLEAR_BIT(GPIOE->CRL, GPIO_CRL_CNF5_1)
	#define LED1_MODE
	#define LED1_OFF		WRITE_REG(GPIOE->BSRR, GPIO_BSRR_BS5)
	#define LED1_ON			WRITE_REG(GPIOE->BRR, GPIO_BRR_BR5)

#elif defined TARGET_GENERIC_F103_PB7
	#define LED1_CLOCK		RCC_APB2ENR_IOPBEN
	#define LED1_BIT_0		SET_BIT(GPIOB->CRL, GPIO_CRL_CNF7_0 | GPIO_CRL_MODE7)
	#define LED1_BIT_1		//CLEAR_BIT(GPIOB->CRL, GPIO_CRL_CNF7_1)
	#define LED1_MODE
	#define LED1_OFF		WRITE_REG(GPIOB->BSRR, GPIO_BSRR_BS7)
	#define LED1_ON			WRITE_REG(GPIOB->BRR, GPIO_BRR_BR7)

#elif defined TARGET_GENERIC_F103_PB0
	#define LED1_CLOCK		RCC_APB2ENR_IOPBEN
	#define LED1_BIT_0		SET_BIT(GPIOB->CRL, GPIO_CRL_CNF0_0 | GPIO_CRL_MODE0)
	#define LED1_BIT_1		//CLEAR_BIT(GPIOB->CRL, GPIO_CRL_CNF0_1)
	#define LED1_MODE
	#define LED1_OFF		WRITE_REG(GPIOB->BSRR, GPIO_BSRR_BS0)
	#define LED1_ON			WRITE_REG(GPIOB->BRR, GPIO_BRR_BR0)

#elif defined TARGET_GENERIC_F103_PB12
	#define LED1_CLOCK		RCC_APB2ENR_IOPBEN
	#define LED1_BIT_0		SET_BIT(GPIOB->CRH, GPIO_CRH_CNF12_0 | GPIO_CRH_MODE12)
	#define LED1_BIT_1		//CLEAR_BIT(GPIOB->CRH, GPIO_CRH_CNF12_1)
	#define LED1_MODE
	#define LED1_OFF		WRITE_REG(GPIOB->BSRR, GPIO_BSRR_BS12)
	#define LED1_ON			WRITE_REG(GPIOB->BRR, GPIO_BRR_BR12)

#elif defined TARGET_MINI_STM32V3	
  #define LED1_CLOCK		(RCC->APB2ENR |= RCC_APB2ENR_IOPAEN)
	#define LED1_BIT_0		(GPIOA->CRL &= ~GPIO_CRL_CNF2_0)
	#define LED1_BIT_1		(GPIOA->CRL &= ~GPIO_CRL_CNF2_1)
	#define LED1_MODE			(GPIOA->CRL |= GPIO_CRL_MODE2)
	#define LED1_ON				(GPIOA->BSRR = GPIO_BSRR_BS2)
	#define LED1_OFF			(GPIOA->BRR	= GPIO_BRR_BR2)
  
  
	#define DISC_CLOCK		RCC_APB2ENR_IOPDEN
	#define DISC_BIT_0		SET_BIT(GPIOD->CRL, GPIO_CRL_CNF2_0 | GPIO_CRL_MODE2)
	#define DISC_BIT_1		//CLEAR_BIT(GPIOD->CRL, GPIO_CRL_CNF2_1)
	#define DISC_MODE
	#define DISC_HIGH		WRITE_REG(GPIOD->BSRR, GPIO_BSRR_BS2)
	#define DISC_LOW		WRITE_REG(GPIOD->BRR, GPIO_BRR_BR2)
  
#else
	#error "No config for this target"
#endif

#ifndef LED1_CLOCK
#define LED1_CLOCK			0
#endif
#ifndef LED1_BIT_0
#define LED1_BIT_0
#endif
#ifndef LED1_BIT_1
#define LED1_BIT_1
#endif
#ifndef LED1_MODE
#define LED1_MODE
#endif
#ifndef LED1_ON
#define LED1_ON
#endif
#ifndef LED1_OFF
#define LED1_OFF
#endif

#ifndef LED2_CLOCK
#define LED2_CLOCK			0
#endif
#ifndef LED2_BIT_0
#define LED2_BIT_0
#endif
#ifndef LED2_BIT_1
#define LED2_BIT_1
#endif
#ifndef LED2_MODE
#define LED2_MODE
#endif
#ifndef LED2_ON
#define LED2_ON
#endif
#ifndef LED2_OFF
#define LED2_OFF
#endif

#ifndef DISC_CLOCK
#define DISC_CLOCK			0
#endif
#ifndef DISC_BIT_0
#define DISC_BIT_0
#endif
#ifndef DISC_BIT_1
#define DISC_BIT_1
#endif
#ifndef DISC_MODE
#define DISC_MODE
#endif
#ifndef DISC_LOW
#define DISC_LOW
#endif
#ifndef DISC_HIGH
#define DISC_HIGH
#endif

/* Defaults for the boards above: PB2 (BOOT1) high = enter the bootloader */
#ifndef BOOT_KEY_CLOCK
#define BOOT_KEY_CLOCK			RCC_APB2ENR_IOPBEN
#endif
#ifndef BOOT_KEY_PRESSED
#define BOOT_KEY_PRESSED()		(READ_BIT(GPIOB->IDR, GPIO_IDR_IDR2) != 0)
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
#define BOOT_MAGIC_DR_(n)		(BKP->DR##n)
#define BOOT_MAGIC_DR(n)		BOOT_MAGIC_DR_(n)

#endif
