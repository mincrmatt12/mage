ENGINE_DIR ?= $(realpath ../engine)
GAME_NAME := bouncer

ifeq ($(RELEASE),1)
GAME_BUILD_HIVES := 1
ifeq ($(NODBG),1)
OPTFLAGS := -O2
else
OPTFLAGS := -ggdb3 -O2 -gdwarf-4
endif
else
OPTFLAGS := -ggdb3 -fsanitize=address
endif

GAME_BIN_HIVES := dat lvl pfb tex

include $(ENGINE_DIR)/game.mk
