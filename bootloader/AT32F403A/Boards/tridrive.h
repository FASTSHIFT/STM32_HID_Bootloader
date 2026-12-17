/*
 * TriDrive REV C (AT32F403ACGU7, no crystal)
 *
 *   status LED : PB9, high = on
 *   boot key   : KEY1 on PB13 to GND, low = pressed, internal pull-up
 *   USB D+     : pull-up inside the chip
 *   request    : the application writes 0x424C to BKP_DT4 and resets
 */
#ifndef BOARD_TRIDRIVE_H
#define BOARD_TRIDRIVE_H
#define BOOT_LED_PORT		B
#define BOOT_LED_PIN		9
#define BOOT_LED_ACTIVE		1
#define BOOT_KEY_PORT		B
#define BOOT_KEY_PIN		13
#define BOOT_KEY_ACTIVE		0
#define BOOT_KEY_PULL		BOOT_PULL_UP
#define BOOT_MAGIC_BKP_DR	4
#define BOOT_MAGIC_VALUE	0x424C
#endif
