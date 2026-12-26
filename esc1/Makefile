# Bare-metal programs for the B-G431B-ESC1 motor controller. Run from the repo root:
#
#   make -C esc1               build every program
#   make -C esc1 flash-blink   blink the LED (USB only)
#   make -C esc1 flash-spin    slow open-loop spin
#   make -C esc1 flash-encoder print the shaft angle (motor off)
#   make -C esc1 flash-speed   hold the speed set by the blue knob
#   make -C esc1 flash-can    CAN wiring test (motor off), with 'make flash-can' on the Nucleo
#   make -C esc1 flash-drive  follow the speed sent over CAN, with 'make flash-drive' on the Nucleo
#   make -C esc1 flash-current test the current sensors (motor holds three positions)
#   make -C esc1 monitor       show what the ESC1 prints (Ctrl-A Ctrl-X quits)
#   make -C esc1 check         PC tests, style, format and cppcheck
#   make -C esc1 clean

BUILD   := build
CROSS   ?= arm-none-eabi-
CC      := $(CROSS)gcc
HOST_CC ?= gcc

DEVICE_DIR := ../lib/cmsis-device-g4
CORE_DIR   := ../lib/cmsis-core
LDSCRIPT   := STM32G431CBUx_FLASH.ld

vpath %.c . ../src $(DEVICE_DIR)/Source/Templates
vpath %.s $(DEVICE_DIR)/Source/Templates/gcc

COMMON := board.o clock.o system_stm32g4xx.o startup_stm32g431xx.o
BLINK  := $(addprefix $(BUILD)/,blink.o $(COMMON))
SPIN   := $(addprefix $(BUILD)/,spin.o openloop.o phase.o run_switch.o $(COMMON))
ENCODER := $(addprefix $(BUILD)/,encoder.o as5600.o i2c.o serial.o $(COMMON))
SPEED  := $(addprefix $(BUILD)/,speed.o controller.o current_loop.o current_sense.o \
          current_adc.o phase.o run_switch.o as5600.o i2c.o serial.o \
          $(COMMON))
CANTEST := $(addprefix $(BUILD)/,can_test.o can.o can_link.o serial.o $(COMMON))
DRIVE  := $(addprefix $(BUILD)/,drive.o speed_link.o can.o controller.o current_loop.o current_sense.o \
          current_adc.o phase.o run_switch.o \
          as5600.o i2c.o serial.o $(COMMON))
CURRENT := $(addprefix $(BUILD)/,current.o current_test.o current_sense.o current_adc.o phase.o \
           run_switch.o serial.o $(COMMON))
