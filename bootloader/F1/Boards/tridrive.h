/*
 * TriDrive (STM32F103T8U6, 8 MHz crystal)
 *
 *   status LED : PB5, high = on
 *   boot key   : KEY1 on PB2 to GND, low = pressed, internal pull-up
 *   USB D+     : fixed 1.5 kOhm pull-up to 3V3, no disconnect control
 *   request    : the application writes 0x424C to BKP_DR4 and resets
 */
#ifndef BOARD_TRIDRIVE_H
#define BOARD_TRIDRIVE_H

#define BOOT_LED_PORT		B
#define BOOT_LED_PIN		5
#define BOOT_LED_ACTIVE		1

#define BOOT_KEY_PORT		B
#define BOOT_KEY_PIN		2
#define BOOT_KEY_ACTIVE		0
#define BOOT_KEY_PULL		BOOT_PULL_UP

#define BOOT_MAGIC_BKP_DR	4
#define BOOT_MAGIC_VALUE	0x424C

#endif
