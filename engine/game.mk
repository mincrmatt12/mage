# GAME_DIR should be set to the root path of the game sources (the folder containing res and src)
GAME_DIR ?= $(realpath .)

GAME_BUILD_DIR = $(GAME_DIR)/build
GAME_SRC_DIR = $(GAME_DIR)/src
GAME_RES_DIR = $(GAME_DIR)/res

ENGINE_BUILD_DIR := $(GAME_BUILD_DIR)/engine
include $(ENGINE_DIR)/engine.mk

GAME_SRCS := $(wildcard $(GAME_SRC_DIR)/*.cc)
GAME_SRCS := $(foreach src,$(GAME_SRCS),$(patsubst $(GAME_SRC_DIR)/%,%,$(src)))

GAME_OBJECTS := $(addprefix $(GAME_BUILD_DIR)/,$(GAME_SRCS:.cc=.o))

define GAME_ACCUM_FLAG
GAME_${1} += $(foreach mod,$(GAME_ENGINE_DEPLIBS),$$(ENGINE_LIB_$(mod)${2}))
endef

# If GAME_BUILD_HIVES is set to 1, files in the res folder in folders contained in the GAME_RAW_HIVES and GAME_SAN_HIVE_PATH variables
# will be packaged into a hive and compiled with executable. The preproceer macro GAME_BUILD_HIVES is set to the value of this makefile variable,
# and the generated header for the hive is called <MAGEPACK.h>
GAME_BUILD_HIVES ?= 0

# If a game does not require the entire gamut of engine modules, it can set GAME_ENGINE_DEPLIBS to the set it requires.
GAME_ENGINE_DEPLIBS ?= $(ENGINE_MODULES)
# See engine.mk for notes about adjusting CXXFLAGS and LDFLAGS
GAME_CXXFLAGS := $(CXXFLAGS) -DGAME_RES_DIR=\"$(GAME_RES_DIR)/\" -DGAME_BUILD_HIVES=$(GAME_BUILD_HIVES)
# static-libstdc is used to ensure the resulting binary can be run on the nettops in MC 2061
GAME_LDFLAGS := $(LDFLAGS) -static-libstdc++
$(eval $(call GAME_ACCUM_FLAG,CXXFLAGS,_CXXFLAGS))
$(eval $(call GAME_ACCUM_FLAG,LDFLAGS,_LDFLAGS))
$(eval $(call GAME_ACCUM_FLAG,ENGINE_DEPS,))

# GAME_NAME should be set to the name of the game.
GAME_NAME ?= game
# GAME_BIN can be set to the location of executable
GAME_BIN ?= $(GAME_BUILD_DIR)/$(GAME_NAME)

ifeq ($(GAME_BUILD_HIVES),1)
GAME_RAW_HIVES ?= 
GAME_BIN_HIVES ?=

# create sanitized res_tree

GAME_SAN_HIVE_PATH := $(GAME_BUILD_DIR)/packroot

GAME_HIVE_DIRS := $(GAME_RAW_HIVES) $(GAME_ASC_HIVES) $(GAME_BIN_HIVES)
GAME_HIVE_DIRS := $(addprefix $(GAME_RES_DIR)/,$(GAME_HIVE_DIRS))
GAME_HIVE_DIRS += $(foreach hv,$(GAME_HIVE_DIRS),$(shell find $(hv) -type d))
GAME_HIVE_DIRS := $(sort $(GAME_HIVE_DIRS))
GAME_HIVE_DIRS := $(patsubst $(GAME_RES_DIR)/%,$(GAME_SAN_HIVE_PATH)/%,$(GAME_HIVE_DIRS))

GAME_RAW_HIVE_FILES := $(foreach hv,$(GAME_RAW_HIVES),$(shell find $(GAME_RES_DIR)/$(hv) -type f))
GAME_BIN_HIVE_FILES := $(foreach hv,$(GAME_BIN_HIVES),$(shell find $(GAME_RES_DIR)/$(hv) -type f))

GAME_RAW_HIVE_FILES := $(patsubst $(GAME_RES_DIR)/%,$(GAME_SAN_HIVE_PATH)/%,$(GAME_RAW_HIVE_FILES))
GAME_BIN_HIVE_FILES := $(patsubst $(GAME_RES_DIR)/%,$(GAME_SAN_HIVE_PATH)/%,$(GAME_BIN_HIVE_FILES))

$(GAME_SAN_HIVE_PATH):
	mkdir -p $(GAME_HIVE_DIRS)

$(GAME_BIN_HIVE_FILES): $(GAME_SAN_HIVE_PATH)/%: $(GAME_RES_DIR)/% $(ENGINE_TOOL_bin2text) | $(GAME_SAN_HIVE_PATH)
	echo "  BIN res/"$*
	$(ENGINE_TOOL_bin2text) -b $< $@

$(GAME_RAW_HIVE_FILES): $(GAME_SAN_HIVE_PATH)/%: $(GAME_RES_DIR)/% | $(GAME_SAN_HIVE_PATH)
	echo " PACK res/"$*
	cp $< $@

GAME_BINPACK_CMDLINE := $(foreach f,$(GAME_BIN_HIVE_FILES),$(f) FmtBinaryMAGE)
GAME_RAWPACK_CMDLINE := $(foreach f,$(GAME_RAW_HIVE_FILES),$(f) FmtUnknown)

$(GAME_SAN_HIVE_PATH)/MAGEPACK.h: $(ENGINE_TOOL_makehive) | $(GAME_SAN_HIVE_PATH)
	echo " HIVE MAGEPACK.h"
	$(ENGINE_TOOL_makehive) $@

$(GAME_SAN_HIVE_PATH)/MAGEPACK.cc: $(GAME_RAW_HIVE_FILES) $(GAME_BIN_HIVE_FILES) $(ENGINE_TOOL_makehive) | $(GAME_SAN_HIVE_PATH)
	echo " HIVE MAGEPACK.cc"
	$(ENGINE_TOOL_makehive) $@ $(GAME_SAN_HIVE_PATH) $(GAME_BINPACK_CMDLINE) $(GAME_RAWPACK_CMDLINE)

$(GAME_SAN_HIVE_PATH)/MAGEPACK.o: $(GAME_SAN_HIVE_PATH)/MAGEPACK.cc | $(GAME_SAN_HIVE_PATH)
	echo "  CXX MAGEPACK.o"
	$(CXX) $(GAME_CXXFLAGS) -c -o $@ $<

GAME_EXTRA_GEN_FILES := $(GAME_SAN_HIVE_PATH)/MAGEPACK.h
GAME_CXXFLAGS += -I$(GAME_SAN_HIVE_PATH)
GAME_EXTRA_OBJECTS += $(GAME_SAN_HIVE_PATH)/MAGEPACK.o

-include $(GAME_SAN_HIVE_PATH)/MAGEPACK.d
endif

GAME_DEPS := $(GAME_OBJECTS:.o=.d)
-include $(GAME_DEPS)

$(GAME_OBJECTS): | $(GAME_BUILD_DIR)

$(GAME_BUILD_DIR):
	mkdir -p $(GAME_BUILD_DIR)

$(GAME_OBJECTS): $(GAME_BUILD_DIR)/%.o: $(GAME_SRC_DIR)/%.cc $(GAME_EXTRA_GEN_FILES)
	echo "  CXX" $(GAME_NAME)/$*.cc
	$(CXX) $(GAME_CXXFLAGS) -c -o $@ $<

$(GAME_BIN): $(GAME_OBJECTS) $(GAME_ENGINE_DEPS) $(GAME_EXTRA_OBJECTS)
	echo "  EXE" $(GAME_NAME)
	$(CXX) $(GAME_CXXFLAGS) $(GAME_OBJECTS) $(GAME_EXTRA_OBJECTS) $(GAME_LDFLAGS) -o $@

.DEFAULT_GOAL := $(GAME_BIN)

.PHONY: clean

clean:
	rm -rf $(GAME_BUILD_DIR)
