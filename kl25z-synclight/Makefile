# Makefile - Flight Stick (game controller), FRDM-KL25Z (MKL25Z128VLK4, Cortex-M0+)
# Toolchain: OTOMATIS — kalau toolchain VM ada, pakai itu; kalau tidak,
# pakai arm-none-eabi-gcc dari PATH (MCUXpresso IDE sudah menyediakannya
# saat build). Override manual: make TC=<path-ke-bin-toolchain>/
#   make            -> build kl25z-hid-joy.elf/.bin/.hex/.axf di build/
#   make clean      -> hapus build/
# Flash ke board: pakai MCUXpresso IDE (import project, flash .axf),
# atau drag-and-drop .bin ke drive FRDM-KL25Z (OpenSDA, kabel USB kanan).
# JANGAN hardcode path toolchain VM (/workspace/tools/...) — path itu tidak
# ada di PC Windows, build MCUXpresso gagal "not found" (terbukti 3 Des).

VMTC := $(HOME)/workspace/tools/arm-gnu-toolchain-13.2.Rel1-x86_64-arm-none-eabi/bin/
ifeq ($(wildcard $(VMTC)arm-none-eabi-gcc),)
  TC ?=
else
  TC ?= $(VMTC)
endif
CC      := $(TC)arm-none-eabi-gcc
CXX     := $(TC)arm-none-eabi-g++
OBJCOPY := $(TC)arm-none-eabi-objcopy
SIZE    := $(TC)arm-none-eabi-size

TARGET  := kl25z-synclight
BUILD   := build
# v41-mbed: stack USB = mbed USBDevice 5.15 (C++). usb_hid.cpp adalah
# wrapper C (placement-new, tanpa objek global C++ — startup tidak
# menjalankan konstruktor statis). File C tetap dikompilasi gcc,
# file C++ dengan g++ (-fno-exceptions -fno-rtti -fno-threadsafe-statics
# supaya tidak butuh libstdc++/__cxa_*; link tetap dengan gcc).
SRC     := src/main.c src/ws2812.c src/rgb_pwm.c src/usb_led.cpp src/USBHAL_KL25Z.cpp \
           src/USBDevice.cpp src/USBHID.cpp \
           src/uart.c src/rgb.c \
           src/startup_MKL25Z.s
CSRC    := src/main.c src/ws2812.c src/rgb_pwm.c src/uart.c src/rgb.c
CXXSRC  := src/usb_led.cpp src/USBHAL_KL25Z.cpp src/USBDevice.cpp \
           src/USBHID.cpp
ASMSRC  := src/startup_MKL25Z.s

CFLAGS  := -mcpu=cortex-m0plus -mthumb -O2 -g -Wall -Wextra -Werror \
           -ffunction-sections -fdata-sections -DTARGET_KL25Z \
           -std=c99
CXXFLAGS := -mcpu=cortex-m0plus -mthumb -O2 -g -Wall -Wextra -Werror \
           -ffunction-sections -fdata-sections -Wno-unused-parameter \
           -DTARGET_KL25Z \
           -std=c++11 -fno-exceptions -fno-rtti -fno-threadsafe-statics
ASFLAGS := -mcpu=cortex-m0plus -mthumb -g
LDFLAGS := -mcpu=cortex-m0plus -mthumb -T src/MKL25Z128.ld \
           -Wl,--gc-sections -Wl,-Map=$(BUILD)/$(TARGET).map \
           -nostartfiles

OBJS := $(CSRC:%.c=$(BUILD)/%.o) $(CXXSRC:%.cpp=$(BUILD)/%.o) \
        $(ASMSRC:%.s=$(BUILD)/%.o)

.PHONY: all clean

all: $(BUILD)/$(TARGET).elf $(BUILD)/$(TARGET).bin $(BUILD)/$(TARGET).hex $(BUILD)/$(TARGET).axf
	@echo "--- ukuran ---"
	$(SIZE) $(BUILD)/$(TARGET).elf
	@echo "OK: $(BUILD)/$(TARGET).bin / .hex / .axf siap"

$(BUILD)/$(TARGET).elf: $(OBJS)
	@mkdir -p $(BUILD)
	$(CC) $(OBJS) $(LDFLAGS) -o $@

$(BUILD)/%.o: %.c
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -c $< -o $@

$(BUILD)/%.o: %.cpp
	@mkdir -p $(dir $@)
	$(CXX) $(CXXFLAGS) -c $< -o $@

$(BUILD)/%.o: %.s
	@mkdir -p $(dir $@)
	$(CC) $(ASFLAGS) -c $< -o $@

$(BUILD)/$(TARGET).bin: $(BUILD)/$(TARGET).elf
	$(OBJCOPY) -O binary $< $@

$(BUILD)/$(TARGET).hex: $(BUILD)/$(TARGET).bin
	$(OBJCOPY) -I binary -O ihex --change-addresses 0x0 $< $@

$(BUILD)/$(TARGET).axf: $(BUILD)/$(TARGET).elf
	cp $< $@

clean:
	rm -rf $(BUILD)
