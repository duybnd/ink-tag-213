CC = gcc

ROOT := $(abspath $(dir $(lastword $(MAKEFILE_LIST)))/../..)
BUILD_DIR := $(ROOT)/.local/emulator

EMU_SRC := $(ROOT)/tools/emulator/emulator-win32.c
GUI_SRC := $(ROOT)/firmware/common/gui
PROTOCOL_SRC := $(ROOT)/firmware/common/protocol
EPD_SRC := $(ROOT)/firmware/common/epd

EMU_OBJ := $(BUILD_DIR)/emulator-win32.o
GUI_OBJS := \
	$(BUILD_DIR)/Adafruit_GFX.o \
	$(BUILD_DIR)/u8g2_font.o \
	$(BUILD_DIR)/inktag_gui_fonts.o \
	$(BUILD_DIR)/inktag_gui.o \
	$(BUILD_DIR)/inktag_calendar.o \
	$(BUILD_DIR)/inktag_gui_asset_package.o \
	$(BUILD_DIR)/inktag_protocol_core.o

CFLAGS = -Wall -O2 \
	-I$(GUI_SRC) \
	-I$(PROTOCOL_SRC) \
	-I$(EPD_SRC) \
	-DINKTAG_GUI_HOST_PREVIEW=1 \
	-DINKTAG_GUI_NATIVE_FONT_ASSETS=1 \
	-DINKTAG_GUI_ROLE_FONT_ASSETS=1 \
	-DINKTAG_GUI_ATOMIC_FONT_ASSETS=1 \
	-DINKTAG_GUI_ASSET_READ_FAILURE_AWARE=1 \
	-DINKTAG_GUI_EMBEDDED_FONT_FALLBACK=1 \
	-DINKTAG_GUI_RAW_VIEWPORT=1 \
	-DINKTAG_GUI_FACTORY_FONT_LAYOUT=1

LDFLAGS = -lgdi32 -mwindows
OBJS := $(EMU_OBJ) $(GUI_OBJS)

.PHONY: all clean

all: emulator.exe

emulator.exe: $(OBJS)
	$(CC) -o $@ $(OBJS) $(LDFLAGS)

$(BUILD_DIR):
	mkdir -p "$@"

$(EMU_OBJ): $(EMU_SRC) | $(BUILD_DIR)
	$(CC) $(CFLAGS) -c "$<" -o "$@"

$(BUILD_DIR)/Adafruit_GFX.o: $(GUI_SRC)/Adafruit_GFX.c | $(BUILD_DIR)
	$(CC) $(CFLAGS) -c "$<" -o "$@"

$(BUILD_DIR)/u8g2_font.o: $(GUI_SRC)/u8g2_font.c | $(BUILD_DIR)
	$(CC) $(CFLAGS) -c "$<" -o "$@"

$(BUILD_DIR)/inktag_gui_fonts.o: $(GUI_SRC)/inktag_gui_fonts.c | $(BUILD_DIR)
	$(CC) $(CFLAGS) -c "$<" -o "$@"

$(BUILD_DIR)/inktag_gui.o: $(GUI_SRC)/inktag_gui.c | $(BUILD_DIR)
	$(CC) $(CFLAGS) -c "$<" -o "$@"

$(BUILD_DIR)/inktag_calendar.o: $(GUI_SRC)/inktag_calendar.c | $(BUILD_DIR)
	$(CC) $(CFLAGS) -c "$<" -o "$@"

$(BUILD_DIR)/inktag_gui_asset_package.o: $(GUI_SRC)/inktag_gui_asset_package.c | $(BUILD_DIR)
	$(CC) $(CFLAGS) -c "$<" -o "$@"

$(BUILD_DIR)/inktag_protocol_core.o: $(PROTOCOL_SRC)/inktag_protocol_core.c | $(BUILD_DIR)
	$(CC) $(CFLAGS) -c "$<" -o "$@"

clean:
	rm -rf "$(BUILD_DIR)"
	rm -f emulator.exe
