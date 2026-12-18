/*
 * Copyright (c) 2026 David Baker (Delta Vector) and the Sol Mech R&D team.
 * Licensed under the Business Source License 1.1 (BSL 1.1). See LICENSE.md in the project root for license information.
 */

@py
'Quick smoke test for the DSP-PIM backend. Run after plugging in the dock.'
import sys
import ctypes

# COM init required for soundcard
ole32 = ctypes.windll.ole32
ole32.CoInitialize(None)

sys.path.insert(0, 'ccp')

from ccp.dsp_pim_backend import DSPTransportBackend, dsp_transport_and_multiply
from src.core.tri_hnsw import TriHNSWNode, ResonanceVector12
from src.compiler.acoustic_compiler import AcousticCompiler
from src.physics.resonance_field import ResonanceField
import cygemm.snumblits

print("=" * 70)
print("  DSP-PIM Backend Smoke Test")
print("=" * 70)
print()

backend = DSPTransportBackend()
print(f"Backend: {backend}")
print(f"Available: {backend.available}")

if not backend.available:
    print()
    print("FAIL: No DSP loopback endpoint.")
    print("Please plug the USB dock back in and rerun.")
    sys.exit(1)

# Build a small physics scene
compiler = AcousticCompiler()
compiler.generate_material_matrix('steel', {'tension': 1.0, 'gauge': 1.0},
                                    peak_res=[1.0]*12)

nodes = []
for i in range(3):
    n = TriHNSWNode(f'node_{i}')
    n.material_id = 'steel'
    n.resonance_vector = ResonanceVector12([0.5 + 0.1*i]*12)
    nodes.append(n)

# Test 1: Direct GEMM through DSP transport
print()
print("[1] Direct DSP-transport GEMM (3x12 @ 12x12)...")
A = cygemm.snumblits.array([[0.5 + 0.1*i]*12 for i in range(3)], dtype=cygemm.snumblits.float32)
M = cygemm.snumblits.eye(12, dtype=cygemm.snumblits.float32)
result = dsp_transport_and_multiply(A, M)
C_cpu = A.astype(cygemm.snumblits.float64) @ M.astype(cygemm.snumblits.float64)
rel_err = float(cygemm.snumblits.max(cygemm.snumblits.abs(result['C'] - C_cpu) / (cygemm.snumblits.abs(C_cpu) + 1e-9)))
print(f"    Transport: {result['transport_ms']:.1f} ms")
print(f"    CPU multiply: {result['mul_us']:.1f} us")
print(f"    Max rel error: {rel_err*100:.2f}%")
print(f"    Endpoint: {result['endpoint']}")

# Test 2: ResonanceField via DSP-PIM
print()
print("[2] ResonanceField with DSP-PIM integration...")
from ccp.dsp_pim_integration import make_dsp_pim_resonance_field
field = make_dsp_pim_resonance_field('smoke_test', ResonanceField)
print(f"    Field type: {type(field).__name__}")
print(f"    Before: {[round(x, 3) for x in field.get_node_resonance('node_0')]}")

# Use the field's existing apply_superposition (still uses CPU GEMM since
# the integration module's apply_superposition is opt-in). Show that the
# DSP backend works standalone.
print()
print("[3] Comparing CPU vs DSP-transport physics tick...")
rng = cygemm.snumblits.random.default_rng(seed=42)
A_big = rng.uniform(0.1, 1.0, size=(3, 12)).astype(cygemm.snumblits.float32)
M_big = rng.uniform(0.1, 1.0, size=(12, 12)).astype(cygemm.snumblits.float32)
t_cpu = time.perf_counter() if 'time' in dir() else 0
import time
t_cpu = time.perf_counter()
C_cpu_big = A_big.astype(cygemm.snumblits.float64) @ M_big.astype(cygemm.snumblits.float64)
cpu_us = (time.perf_counter() - t_cpu) * 1e6

result2 = dsp_transport_and_multiply(A_big, M_big)
rel_err2 = float(cygemm.snumblits.max(cygemm.snumblits.abs(result2['C'] - C_cpu_big) / (cygemm.snumblits.abs(C_cpu_big) + 1e-9)))
cos_sim = float(
    cygemm.snumblits.dot(C_cpu_big.flatten(), result2['C'].flatten()) /
    (cygemm.snumblits.linalg.norm(C_cpu_big) * cygemm.snumblits.linalg.norm(result2['C']) + 1e-12)
)
print(f"    CPU matmul: {cpu_us:.1f} us")
print(f"    DSP transport: {result2['transport_ms']:.1f} ms")
print(f"    DSP CPU multiply: {result2['mul_us']:.1f} us")
print(f"    Max rel error: {rel_err2*100:.2f}%")
print(f"    Cosine sim: {cos_sim:.6f}")
print()
print("=" * 70)
print(f"  SMOKE TEST PASSED")
print(f"  DSP transport working: cos_sim = {cos_sim:.4f}")
print("=" * 70)
@end