# USB HID bootloader for the AT32F403A (Artery), 2 KB so that the application starts on the second
# 2 KB page of the Flash. There is no crystal: the system and the USB run on the internal clock.
#
#   make board BOARD_CONFIG=Boards/tridrive.h
#
# BOARD_CONFIG is a header of BOOT_* macros, see Inc/config.h.
TARGET = hid_bootloader
LINKER_SCRIPT = AT32F403A.ld
VECTOR_TABLE_OFFSET = 0x0000
# The Flash pages of the AT32F403A have 2 kB
PAGE_SIZE = 2048
BIN_LIMIT = 2048
# SRAM_END of Src/main.c, the first word of the vector table of the image
SRAM_END_WORD = 20018000
C_SRCS = Src/main.c Src/usb.c Src/hid.c Src/led.c Src/flash.c
# Be silent per default, but 'make V=1' will show all compiler calls.
V?=0
ifeq ($(V),0)
Q	:= @
endif
BUILD_DIR ?= build
BOARD_CONFIG ?=
INCLUDE_DIRS += -I Inc
INCLUDE_DIRS += -isystem CMSIS/Include
OBJS = $(addprefix $(BUILD_DIR)/,$(notdir $(C_SRCS:.c=.o)))
vpath %.c $(sort $(dir $(C_SRCS)))
CFLAGS += -mcpu=cortex-m4 -mthumb -mfloat-abi=soft -Wall -Os
# -flto saves ~70 bytes, the bootloader has to fit in 2 KB
CFLAGS += -flto
CFLAGS += -std=gnu99
CFLAGS += -fno-common -static
# no calls of memset / memcpy: the C library is not linked in and a loop must stay a loop
CFLAGS += -fno-tree-loop-distribute-patterns
CFLAGS += -specs=nano.specs -specs=nosys.specs
CFLAGS += -Wextra -Wshadow -Wno-unused-variable -Wimplicit-function-declaration
CFLAGS += -Wredundant-decls -Wstrict-prototypes -Wmissing-prototypes
CFLAGS += $(INCLUDE_DIRS)
CFLAGS += -DVECTOR_TABLE_OFFSET=$(VECTOR_TABLE_OFFSET)
CFLAGS += -nostdlib
CFLAGS += -DBOOT_BOARD_CONFIG=\"$(abspath $(BOARD_CONFIG))\"
CFLAGS += -DPAGE_SIZE=$(PAGE_SIZE)
LDFLAGS += -Wl,-Map=$(BUILD_DIR)/$(TARGET).map,--cref
LDFLAGS += -Wl,--gc-sections
LDFLAGS += -Wl,--print-memory-usage
LDFLAGS += -Wl,--no-wchar-size-warning
LDFLAGS += -nostdlib
LDFLAGS += -T$(LINKER_SCRIPT)
PREFIX	?= arm-none-eabi-
CC = $(PREFIX)gcc
OBJDUMP = $(PREFIX)objdump
OBJCOPY = $(PREFIX)objcopy
SIZE = $(PREFIX)size
ECHO = @echo
.PHONY: board all clean check_board check_size gccversion info size
all: board
board: clean gccversion check_board $(BUILD_DIR)/$(TARGET).bin info size check_size
check_board:
	$(Q)test -n "$(BOARD_CONFIG)" || { echo "usage: make board BOARD_CONFIG=path/to/board.h"; exit 1; }
	$(Q)test -f "$(BOARD_CONFIG)" || { echo "$(BOARD_CONFIG): no such file"; exit 1; }
check_size:
	$(Q)v=$$(od -An -tx4 -N4 $(BUILD_DIR)/$(TARGET).bin | tr -d ' '); \
	if [ "$$v" != "$(SRAM_END_WORD)" ]; then echo "ERROR: $(TARGET).bin does not start with the vector table (first word $$v)"; exit 1; fi
	$(Q)s=$$(stat -c %s $(BUILD_DIR)/$(TARGET).bin); \
	if [ $$s -gt $(BIN_LIMIT) ]; then echo "ERROR: $(TARGET).bin is $$s bytes, limit is $(BIN_LIMIT)"; exit 1; \
	else echo "OK: $(TARGET).bin is $$s bytes (limit $(BIN_LIMIT))"; fi
$(BUILD_DIR)/$(TARGET).elf: $(OBJS)
	$(ECHO) "LD      $@"
	$(Q)$(CC) $(LDFLAGS) $(CFLAGS) $(OBJS) -o "$@"
.SECONDARY: $(OBJS)
$(BUILD_DIR)/%.o: %.c Makefile | $(BUILD_DIR)
	$(ECHO) "CC      $<"
	$(Q)$(CC) $(CFLAGS) -c "$<" -o "$@"
$(BUILD_DIR)/$(TARGET).bin: $(BUILD_DIR)/$(TARGET).elf
	$(ECHO) "GENBIN  $@"
	$(Q)$(OBJCOPY) -O binary $< $@
gccversion:
	@$(CC) --version
info: $(BUILD_DIR)/$(TARGET).elf
	$(ECHO) "INFO    $<"
	$(Q)$(OBJDUMP) -x -S $(BUILD_DIR)/$(TARGET).elf > $(BUILD_DIR)/$(TARGET).lst
	$(Q)$(OBJDUMP) -D $(BUILD_DIR)/$(TARGET).elf > $(BUILD_DIR)/$(TARGET).dis
	$(Q)$(SIZE) $(BUILD_DIR)/$(TARGET).elf > $(BUILD_DIR)/$(TARGET).size
size: $(BUILD_DIR)/$(TARGET).elf
	$(ECHO) "SIZE    $<"
	$(Q)$(SIZE) $(BUILD_DIR)/$(TARGET).elf
$(BUILD_DIR):
	$(ECHO) "MKDIR   $@"
	$(Q)mkdir -p $@
clean:
	$(ECHO) "CLEAN"
	$(Q)rm -rf $(BUILD_DIR)
