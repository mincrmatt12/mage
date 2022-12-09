ENGINE_DIR := $(CURDIR)

# This makefile just builds the engine and its tools for testing purposes.
# A normal game will setup the right variables (possibly adding some targets of its own), then include some variation on game.mk after engine.mk

.PHONY: all clean

all: mage-all

include $(ENGINE_DIR)/engine.mk

clean:
	rm -r $(ENGINE_BUILD_DIR)
