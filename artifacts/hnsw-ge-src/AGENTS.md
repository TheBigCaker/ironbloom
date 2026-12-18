# Repository Guidelines

HNSW-GE is a cognitive physics engine combining Hierarchical Navigable Small World graphs with 12-string resonance vectors, ASIO hardware loopback, and holographic rendering. The system treats nodes as fractal entities existing across spatial, temporal, and cognitive layers.

## Project Structure & Module Organization

```
HNSW-GE/
├── main.ccp                          # Entry point: Hardware Ping sequence orchestration
├── ccp_transpiler_stub.py            # Legacy transpiler (use `ccp` CLI instead)
├── ccp/
│   ├── native_db.py                  # SQLite wrapper for event storage
│   ├── native_asio.ccp               # ASIO buffer packer (64-byte aligned, Cython)
│   └── scriptographs.py              # Dragon provider registry & blueprint execution
├── cygemm/
│   ├── kernel.py                     # sgemm_f32 stub (SIMD GEMM placeholder)
│   └── engine.py                     # softmax_f32 stub
├── src/
│   ├── core/tri_hnsw.ccp             # TriHNSWGraph, TriHNSWNode, ResonanceVector12
│   ├── physics/
│   │   ├── resonance_field.ccp       # Wave superposition, ASIO packer/receiver
│   │   └── asio_receiver.ccp         # Hardware loopback receiver (Cython)
│   ├── cognition/aism_aizen.ccp      # 16-state cognitive loop, Scriptograph execution
│   ├── compiler/acoustic_compiler.ccp # Material matrix generation, peak detection
│   ├── rendering/holographic_renderer.ccp # Voxel projection, nerve chain tracing
│   └── ui/hypersurface_bridge.ccp    # (pending)
└── temp_run/                         # Transpiled Python output for testing
```

**Key Architecture:**
- **CCP Format**: `.ccp` files use `@py`/`@both`/`@end` markers to embed Python in CCP syntax
- **Fractal Nodes**: Each `TriHNSWNode` can contain a sub-graph (`node.sub_graph`)
- **12-String Resonance**: Strings 0-5 (spatial 6DoF), 6-11 (energy fields)
- **Dragon Providers**: Somatic/cognitive blueprint executors (senryuu, urokoma, souryuu)

## Build, Test, and Development Commands

**Transpile CCP to Python+Cython:**
```bash
# Using CCP CLI from C:\CCP-C-Cython-Python
ccp C:/HNSW-GE --recursive

# Or transpile single file
ccp C:/HNSW-GE/ccp/native_asio.ccp
```

**Build Cython Extensions (for @cy blocks):**
```bash
python setup.py build_ext --inplace
```

**Run Hardware Ping Sequence:**
```bash
# After transpilation
python temp_run/main.py
```

**Run Single Module Test:**
```bash
python -c "from temp_run.src.core.tri_hnsw import TriHNSWGraph; g = TriHNSWGraph('test'); print(g)"
```

**Validate ASIO Packet:**
```bash
python -c "from temp_run.ccp.native_asio import validate_packet, create_packer; p = create_packer(); p.pack([0.0]*120); print(validate_packet(p.data()))"
```

## Coding Style & Naming Conventions

**CCP File Structure:**
- `@both ... @end` → Emitted to both Python (.py) and Cython (.pyx)
- `@cy ... @end` → Emitted to Cython only (.pyx), contains C-level optimizations
- `@py ... @end` → Emitted to Python only (.py), for pure Python fallbacks
- Use `cdef class` for Cython extension types with `__slots__`-like memory layout
- Use `nogil` for performance-critical loops that don't touch Python objects

**Cython Conventions (@cy blocks):**
- Declare all types explicitly: `cdef float*`, `cdef size_t`, `cdef bint`
- Use `nogil` for tight loops to enable parallel execution
- Use `prange` for SIMD-parallel operations
- Non-temporal stores (`_mm_stream_si256`) for ASIO buffer writes
- 64-byte alignment (`__declspec(align(64))`) for cache-line optimization

