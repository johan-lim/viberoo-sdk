TARGET = blank_firmware
.DEFAULT_GOAL := all

CPP_SOURCES = \
src/main.cpp \
$(SDK_DIR)/platform/daisy/Platform.cpp \
$(SDK_DIR)/platform/daisy/controls/nav_encoder.cpp \
$(SDK_DIR)/platform/daisy/controls/panel_buttons.cpp \
$(SDK_DIR)/platform/daisy/controls/soft_encoders.cpp \
$(SDK_DIR)/platform/daisy/controls/uart_midi_input.cpp \
$(SDK_DIR)/platform/daisy/controls/usb_midi_input.cpp \
$(SDK_DIR)/platform/daisy/display/ili9488.cpp

SDK_DIR ?= ../../sdk
LIBDAISY_DIR ?= ../../third_party/libDaisy
DAISYSP_DIR ?= ../../third_party/DaisySP
SYSTEM_FILES_DIR = $(LIBDAISY_DIR)/core
C_INCLUDES += -I$(SDK_DIR)/include -I$(SDK_DIR) -I$(SDK_DIR)/platform/daisy
C_DEFS += -fno-strict-aliasing
CPU_BOOST ?= 1
C_DEFS += -DORBIT_ENABLE_CPU_BOOST=$(CPU_BOOST)
APP_TYPE ?= BOOT_SRAM

.PHONY: dependencies
dependencies:
	sh ../../scripts/check-dependencies.sh "$(LIBDAISY_DIR)" "$(DAISYSP_DIR)"
	$(MAKE) -C $(LIBDAISY_DIR)
	$(MAKE) -C $(DAISYSP_DIR)

include $(SYSTEM_FILES_DIR)/Makefile
$(BUILD_DIR)/$(TARGET).elf: dependencies

.PHONY: release
release: all
	python3 ../../scripts/package_firmware.py firmware.json $(BUILD_DIR)/$(TARGET).bin
