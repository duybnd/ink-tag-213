# ink-tag GUI host emulator Makefile
#
# Builds a native host emulator that links the actual firmware GUI sources and
# renders frames to PPM images for visual inspection.
#
#   make            # build emulator
#   make clean      # remove build artifacts
#   make run        # build and render a calendar frame

ROOT      := $(abspath ../..)
GUI_SRC   := $(ROOT)/firmware/common/gui
PROTO_SRC := $(ROOT)/firmware/common/protocol
BLE_SRC   := $(ROOT)/firmware/common/ble
BUILD_DIR := .build

# inktag_device_display_name.c does not exist in the tree; the symbol is
# provided by the stub in emulator.c.
BLE_SRCS :=

CC      ?= gcc
CFLAGS  := -Wall -Wextra -O2 -std=c11 \
           -I$(GUI_SRC) \
           -I$(PROTO_SRC) \
           -I$(BLE_SRC) \
           -DINKTAG_GUI_HOST_PREVIEW=1 \
           -DINKTAG_GUI_NATIVE_FONT_ASSETS=1 \
           -DINKTAG_GUI_ROLE_FONT_ASSETS=1 \
           -DINKTAG_GUI_ATOMIC_FONT_ASSETS=1 \
           -DINKTAG_GUI_ASSET_READ_FAILURE_AWARE=1 \
           -DINKTAG_GUI_EMBEDDED_FONT_FALLBACK=1 \
           -DINKTAG_GUI_RAW_VIEWPORT=1 \
           -DINKTAG_GUI_FACTORY_FONT_LAYOUT=1

LDFLAGS := -lgdi32 -luser32 -lkernel32 -mwindows

EMU_SRC  := emulator.c
GUI_SRCS := $(GUI_SRC)/inktag_gui.c \
            $(GUI_SRC)/Adafruit_GFX.c \
            $(GUI_SRC)/u8g2_font.c \
            $(GUI_SRC)/inktag_gui_fonts.c \
            $(GUI_SRC)/fonts_ui.c \
            $(GUI_SRC)/inktag_calendar.c \
            $(GUI_SRC)/inktag_gui_asset_package.c

OBJS := $(addprefix $(BUILD_DIR)/,$(notdir $(EMU_SRC:.c=.o)))
OBJS += $(addprefix $(BUILD_DIR)/gui_,$(notdir $(GUI_SRCS:.c=.o)))

EMU := emulator

.PHONY: all clean run

all: $(EMU)

$(BUILD_DIR):
	@mkdir -p $(BUILD_DIR)

# Emulator object (source lives in this directory)
$(BUILD_DIR)/emulator.o: emulator.c | $(BUILD_DIR)
	$(CC) $(CFLAGS) -c $< -o $@

# GUI objects
$(BUILD_DIR)/gui_inktag_gui.o: $(GUI_SRC)/inktag_gui.c | $(BUILD_DIR)
	$(CC) $(CFLAGS) -c $< -o $@

$(BUILD_DIR)/gui_Adafruit_GFX.o: $(GUI_SRC)/Adafruit_GFX.c | $(BUILD_DIR)
	$(CC) $(CFLAGS) -c $< -o $@

$(BUILD_DIR)/gui_u8g2_font.o: $(GUI_SRC)/u8g2_font.c | $(BUILD_DIR)
	$(CC) $(CFLAGS) -c $< -o $@

$(BUILD_DIR)/gui_inktag_gui_fonts.o: $(GUI_SRC)/inktag_gui_fonts.c | $(BUILD_DIR)
	$(CC) $(CFLAGS) -c $< -o $@

$(BUILD_DIR)/gui_fonts_ui.o: $(GUI_SRC)/fonts_ui.c | $(BUILD_DIR)
	$(CC) $(CFLAGS) -c $< -o $@

$(BUILD_DIR)/gui_inktag_calendar.o: $(GUI_SRC)/inktag_calendar.c | $(BUILD_DIR)
	$(CC) $(CFLAGS) -c $< -o $@

$(BUILD_DIR)/gui_inktag_gui_asset_package.o: $(GUI_SRC)/inktag_gui_asset_package.c | $(BUILD_DIR)
	$(CC) $(CFLAGS) -c $< -o $@

$(EMU): $(OBJS)
	$(CC) $(CFLAGS) $(OBJS) $(LDFLAGS) -o $@

clean:
	rm -rf $(BUILD_DIR) $(EMU) *.ppm

run: $(EMU)
	./$(EMU) calendar 296 152 1 1767225600 out_calendar.ppm
	./$(EMU) clock 296 152 1 1767225600 out_clock.ppm
	./$(EMU) device_info 296 152 1 1767225600 out_device_info.ppm
	./$(EMU) low_battery 296 152 1 1767225600 out_low_battery.ppm
	@echo "PPM frames written: out_calendar.ppm out_clock.ppm out_device_info.ppm out_low_battery.ppm"

