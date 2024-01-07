######################
# MAIN MAGE MAKEFILE #
######################
#
# Included by each build using the engine; provides various macros to setup the engine build process.
# game.mk contains the rules for actually compiling a typical game

.SILENT:

ifndef ENGINE_DIR
	$(error Before including engine.mk, you must set ENGINE_DIR to the directory containing engine.mk)
endif

ENGINE_DIR := $(realpath $(ENGINE_DIR))

# Global compile flags. OPTFLAGS is a useful hook to allow passing optimization flags to the entire build.
LDFLAGS += $(OPTFLAGS)
CXXFLAGS += -std=c++20 -MMD -Wall ${LDFLAGS}
CXX := clang++-17

ENGINE_BUILD_DIR ?= $(ENGINE_DIR)/build
ENGINE_SRC_DIR ?= $(ENGINE_DIR)/mage
ENGINE_RES_DIR ?= $(ENGINE_DIR)/res

# Initialize globals
ENGINE_MODULES := data draw entity event math phys collide ui ui_ncurses ui_sdl prefab asset bhv
ENGINE_MODULE_PATHS := $(foreach dir,$(addprefix $(ENGINE_SRC_DIR)/,$(ENGINE_MODULES)),$(realpath $(dir)))

ENGINE_SRCS := $(foreach mod,$(ENGINE_MODULE_PATHS),$(wildcard $(mod)/*.cc))
ENGINE_SRCS := $(foreach src,$(ENGINE_SRCS),$(patsubst $(ENGINE_SRC_DIR)/%,%,$(src)))

ENGINE_OBJECTS := $(addprefix $(ENGINE_BUILD_DIR)/,$(ENGINE_SRCS:.cc=.o))
ENGINE_DEPS := $(ENGINE_OBJECTS:.o=.d)

CXXFLAGS += -I ${ENGINE_DIR}

ENGINE_LIBS := $(addprefix $(ENGINE_BUILD_DIR)/libmage,$(ENGINE_MODULES:=.a))

define ADD_MODULE_LIB
$(ENGINE_BUILD_DIR)/libmage${1}.a: $$(filter $(ENGINE_BUILD_DIR)/${1}/%.o,$(ENGINE_OBJECTS)) | $(ENGINE_BUILD_DIR)
	echo "   AR" libmage${1}.a
	$(AR) rcs $$@ $$^

$$(filter $(ENGINE_BUILD_DIR)/${1}/%.o,$(ENGINE_OBJECTS)): $(ENGINE_BUILD_DIR)/%.o: $(ENGINE_SRC_DIR)/%.cc | $(ENGINE_BUILD_DIR)
	echo "  CXX" mage/$$*.cc
	$(CXX) $$(CXXFLAGS) $$(ENGINE_LIB_${1}_CXXFLAGS) -c -o $$@ $$<

ENGINE_LIB_${1} := $(ENGINE_BUILD_DIR)/libmage${1}.a
ENGINE_LIB_${1}_LDFLAGS := -Wl,--whole-archive $(ENGINE_BUILD_DIR)/libmage${1}.a -Wl,--no-whole-archive
ENGINE_LIB_${1}_CXXFLAGS := 
endef

$(foreach mod,$(ENGINE_MODULES),$(eval $(call ADD_MODULE_LIB,$(mod))))

ENGINE_LIB_ui_ncurses_LDFLAGS += $(shell ncurses6-config --libs)
ENGINE_LIB_ui_ncurses_CXXFLAGS += $(shell ncurses6-config --cflags)

ENGINE_LIB_ui_sdl_LDFLAGS += $(shell pkg-config sdl2 --libs)
ENGINE_LIB_ui_sdl_CXXFLAGS += $(shell pkg-config sdl2 --cflags)

ENGINE_BUILD_SUBDIRS = $(addprefix $(ENGINE_BUILD_DIR)/,$(ENGINE_MODULES))
$(ENGINE_BUILD_SUBDIRS): %: 
	mkdir -p $@

$(ENGINE_BUILD_DIR): $(ENGINE_BUILD_SUBDIRS)

-include $(ENGINE_DEPS)

ENGINE_TOOL_SRCS := $(wildcard $(ENGINE_DIR)/tools/*.cc)
ENGINE_TOOL_SRCS := $(foreach src,$(ENGINE_TOOL_SRCS),$(patsubst $(ENGINE_DIR)/tools/%,%,$(src)))

ENGINE_TOOL_DIR := $(ENGINE_BUILD_DIR)/tools

$(ENGINE_TOOL_DIR):
	mkdir -p $(ENGINE_TOOL_DIR)

ENGINE_TOOLS := $(addprefix $(ENGINE_TOOL_DIR)/,$(ENGINE_TOOL_SRCS:.cc=))
ENGINE_TOOL_DEPS := $(ENGINE_TOOLS:=.d)

define ADD_ENGINE_TOOL
ENGINE_TOOL_${1} := $(ENGINE_TOOL_DIR)/${1}
ENGINE_TOOL_${1}_FLAGS := $(foreach lib,${2},$$(ENGINE_LIB_$(lib)_LDFLAGS) $$(ENGINE_LIB_$(lib)_CXXFLAGS))
ENGINE_TOOL_${1}_LIBS := $(foreach lib,${2},$$(ENGINE_LIB_$(lib)))

$$(ENGINE_TOOL_${1}): $(ENGINE_DIR)/tools/${1}.cc $$(ENGINE_TOOL_${1}_LIBS) | $(ENGINE_TOOL_DIR)
	echo " TOOL" ${1}
	$(CXX) $(CXXFLAGS) $(LDFLAGS) -o $$@ $$< $$(ENGINE_TOOL_${1}_FLAGS)
endef

$(eval $(call ADD_ENGINE_TOOL,bin2text,data))
$(eval $(call ADD_ENGINE_TOOL,fnt2src,))
$(eval $(call ADD_ENGINE_TOOL,makehive,))
ENGINE_TOOL_fnt2src_FLAGS += $(shell pkg-config freetype2 --libs --cflags)

-include $(ENGINE_TOOL_DEPS)

define ADD_SDL_FONT
$(ENGINE_SRC_DIR)/ui_sdl/font_${1}.cc: $(ENGINE_RES_DIR)/font/${1}.ttf $$(ENGINE_TOOL_fnt2src)
	echo "  FNT" ${1} 
	$(ENGINE_TOOL_fnt2src) $(ENGINE_RES_DIR)/font/${1}.ttf ${2} ${3} ${1} $(ENGINE_SRC_DIR)/ui_sdl/font_${1}
endef

$(eval $(call ADD_SDL_FONT,vga816,8,16))
$(eval $(call ADD_SDL_FONT,vga914,9,14))

ENGINE_TEST_SRCS := $(wildcard $(ENGINE_DIR)/tests/*.cc)
ENGINE_TEST_SRCS := $(foreach src,$(ENGINE_TEST_SRCS),$(patsubst $(ENGINE_DIR)/tests/%,%,$(src)))

ENGINE_TEST_DIR := $(ENGINE_BUILD_DIR)/tests

$(ENGINE_TEST_DIR):
	mkdir -p $(ENGINE_TEST_DIR)

ENGINE_TESTS := $(addprefix $(ENGINE_TEST_DIR)/,$(ENGINE_TEST_SRCS:.cc=))
ENGINE_TEST_DEPS := $(ENGINE_TESTS:=.d)

define ADD_ENGINE_TEST
ENGINE_TEST_${1} := $(ENGINE_TEST_DIR)/${1}
ENGINE_TEST_${1}_FLAGS := $(foreach lib,${2},$$(ENGINE_LIB_$(lib)_LDFLAGS) $$(ENGINE_LIB_$(lib)_CXXFLAGS))
ENGINE_TEST_${1}_LIBS := $(foreach lib,${2},$$(ENGINE_LIB_$(lib)))

$$(ENGINE_TEST_${1}): $(ENGINE_DIR)/tests/${1}.cc $$(ENGINE_TEST_${1}_LIBS) | $(ENGINE_TEST_DIR)
	echo " TEST" ${1}
	$(CXX) $(CXXFLAGS) $(LDFLAGS) -o $$@ $$< $$(ENGINE_TEST_${1}_FLAGS)
endef

$(eval $(call ADD_ENGINE_TEST,datatest,data))
$(eval $(call ADD_ENGINE_TEST,evtest,event))
$(eval $(call ADD_ENGINE_TEST,rendtest,entity data math draw event ui_sdl ui))
$(eval $(call ADD_ENGINE_TEST,colltest,entity data math draw event phys collide ui_sdl ui))
$(eval $(call ADD_ENGINE_TEST,camtest,asset entity data math draw event phys collide ui_sdl ui_ncurses ui prefab))

-include $(ENGINE_TEST_DEPS)

mage-all: $(ENGINE_LIBS) $(ENGINE_TOOLS)
mage-test: $(ENGINE_TESTS)

.PHONY: mage-all mage-test
