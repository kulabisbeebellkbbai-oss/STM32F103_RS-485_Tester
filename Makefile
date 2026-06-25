OPENCM3_DIR := external/libopencm3
BUILD_DIR := build/native-usb-f103c6
PREFIX ?= arm-none-eabi
CC := $(PREFIX)-gcc
CXX := $(PREFIX)-g++
OBJCOPY := $(PREFIX)-objcopy
SIZE := $(PREFIX)-size

CFLAGS := -Os -g3 -Wall -Wextra -Werror -ffunction-sections -fdata-sections \
	-mcpu=cortex-m3 -mthumb -msoft-float -DSTM32F1
CXXFLAGS := $(CFLAGS) -Wno-missing-field-initializers -fno-exceptions -fno-rtti -fno-use-cxa-atexit -std=c++17
CPPFLAGS := -I$(OPENCM3_DIR)/include -Isrc
LDFLAGS := -Tsrc_native_usb/stm32f103c6.ld -L$(OPENCM3_DIR)/lib \
	-nostartfiles -Wl,--gc-sections -Wl,-Map=$(BUILD_DIR)/firmware.map \
	-mcpu=cortex-m3 -mthumb -msoft-float
LDLIBS := -lopencm3_stm32f1 -lc -lgcc -lnosys

NATIVE_USB_SRCS := src_native_usb/main.cpp src/tester_core.cpp
NATIVE_USB_OBJS := $(patsubst %.cpp,$(BUILD_DIR)/%.o,$(NATIVE_USB_SRCS))

.PHONY: all native-usb-f103c6 flash-native-usb-f103c6 clean libopencm3

all: native-usb-f103c6

libopencm3:
	$(MAKE) -C $(OPENCM3_DIR) TARGETS=stm32/f1

native-usb-f103c6: $(BUILD_DIR)/firmware.bin

$(BUILD_DIR)/firmware.elf: $(NATIVE_USB_OBJS) src_native_usb/stm32f103c6.ld | libopencm3
	$(CXX) $(LDFLAGS) $(NATIVE_USB_OBJS) $(LDLIBS) -o $@
	$(SIZE) $@

$(BUILD_DIR)/firmware.bin: $(BUILD_DIR)/firmware.elf
	$(OBJCOPY) -O binary $< $@

$(BUILD_DIR)/%.o: %.cpp
	@mkdir -p $(dir $@)
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) -c $< -o $@

flash-native-usb-f103c6: $(BUILD_DIR)/firmware.bin
	st-flash write $(BUILD_DIR)/firmware.bin 0x08000000

clean:
	rm -rf build
