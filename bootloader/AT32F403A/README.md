# AT32F403A port

USB HID bootloader for the Artery AT32F403A, 2 KB, derived from the `F1` directory.

- There is no crystal: the 8 MHz internal clock (HICK) runs at 48 MHz as system clock and as USB clock,
  the ACC trims it against the start of frame packets of the host.
- The D+ pull-up is inside the chip (`USB_SOFEN`, offset 0x60 of the USB registers).
- The Flash pages have 2 KB, so the application starts at 0x0800 like on the STM32F103 medium density
  devices with the 1 KB pages. The host program (`cli`) sends 1 KB blocks: the bootloader writes the
  half page that is left when the host asks for the reboot.
- The bootloader programs the first 512 KB of the Flash (bank 1) only.
- The registers it uses are in `Inc/at32f403a.h`, not the 800 KB CMSIS header of the chip.

```
make board BOARD_CONFIG=Boards/tridrive.h
```
