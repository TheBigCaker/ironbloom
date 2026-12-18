/*
 * Copyright (c) 2026 David Baker (Delta Vector) and the Sol Mech R&D team.
 * Licensed under the Business Source License 1.1 (BSL 1.1). See LICENSE.md in the project root for license information.
 *
 * studio_unity.c -- single-translation-unit build of the native wave wash
 * engine, for compilers that take one source file and emit one executable
 * (drygon.elf does both: it is its own front end, code generator and linker).
 *
 *   drygon.elf src/native/studio_unity.c -o src/native/build/studio.drygon
 *   make -f src/native/Makefile drygon
 *
 * The individual .c files stay the source of truth; this only concatenates
 * them for the single-file compiler. Include guards make the repeated headers
 * harmless.
 */
#include "tap_gemm.c"
#include "wavector.c"
#include "tapsor.c"
#include "native_fb.c"
#include "wave_wash.c"
#include "native_asset.c"
#include "studio.c"
