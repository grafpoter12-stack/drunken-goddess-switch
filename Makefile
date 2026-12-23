# drunken-goddess-switch Makefile
# Targets:
#   make switch   -> builds build/drunken-goddess-switch.nro (devkitA64 + libnx + SDL2 + SDL2_ttf + FFmpeg 7.1)
#   make test     -> builds & runs host unit/integration/stress tests

TARGET      := drunken-goddess-switch
APP_TITLE   := Drunken Goddess Switch
APP_AUTHOR  := Clean-Room Homebrew Team
APP_VERSION := 2.1.0-3d-ue5
GIT_SHA     := $(shell git rev-parse --short HEAD 2>/dev/null || echo dev)
ICON_FLAG   := $(if $(wildcard private_assets/app_icon_256.jpg),--icon=private_assets/app_icon_256.jpg,)

BUILD_DIR   := build
CORE_SRCS   := \
	src/core/types.c \
	src/core/rng.c \
	src/core/crc32.c \
	src/core/utf8.c \
	src/diagnostics/diag.c \
	src/input/input.c \
	src/resources/resources.c \
	src/resources/loc_loader.c \
	src/world/world_3d.c \
	src/save/save.c \
	src/audio/audio.c \
	src/gameplay/game_state.c \
	src/app/app.c \
	src/video/clip_director.c \
	src/animation/animation_director.c

SWITCH_SRCS := $(CORE_SRCS) \
	src/audio/audio_mixer.c \
	src/renderer/font_8x8.c \
	src/renderer/renderer_gles3.c \
	src/video/video_player_ffmpeg.c \
	src/ui/ui_screens_3d.c \
	src/platform/switch/main_switch.c

.PHONY: all switch test clean

all: switch

test:
	@mkdir -p $(BUILD_DIR)
	gcc -std=c11 -O2 -Wall -Wextra -Werror -D_POSIX_C_SOURCE=200809L -DDGS_GIT_SHA=\"$(GIT_SHA)\" \
		$(CORE_SRCS) tests/test_runner.c -lm -o $(BUILD_DIR)/test_runner
	./$(BUILD_DIR)/test_runner

switch:
	@mkdir -p $(BUILD_DIR)
	$(eval DEVKITPRO ?= /opt/devkitpro)
	$(eval PORTLIBS  := $(DEVKITPRO)/portlibs/switch)
	$(eval LIBNX     := $(DEVKITPRO)/libnx)
	$(eval CC_SW     := $(DEVKITPRO)/devkitA64/bin/aarch64-none-elf-gcc)
	$(eval ELF2NRO   := $(DEVKITPRO)/tools/bin/elf2nro)
	$(eval NACPTOOL  := $(DEVKITPRO)/tools/bin/nacptool)
	$(CC_SW) -std=gnu11 -O2 -Wall -Wextra -Werror \
		-march=armv8-a+crc+crypto -mtune=cortex-a57 -mtp=soft -fPIE \
		-ffunction-sections -fdata-sections -D__SWITCH__ -DDGS_GIT_SHA=\"$(GIT_SHA)\" \
		-I$(LIBNX)/include -I$(PORTLIBS)/include -I$(PORTLIBS)/include/SDL2 \
		$(SWITCH_SRCS) \
		-specs=$(LIBNX)/switch.specs -g \
		-L$(PORTLIBS)/lib -L$(LIBNX)/lib \
		-lavformat -lavcodec -ldav1d -lswresample -lswscale -lavutil \
		-lSDL2_mixer -lvorbisidec -lmodplug -lmpg123 -lopusfile -lopus -logg \
		-lSDL2_image -ljpeg -lwebp \
		-lSDL2_ttf -lfreetype -lharfbuzz -lpng16 -lbz2 -lz \
		-lSDL2 -lGLESv2 -lEGL -lglapi -ldrm_nouveau -lnx -lstdc++ -lm -lpthread \
		-Wl,--gc-sections \
		-o $(BUILD_DIR)/$(TARGET).elf
	$(NACPTOOL) --create "$(APP_TITLE)" "$(APP_AUTHOR)" "$(APP_VERSION)" $(BUILD_DIR)/$(TARGET).nacp
	$(ELF2NRO) $(BUILD_DIR)/$(TARGET).elf $(BUILD_DIR)/$(TARGET).nro --nacp=$(BUILD_DIR)/$(TARGET).nacp $(ICON_FLAG)
	@ls -lh $(BUILD_DIR)/$(TARGET).nro

clean:
	rm -rf $(BUILD_DIR)
