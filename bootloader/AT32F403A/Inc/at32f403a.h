/*
* STM32 HID Bootloader - USB HID bootloader, AT32F403A port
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
* The registers the bootloader uses, with the addresses of the AT32F403A reference manual (the same
* as in the SVD of the Keil.AT32F4xx_DFP). The full CMSIS header of the chip has 800 KB, this one
* has the 60 lines that are needed.
*/
#ifndef AT32F403A_H_
#define AT32F403A_H_
#include <stdint.h>
/* Cortex-M4 core configuration for core_cm4.h, the FPU is not used */
#define __CM4_REV		0x0001
#define __MPU_PRESENT		1
#define __NVIC_PRIO_BITS	4
#define __Vendor_SysTickConfig	0
#define __FPU_PRESENT		0
typedef enum IRQn {
	NonMaskableInt_IRQn = -14,
	HardFault_IRQn = -13,
	MemoryManagement_IRQn = -12,
	BusFault_IRQn = -11,
	UsageFault_IRQn = -10,
	SVCall_IRQn = -5,
	DebugMonitor_IRQn = -4,
	PendSV_IRQn = -2,
	SysTick_IRQn = -1,
	/* USB Device low priority interrupt, shared with the CAN1 RX0 */
	USB_LP_CAN1_RX0_IRQn = 20
} IRQn_Type;
#include "core_cm4.h"
#define SRAM_BASE		0x20000000UL
#define FLASH_BASE		0x08000000UL
#define SET_BIT(REG, BIT)	((REG) |= (BIT))
#define CLEAR_BIT(REG, BIT)	((REG) &= ~(BIT))
#define READ_BIT(REG, BIT)	((REG) & (BIT))
#define WRITE_REG(REG, VAL)	((REG) = (VAL))
#define READ_REG(REG)		((REG))
#define MODIFY_REG(REG, CLEARMASK, SETMASK) \
	WRITE_REG((REG), (((READ_REG(REG)) & (~(CLEARMASK))) | (SETMASK)))
#define REG32(addr)		(*(volatile uint32_t *) (addr))
/* Reset and clock control */
#define RCC_APB2EN		REG32(0x40021018UL)
#define RCC_APB1EN		REG32(0x4002101CUL)
#define RCC_MISC		REG32(0x40021030UL)
#define RCC_MISC2		REG32(0x40021054UL)
#define RCC_APB2EN_GPIOAEN	0x00000004UL
#define RCC_APB2EN_GPIOBEN	0x00000008UL
#define RCC_APB2EN_GPIOCEN	0x00000010UL
#define RCC_APB2EN_GPIODEN	0x00000020UL
#define RCC_APB2EN_ACCEN	0x00400000UL
#define RCC_APB1EN_USBEN	0x00800000UL
#define RCC_APB1EN_BKPEN	0x08000000UL
#define RCC_APB1EN_PWREN	0x10000000UL
/* The 8 MHz internal clock (HICK) as 48 MHz clock of the system and of the USB */
#define RCC_MISC_HSI_DIV_EN	0x02000000UL
#define RCC_MISC2_HSI_FOR_USB	0x00000100UL
#define RCC_MISC2_HSI_SYS_CTRL	0x00000200UL
/* Auto clock calibration: trims the HICK against the start of frame packets of the USB */
#define ACC_CTRL1		REG32(0x40015804UL)
#define ACC_CTRL1_CALON		0x0001UL
#define ACC_CTRL1_ENTRIM	0x0002UL
/* GPIO, the registers are those of the STM32F1: two config words of 4 bits per pin */
typedef struct {
	volatile uint32_t CTRLL;
	volatile uint32_t CTRLH;
	volatile uint32_t IPTDT;
	volatile uint32_t OPTDT;
	volatile uint32_t BSRE;
	volatile uint32_t BRE;
} GPIO_Type;
#define GPIOA			((GPIO_Type *) 0x40010800UL)
#define GPIOB			((GPIO_Type *) 0x40010C00UL)
#define GPIOC			((GPIO_Type *) 0x40011000UL)
#define GPIOD			((GPIO_Type *) 0x40011400UL)
/* Power control: backup domain write access, backup registers DT1..DT10 at 0x04 + 4 * (n - 1) */
#define PWR_CTRL		REG32(0x40007000UL)
#define PWR_CTRL_DBP		0x00000100UL
#define BKP_DT(n)		REG32(0x40006C00UL + 4UL * (n))
/* Flash controller, bank 1 (the first 512 KB) */
#define FLASH_FCKEY		REG32(0x40022004UL)
#define FLASH_STS		REG32(0x4002200CUL)
#define FLASH_CTRL		REG32(0x40022010UL)
#define FLASH_ADDR		REG32(0x40022014UL)
#define FLASH_KEY1		0x45670123UL
#define FLASH_KEY2		0xCDEF89ABUL
#define FLASH_STS_BSY		0x00000001UL
#define FLASH_CTRL_PRGM		0x00000001UL
#define FLASH_CTRL_PGERS	0x00000002UL
#define FLASH_CTRL_STRT		0x00000040UL
#define FLASH_CTRL_LCK		0x00000080UL
#endif /* AT32F403A_H_ */