OWN    := $(wildcard *.c *.h tests/*.c)

MCU     := -mcpu=cortex-m4 -mthumb -mfpu=fpv4-sp-d16 -mfloat-abi=hard
DEFS    := -DSTM32G431xx
INCS    := -I. -I../src -isystem $(DEVICE_DIR)/Include -isystem $(CORE_DIR)/CMSIS/Core/Include
WARN    := -Wall -Wextra -Wshadow -Wdouble-promotion -Wundef -Wconversion -Wsign-conversion \
           -Wstrict-prototypes
CFLAGS  := $(MCU) $(DEFS) $(INCS) -O2 -g3 -std=c11 $(WARN) \
           -ffunction-sections -fdata-sections -fno-common -MMD -MP
# ST's startup file replaces crt0, which would drag in file I/O. Its call to
# __libc_init_array still needs _init, from crti.o and crtn.o.
CRT     := $(foreach f,crti.o crtn.o,$(shell $(CC) $(MCU) -print-file-name=$(f)))
LDFLAGS := $(MCU) -T$(LDSCRIPT) --specs=nano.specs --specs=nosys.specs \
           -nostartfiles -Wl,--gc-sections -Wl,--print-memory-usage -Wl,--no-warn-rwx-segments

.PHONY: all flash-blink flash-spin flash-encoder flash-speed flash-can flash-drive flash-current monitor test check format clean

all: $(BUILD)/blink.elf $(BUILD)/spin.elf $(BUILD)/encoder.elf $(BUILD)/speed.elf \
     $(BUILD)/can_test.elf $(BUILD)/drive.elf $(BUILD)/current.elf

$(BUILD):
	mkdir -p $@

$(BUILD)/%.o: %.c | $(BUILD)
	$(CC) $(CFLAGS) -c $< -o $@

$(BUILD)/%.o: %.s | $(BUILD)
	$(CC) $(MCU) -x assembler-with-cpp -c $< -o $@

$(BUILD)/blink.elf: $(BLINK) $(LDSCRIPT)
	$(CC) $(BLINK) $(CRT) $(LDFLAGS) -lm -o $@

$(BUILD)/spin.elf: $(SPIN) $(LDSCRIPT)
	$(CC) $(SPIN) $(CRT) $(LDFLAGS) -lm -o $@

$(BUILD)/encoder.elf: $(ENCODER) $(LDSCRIPT)
	$(CC) $(ENCODER) $(CRT) $(LDFLAGS) -lm -o $@

$(BUILD)/speed.elf: $(SPEED) $(LDSCRIPT)
	$(CC) $(SPEED) $(CRT) $(LDFLAGS) -lm -o $@

$(BUILD)/can_test.elf: $(CANTEST) $(LDSCRIPT)
	$(CC) $(CANTEST) $(CRT) $(LDFLAGS) -lm -o $@

flash-blink flash-spin flash-encoder flash-speed: flash-%: $(BUILD)/%.elf
	tools/flash.sh $<

$(BUILD)/drive.elf: $(DRIVE) $(LDSCRIPT)
	$(CC) $(DRIVE) $(CRT) $(LDFLAGS) -lm -o $@

$(BUILD)/current.elf: $(CURRENT) $(LDSCRIPT)
	$(CC) $(CURRENT) $(CRT) $(LDFLAGS) -lm -o $@

flash-current: $(BUILD)/current.elf
	tools/flash.sh $<

flash-can: $(BUILD)/can_test.elf
	tools/flash.sh $<

flash-drive: $(BUILD)/drive.elf
	tools/flash.sh $<

monitor:
	picocom -b 115200 $(firstword $(wildcard /dev/serial/by-id/*STM32_STLink* /dev/serial/by-id/*ST-LINK_V2* /dev/serial/by-id/*STLINK_V2*))

test: | $(BUILD)
	$(HOST_CC) -std=c11 -O2 -g $(WARN) -Werror -fsanitize=address,undefined \
	  tests/test_logic.c openloop.c phase.c run_switch.c -lm -o $(BUILD)/test_logic
	$(BUILD)/test_logic
	$(HOST_CC) -std=c11 -O2 -g $(WARN) -Werror -fsanitize=address,undefined \
	  tests/test_as5600.c as5600.c -o $(BUILD)/test_as5600
	$(BUILD)/test_as5600
	$(HOST_CC) -std=c11 -O2 -g $(WARN) -Werror -fsanitize=address,undefined \
	  tests/test_controller.c controller.c current_loop.c current_sense.c phase.c as5600.c -lm -o $(BUILD)/test_controller
	$(BUILD)/test_controller
	$(HOST_CC) -std=c11 -O2 -g $(WARN) -Werror -fsanitize=address,undefined \
	  tests/test_can_link.c ../src/can_link.c -o $(BUILD)/test_can_link
	$(BUILD)/test_can_link
	$(HOST_CC) -std=c11 -O2 -g $(WARN) -Werror -fsanitize=address,undefined -I../src \
	  tests/test_speed_link.c ../src/speed_link.c run_switch.c -o $(BUILD)/test_speed_link
	$(BUILD)/test_speed_link
	$(HOST_CC) -std=c11 -O2 -g $(WARN) -Werror -fsanitize=address,undefined \
	  tests/test_current.c current_test.c current_sense.c phase.c -lm -o $(BUILD)/test_current
	$(BUILD)/test_current

check: all test
	python3 tools/check_style.py $(OWN)
	clang-format --dry-run --Werror $(OWN)
	cppcheck --quiet --error-exitcode=1 --std=c11 --platform=arm32-wchar_t4 \
	  --enable=warning,style,performance,portability --suppress=missingIncludeSystem \
	  --suppress='*:../lib/*' --suppress=checkersReport $(DEFS) -I. -I../src $(wildcard *.c)

format:
	clang-format -i $(OWN)

clean:
	rm -rf $(BUILD)

-include $(wildcard $(BUILD)/*.d)
