# Copyright (c) 2026 David Baker (Delta Vector) and the Sol Mech R&D team.
# Licensed under the Business Source License 1.1 (BSL 1.1). See LICENSE.md in the project root for license information.
#
# Native HNSW-GE wave wash engine. C99 + libm only: no Python, no numpy,
# no cygemm, no Vulkan/OpenGL, no raytracer.

CC      ?= cc
CFLAGS  ?= -std=c99 -O2 -Wall -Wextra -fno-math-errno
CPPFLAGS += -Isrc/native -I.
LDLIBS  ?= -lm

BUILD   := src/native/build
CORE    := tap_gemm.c wavector.c tapsor.c native_fb.c wave_wash.c native_asset.c
CORE_O  := $(addprefix $(BUILD)/,$(CORE:.c=.o))

.PHONY: all clean cloud test drygon drygon-test

DRYGON := sh src/native/build_drygon.sh

all: $(BUILD)/studio $(BUILD)/libhnswge_wave.so

$(BUILD):
	mkdir -p $(BUILD)

$(BUILD)/%.o: src/native/%.c | $(BUILD)
	$(CC) $(CFLAGS) $(CPPFLAGS) -fPIC -c $< -o $@

$(BUILD)/studio: $(CORE_O) $(BUILD)/studio.o
	$(CC) $(CFLAGS) $^ -o $@ $(LDLIBS)

$(BUILD)/libhnswge_wave.so: $(CORE_O) $(BUILD)/wash_bridge.o
	$(CC) $(CFLAGS) -shared $^ -o $@ $(LDLIBS)

# Host point-cloud ABI: explicit camera, per-point radius, threaded variant.
cloud: $(BUILD)/libhnswge_cloud.so

$(BUILD)/libhnswge_cloud.so: $(CORE_O) $(BUILD)/wash_bridge.o $(BUILD)/wash_cloud.o
	$(CC) $(CFLAGS) -shared $^ -o $@ $(LDLIBS) -pthread

test: all
	$(BUILD)/studio selftest

# Build with the vendored drygon compiler (toolchain/drygon) instead of cc.
# It emits a standalone AArch64 ELF and needs qemu-aarch64 on a non-AArch64 host.
drygon:
	$(DRYGON)

drygon-test: drygon
	$(DRYGON) selftest

clean:
	rm -rf $(BUILD)
