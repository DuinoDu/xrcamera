SCONS ?= scons
PLATFORM ?= android
ARCH ?= arm64
TARGET ?= template_release
SCONS_ARGS ?=

.PHONY: build
build:
	$(SCONS) platform=$(PLATFORM) arch=$(ARCH) target=$(TARGET) $(SCONS_ARGS)