**Python Conventions (@py blocks):**
- `__slots__` required on all classes for memory layout control
- `array.array('f')` for resonance vectors (C-level memory compatibility)
- Type hints mandatory for public methods
- 12-string vectors: always maintain length-12 arrays

**Naming:**
- Classes: PascalCase (TriHNSWNode, ResonanceField, AISM_Aizen, AsioBufferPacker)
- Functions: snake_case (apply_superposition, generate_nerve_chains)
- Dragon providers: lowercase (senryuu, urokoma, souryuu)
- C variables: snake_case with type prefix (n_nodes, field_ptr)

## Testing Guidelines

No formal test framework present. Validate via:
1. Transpile: `python ccp_transpiler_stub.py`
2. Import check: `python -c "from temp_run.main import main"`
3. Ping sequence: `python temp_run/main.py` (verify ASIO buffer output)

**Critical Test Points:**
- ResonanceVector12 always length-12
- Material matrix is 12x12 (144 elements)
- ASIO packer magic: `0x484E5357` ('HNSW')
- ASIO slot size: 64 bytes (48 bytes data + 16 bytes reserved)
- Header size: 32 bytes (magic, version, n_nodes, n_strings, timestamp, checksum)
- Harmonic peak detection threshold: >0.98 cosine similarity
- FNV-1a checksum: 64-bit hash over data portion

**ASIO Integration Tests:**
```bash
# Test packer creation and validation
python -c "from temp_run.ccp.native_asio import create_packer, validate_packet; p = create_packer(128); p.pack([0.0]*120); print(validate_packet(p.data()))"

# Test receiver with file loopback
python -c "from temp_run.ccp.native_asio import create_packer; from temp_run.src.physics.asio_receiver import create_receiver; p = create_packer(); field = p.pack([i*0.1 for i in range(120)]); r = create_receiver(loopback_file='test.asio'); import struct; struct.pack('<32s', p.data()[0:32]); open('test.asio','wb').write(p.data()); print(r.pull_processed_field(10))"
```

## Commit & Pull Request Guidelines

**Commit Format:**
```
<component>: <description>

- Specific change detail
- Impact on resonance field / cognitive loop / rendering
```

Components: `core`, `physics`, `cognition`, `rendering`, `compiler`, `ccp`, `cygemm`

**Example:**
```
physics: add ASIO echo loopback to ResonanceField

- Implemented apply_echo() to pull processed field from hardware DSP
- Enables closed-loop resonance verification
- Tested with Hardware Ping sequence (5 ticks)
```

## Agent Instructions

**When modifying CCP files:**
1. Edit the `.ccp` source directly
2. Run transpiler to update `temp_run/`
3. Test via `temp_run/main.py`

**When adding Dragon providers:**
1. Define provider class in `ccp/scriptographs.py`
2. Register via `registry.register_provider(name, instance)`
3. Map to cognitive states in `AISM_Aizen._resolve_provider_for_state()`

**Parallel Development Areas:**
- ✅ Brain (Cognitive OS): AISM_Aizen, 16-state loop (`src/cognition/aism_aizen.ccp`)
- ✅ Physics (Resonance Field): Wave superposition, ASIO integration (`src/physics/resonance_field.ccp`)
- ✅ ASIO Bridge: Native packer/receiver with 64-byte alignment (`ccp/native_asio.ccp`, `src/physics/asio_receiver.ccp`)
- ✅ Eyes (Rendering): HolographicRenderer, voxel projection (`src/rendering/holographic_renderer.ccp`)
- ⏳ Soul (MTG Tuner): Translate decklists→tension/gauge parameters
- ⏳ UI Bridge: Hypersurface bridge for visual output (`src/ui/hypersurface_bridge.ccp`)

**CCP Language Reference:**
See `C:\CCP-C-Cython-Python\README.md` for full CCP specification including:
- Block syntax (`@both`, `@cy`, `@py`, `@web`, `@end`)
- Type lowering rules (Python → Cython `cpdef`)
- HyperSurface markup (`@web` blocks)
- CLI commands (`ccp`, `ccp --recursive`, `ccp --strict-types`)
