# STM32G474RE bare-metal firmware.
#
#   make                 build build/firmware.elf, .bin and .hex
#   make flash           program over ST-LINK (STM32_Programmer_CLI)
#   make flash-can       CAN wiring test, with 'make -C esc1 flash-can' on the ESC1
#   make flash-drive     set the motor speed over CAN, with 'make -C esc1 flash-drive'
#   make size            section sizes
#   make format          clang-format every source file in place
#   make format-check    fail if any file needs formatting (used by CI)
#   make tidy            clang-tidy on src/ (config in .clang-tidy)
#   make cppcheck        cppcheck on src/
#   make lint            both of the above
#   make compile_commands.json   compile database for clangd
#   make clean
#
# Override any variable on the command line, e.g. `make OPT=-O2`.

TARGET   := firmware
BUILD    := build
OPT      ?= -Og

CROSS    ?= arm-none-eabi-
CC       := $(CROSS)gcc
OBJCOPY  := $(CROSS)objcopy
SIZE     := $(CROSS)size
PROGRAMMER ?= STM32_Programmer_CLI
CLANG_FORMAT ?= clang-format
CLANG_TIDY   ?= clang-tidy
CPPCHECK     ?= cppcheck

DEVICE_DIR := lib/cmsis-device-g4
CORE_DIR   := lib/cmsis-core

# Our sources, plus ST's startup and SystemInit templates.
SRCS := $(wildcard src/*.c) \
        $(DEVICE_DIR)/Source/Templates/system_stm32g4xx.c
ASMS := $(DEVICE_DIR)/Source/Templates/gcc/startup_stm32g474xx.s
LDSCRIPT := linker/STM32G474RETx_FLASH.ld

# Files we own and keep formatted. Vendor code under lib/ is left alone.
FORMAT_FILES := $(wildcard src/*.c src/*.h apps/*.c)
LINT_SRCS    := $(wildcard src/*.c apps/*.c)

MCU     := -mcpu=cortex-m4 -mthumb -mfpu=fpv4-sp-d16 -mfloat-abi=hard
DEFS    := -DSTM32G474xx
INCS    := -Isrc -I$(DEVICE_DIR)/Include -I$(CORE_DIR)/CMSIS/Core/Include
WARN    := -Wall -Wextra -Wshadow -Wdouble-promotion -Wundef

CFLAGS  := $(MCU) $(DEFS) $(INCS) $(OPT) -g3 -std=c11 $(WARN) \
           -ffunction-sections -fdata-sections -fno-common -MMD -MP
ASFLAGS := $(MCU) -x assembler-with-cpp -MMD -MP
LDFLAGS := $(MCU) -T$(LDSCRIPT) --specs=nano.specs --specs=nosys.specs \
           -Wl,--gc-sections -Wl,-Map=$(BUILD)/$(TARGET).map \
           -Wl,--print-memory-usage -Wl,--no-warn-rwx-segments

OBJS := $(addprefix $(BUILD)/,$(SRCS:.c=.o) $(ASMS:.s=.o))

.PHONY: all flash flash-can flash-drive size format format-check tidy cppcheck lint clean

all: $(BUILD)/$(TARGET).elf $(BUILD)/$(TARGET).bin $(BUILD)/$(TARGET).hex

$(DEVICE_DIR)/Include/stm32g4xx.h $(CORE_DIR)/CMSIS/Core/Include/core_cm4.h:
	@echo "CMSIS headers missing: run 'git submodule update --init'" >&2
	@false

$(BUILD)/%.o: %.c | $(DEVICE_DIR)/Include/stm32g4xx.h $(CORE_DIR)/CMSIS/Core/Include/core_cm4.h
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -c $< -o $@

$(BUILD)/%.o: %.s
	@mkdir -p $(dir $@)
	$(CC) $(ASFLAGS) -c $< -o $@

$(BUILD)/$(TARGET).elf: $(OBJS) $(LDSCRIPT)
	$(CC) $(OBJS) $(LDFLAGS) -o $@
	$(SIZE) $@

$(BUILD)/%.bin: $(BUILD)/%.elf
	$(OBJCOPY) -O binary $< $@

$(BUILD)/%.hex: $(BUILD)/%.elf
	$(OBJCOPY) -O ihex $< $@

flash: $(BUILD)/$(TARGET).elf
	$(PROGRAMMER) -c port=SWD -w $< -v -rst

# Test programs in apps/ replace main.c and share the drivers in src/.
$(BUILD)/can_test.elf $(BUILD)/drive.elf: $(BUILD)/%.elf: $(BUILD)/apps/%.o $(filter-out $(BUILD)/src/main.o,$(OBJS)) $(LDSCRIPT)
	$(CC) $(filter %.o,$^) $(LDFLAGS) -o $@

flash-can: $(BUILD)/can_test.elf
	esc1/tools/flash.sh $< nucleo

flash-drive: $(BUILD)/drive.elf
	esc1/tools/flash.sh $< nucleo

size: $(BUILD)/$(TARGET).elf
	$(SIZE) -A $<

format:
	$(CLANG_FORMAT) -i $(FORMAT_FILES)

format-check:
	$(CLANG_FORMAT) --dry-run --Werror $(FORMAT_FILES)

# clang-tidy parses with clang, so tell it the target and where the
# toolchain's newlib headers are. Distro toolchains (CI) report an empty
# sysroot, hence the fallback.
NEWLIB_INC ?= $(firstword $(wildcard $(shell $(CC) -print-sysroot 2>/dev/null)/include) \
                          /usr/lib/arm-none-eabi/include)
TIDY_FLAGS := --target=arm-none-eabi $(MCU) $(DEFS) $(INCS) -isystem $(NEWLIB_INC) -std=c11

tidy:
	$(CLANG_TIDY) --quiet --warnings-as-errors='*' $(LINT_SRCS) -- $(TIDY_FLAGS)

cppcheck:
	$(CPPCHECK) --quiet --error-exitcode=1 --std=c11 --platform=arm32-wchar_t4 \
	  --enable=warning,style,performance,portability --inline-suppr \
	  --suppress=missingIncludeSystem --suppress='*:lib/*' \
	  --suppress=unusedFunction --suppress=checkersReport \
	  $(DEFS) $(INCS) $(LINT_SRCS)

lint: tidy cppcheck

# One entry per C file, with the exact flags used above, so clangd sees
# the cross-compiler's defines and include paths.
compile_commands.json: Makefile
	@echo "[" > $@
	@first=1; for f in $(SRCS); do \
	  [ $$first = 1 ] || echo "," >> $@; first=0; \
	  printf '  {"directory": "%s", "file": "%s", "command": "%s %s -c %s"}' \
	    "$(CURDIR)" "$$f" "$(shell command -v $(CC))" "$(CFLAGS)" "$$f" >> $@; \
	done
	@echo "" >> $@; echo "]" >> $@
	@echo "wrote $@"

clean:
	rm -rf $(BUILD)

-include $(OBJS:.o=.d) $(BUILD)/apps/can_test.d $(BUILD)/apps/drive.d
