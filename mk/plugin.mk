# SPDX-License-Identifier: MIT
# Included from the instrument Source/Makefile after PRODUCT and PRODUCT_MACRO.
.DEFAULT_GOAL := all
PULSO_COMMON := vendor/pulso/common
FILES_UI = Editor.cpp $(PULSO_COMMON)/src/file_drag.cpp
ifeq ($(PORTABLE_UI),1)
UI_TYPE = opengl
else
UI_TYPE = cairo
ifneq ($(PULSO_BGFX),0)
include $(PULSO_COMMON)/mk/graphics.mk
endif
endif
NAME = $(PRODUCT)
FILES_DSP = $(PRODUCT).cpp
DPF_PATH = DPF
DPF_BUILD_DIR = build
DPF_TARGET_DIR = ../bin
ifeq ($(MULTI),1)
NAME = $(PRODUCT)Multi
DPF_BUILD_DIR = build-multi
endif
# macOS ships GNU Make 3.81, which predates the file function.
PULSO_VERSION := $(strip $(shell cat ../VERSION))
ifeq ($(PULSO_VERSION),)
$(error Expected a plug-in version in ../VERSION)
endif
ifneq ($(filter 1,$(PULSO_VERSIONED_VST3) $(PULSO_CLAP_ONLY)),)
NAME := $(NAME)-$(PULSO_VERSION)
endif
ifeq ($(PULSO_CLAP_ONLY),1)
DPF_BUILD_DIR := $(DPF_BUILD_DIR)-clap
endif
include DPF/Makefile.plugins.mk
all: vst3 clap-versioned
.PHONY: clap-versioned
# Both invocations share DPF's UI archive. Finish the first format before
# starting recursive make, otherwise parallel jobs can rebuild it while linking.
clap-versioned: vst3
	$(MAKE) clap PULSO_CLAP_ONLY=1
BUILD_CXX_FLAGS += -DPULSO_CLAP_VERSION=\"$(PULSO_VERSION)\"
BUILD_CXX_FLAGS += -std=c++20 -I$(PULSO_COMMON)/include
ifeq ($(PORTABLE_UI),1)
BUILD_CXX_FLAGS += -D$(PRODUCT_MACRO)_PORTABLE_UI -DNOMINMAX
ifeq ($(WINDOWS),true)
EXTRA_UI_LIBS += -lole32 -lshell32 -luuid
endif
else
EXTRA_UI_LIBS += -l:libcairo.so.2 -l:libX11.so.6 -l:libX11-xcb.so.1 -l:libxcb.so.1 -ldl -pthread -l:libXext.so.6 -l:libXrandr.so.2
ifneq ($(PULSO_BGFX),0)
EXTRA_UI_LIBS := build/bgfx.o build/bimg.o build/bx.o $(EXTRA_UI_LIBS)
BUILD_CXX_FLAGS += -Ivendor/bgfx/include
$(BUILD_DIR)/Editor.cpp.o: build/bgfx.o build/bimg.o build/bx.o
ifneq ($(wildcard tests/render-test.cpp),)
render-test: graphics
	$(CXX) -std=c++20 -O2 -Ivendor/bgfx/include -I. tests/render-test.cpp $(EXTRA_UI_LIBS) -Wl,--gc-sections -o build/render-test
	build/render-test
endif
endif
endif
ifeq ($(MULTI),1)
BUILD_CXX_FLAGS += -D$(PRODUCT_MACRO)_MULTI
endif
