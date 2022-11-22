######################
# MAIN MAGE MAKEFILE #
######################
#
# Included by each _game_ build; provides various macros to setup the game build process.

.SILENT:

ifndef ENGINE_DIR
	$(error Before including engine.mk, you must set ENGINE_DIR to the directory containing engine.mk)
endif

ENGINE_DIR := $(realpath $(ENGINE_DIR))

# Global compile flags
LDFLAGS += -g
CXXFLAGS += -std=c++20 -MMD -Wall ${LDFLAGS}
CXX ?= clang++

ENGINE_BUILD_DIR := $(ENGINE_DIR)/build
ENGINE_SRC_DIR := $(ENGINE_DIR)/mage

# Initialize globals
ENGINE_MODULES := data entity event
ENGINE_MODULE_PATHS := $(foreach dir,$(addprefix $(ENGINE_SRC_DIR)/,$(ENGINE_MODULES)),$(realpath $(dir)))

ENGINE_SRCS := $(foreach mod,$(ENGINE_MODULE_PATHS),$(wildcard $(mod)/*.cc))
ENGINE_SRCS := $(foreach src,$(ENGINE_SRCS),$(patsubst $(ENGINE_SRC_DIR)/%,%,$(src)))

ENGINE_OBJECTS := $(addprefix $(ENGINE_BUILD_DIR)/,$(ENGINE_SRCS:.cc=.o))
ENGINE_DEPS := $(ENGINE_OBJECTS:.o=.d)

CXXFLAGS += -I ${ENGINE_DIR}

ENGINE_LIBS := $(addprefix $(ENGINE_BUILD_DIR)/libmage,$(ENGINE_MODULES:=.a))

define ADD_MODULE_LIB
$(ENGINE_BUILD_DIR)/libmage${1}.a: $$(filter $(ENGINE_BUILD_DIR)/${1}/%.o,$(ENGINE_OBJECTS))
	echo AR libmage${1}.a
	$(AR) rcs $$@ $$^
endef

$(foreach mod,$(ENGINE_MODULES),$(eval $(call ADD_MODULE_LIB,$(mod))))

$(ENGINE_OBJECTS): $(ENGINE_BUILD_DIR)/%.o: $(ENGINE_SRC_DIR)/%.cc
	echo CXX mage/$*.cc
	$(CXX) $(CXXFLAGS) -c -o $@ $<

$(ENGINE_OBJECTS) $(ENGINE_LIBS): | $(ENGINE_BUILD_DIR)

$(ENGINE_BUILD_DIR):
	mkdir -p $(addprefix $(ENGINE_BUILD_DIR)/,$(ENGINE_MODULES))

-include $(ENGINE_DEPS)

ENGINE_TOOL_SRCS := $(wildcard $(ENGINE_DIR)/tools/*.cc)
ENGINE_TOOL_SRCS := $(foreach src,$(ENGINE_TOOL_SRCS),$(patsubst $(ENGINE_DIR)/tools/%,%,$(src)))

ENGINE_TOOL_DIR := $(ENGINE_BUILD_DIR)/tools

$(ENGINE_TOOL_DIR):
	mkdir -p $(ENGINE_TOOL_DIR)

ENGINE_TOOLS := $(addprefix $(ENGINE_TOOL_DIR)/,$(ENGINE_TOOL_SRCS:.cc=))
ENGINE_TOOL_DEPS := $(ENGINE_TOOLS:=.d)

$(ENGINE_TOOLS): $(ENGINE_TOOL_DIR)/%: $(ENGINE_DIR)/tools/%.cc $(ENGINE_LIBS) | $(ENGINE_TOOL_DIR)
	echo TOOL $*
	$(CXX) $(CXXFLAGS) $(LDFLAGS) -o $@ $< $(ENGINE_LIBS)

-include $(ENGINE_TOOL_DEPS)

mage-all: $(ENGINE_LIBS) $(ENGINE_TOOLS)
mage-clean:
	rm -r $(ENGINE_BUILD_DIR)

# Helper defs for tool names
ENGINE_BIN2TEXT := $(ENGINE_TOOL_DIR)/bin2text

.PHONY: mage-all mage-clean
