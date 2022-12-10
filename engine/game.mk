GAME_DIR = $(realpath .)

GAME_BUILD_DIR = $(GAME_DIR)/build
GAME_SRC_DIR = $(GAME_DIR)/src
GAME_RES_DIR = $(GAME_DIR)/res

ENGINE_BUILD_DIR := $(GAME_BUILD_DIR)/engine
include $(ENGINE_DIR)/engine.mk

GAME_SRCS := $(wildcard $(GAME_SRC_DIR)/*.cc)
GAME_SRCS := $(foreach src,$(GAME_SRCS),$(patsubst $(GAME_SRC_DIR)/%,%,$(src)))

GAME_OBJECTS := $(addprefix $(GAME_BUILD_DIR)/,$(GAME_SRCS:.cc=.o))
GAME_DEPS := $(GAME_OBJECTS:.o=.d)

define GAME_ACCUM_FLAG
GAME_${1} += $(foreach mod,$(GAME_ENGINE_DEPLIBS),$$(ENGINE_LIB_$(mod)${2}))
endef

GAME_ENGINE_DEPLIBS ?= $(ENGINE_MODULES)
GAME_CXXFLAGS := $(CXXFLAGS) -DGAME_RES_DIR="\"$(GAME_RES_DIR)/\""
GAME_LDFLAGS := $(LDFLAGS) -static-libstdc++
$(eval $(call GAME_ACCUM_FLAG,CXXFLAGS,_CXXFLAGS))
$(eval $(call GAME_ACCUM_FLAG,LDFLAGS,_LDFLAGS))
$(eval $(call GAME_ACCUM_FLAG,ENGINE_DEPS,))

GAME_NAME ?= game
GAME_BIN ?= $(GAME_BUILD_DIR)/$(GAME_NAME)

-include $(GAME_DEPS)

$(GAME_OBJECTS): | $(GAME_BUILD_DIR)

$(GAME_BUILD_DIR):
	mkdir -p $(GAME_BUILD_DIR)

$(GAME_OBJECTS): $(GAME_BUILD_DIR)/%.o: $(GAME_SRC_DIR)/%.cc
	echo "  CXX" $(GAME_NAME)/$*.cc
	$(CXX) $(GAME_CXXFLAGS) -c -o $@ $<

$(GAME_BIN): $(GAME_OBJECTS) $(GAME_ENGINE_DEPS)
	echo "  EXE" $(GAME_NAME)
	$(CXX) $(GAME_CXXFLAGS) $(GAME_OBJECTS) $(GAME_LDFLAGS) -o $@

.DEFAULT_GOAL := $(GAME_BIN)

.PHONY: clean

clean:
	rm -r $(GAME_BUILD_DIR)
