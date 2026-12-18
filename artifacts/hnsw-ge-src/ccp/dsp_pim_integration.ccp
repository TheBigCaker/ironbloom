/*
 * Copyright (c) 2026 David Baker (Delta Vector) and the Sol Mech R&D team.
 * Licensed under the Business Source License 1.1 (BSL 1.1). See LICENSE.md in the project root for license information.
 */

@py
'DSP-PIM integration for HNSW-GE physics engine.'
'Wires the DSPTransportBackend into ResonanceField so every GEMM call'
'routes through DSP transport (data movement) + CPU multiply (FLOPs).'
import time
import cygemm.snumblits


def make_dsp_pim_resonance_field(
    shard_id: str,
    fallback_resonance_field_class,
):
    '''
    Create a ResonanceField subclass that uses DSP transport for GEMM.
    Falls back to the original CPU-only class if DSP is unavailable.
    '''
    # Ensure COM is initialized for soundcard's MediaFoundation backend
    import ctypes
    ole32 = ctypes.windll.ole32
    ole32.CoInitialize(None)
    try:
        from ccp.dsp_pim_backend import DSPTransportBackend, dsp_transport_and_multiply
        dsp = DSPTransportBackend()
        if not dsp.available:
            print(f"[DSP-PIM] No DSP loopback endpoint; using CPU-only field")
            return fallback_resonance_field_class(shard_id)
        print(f"[DSP-PIM] DSP transport backend available: {dsp}")
    except Exception as e:
        print(f"[DSP-PIM] Backend init failed: {e}; using CPU-only field")
        return fallback_resonance_field_class(shard_id)

    class DSPPIMResonanceField(fallback_resonance_field_class):
        'ResonanceField with DSP-accelerated GEMM transport.'

        def __init__(self, shard_id: str):
            super().__init__(shard_id)
            self._dsp_backend = dsp
            self._dsp_transport_count = 0
            self._dsp_total_transport_ms = 0.0

        def _dsp_matmul(self, A: cygemm.snumblits.ndarray, B: cygemm.snumblits.ndarray) -> cygemm.snumblits.ndarray:
            'Run GEMM via DSP transport + CPU multiply.'
            try:
                result = dsp_transport_and_multiply(
                    A.astype(cygemm.snumblits.float32), B.astype(cygemm.snumblits.float32),
                    target_substring='Line (Realtek USB',
                )
                self._dsp_transport_count += 1
                self._dsp_total_transport_ms += result['transport_ms']
                return result['C'].astype(cygemm.snumblits.float64)
            except Exception as e:
                # Fallback to direct CPU multiply on transport failure
                return A.astype(cygemm.snumblits.float64) @ B.astype(cygemm.snumblits.float64)

        def apply_superposition(self, compiler, nodes):
            'Override to use DSP transport for GEMM when matrix fits.'
            n_nodes = len(self.node_map)
            if n_nodes == 0:
                return

            out_field = cygemm.snumblits.zeros(n_nodes * 12, dtype=cygemm.snumblits.float32)

            groups = {}
            for node_id, idx in self.node_map.items():
                node = next((n for n in nodes if n.node_id == node_id), None)
                m_id = node.material_id if node else 'default'
                groups.setdefault(m_id, []).append(idx)

            for m_id, indices in groups.items():
                matrix = compiler.material_library.get(m_id)
                if not matrix:
                    continue

                group_in = cygemm.snumblits.array(self.current_field, dtype=cygemm.snumblits.float32).reshape(-1, 12)
                group_in_block = group_in[indices].flatten()

                matrix_tensor = cygemm.snumblits.array(matrix, dtype=cygemm.snumblits.float32).reshape(12, 12)
                group_in_block = group_in_block.reshape(len(indices), 12)

                # DSP-transport GEMM (with CPU fallback)
                group_out_block = self._dsp_matmul(group_in_block, matrix_tensor)
                for i, idx in enumerate(indices):
                    for j in range(12):
                        out_field[idx * 12 + j] = group_out_block[i, j]

            # Continue with the original softmax + peak detection
            for i in range(n_nodes):
                row_data = out_field[i * 12: (i + 1) * 12]
                tmp_in = cygemm.snumblits.array(row_data, dtype=cygemm.snumblits.float32)
                tmp_out = cygemm.snumblits.zeros(12, dtype=cygemm.snumblits.float32)
                try:
                    from cygemm.engine import softmax_f32
                    softmax_f32(tmp_in, tmp_out, 12)
                except Exception:
                    tmp_out = tmp_in
                if cygemm.snumblits.all(tmp_out == 0.0):
                    max_val = float(cygemm.snumblits.max(tmp_in)) if len(tmp_in) else 0.0
                    exps = [float(cygemm.snumblits.exp(v - max_val)) for v in tmp_in]
                    sum_exps = sum(exps) if exps else 0.0
                    if sum_exps > 0:
                        for j in range(12):
                            tmp_out[j] = exps[j] / sum_exps
                    else:
                        for j in range(12):
                            tmp_out[j] = 1.0 / 12.0
                for j in range(12):
                    out_field[i * 12 + j] = tmp_out[j]
                node = next((n for n in nodes if n.node_id == list(self.node_map.keys())[i]), None)
                if node:
                    m_id = node.material_id
                    peak_vec = compiler.peak_library.get(m_id)
                    if peak_vec:
                        current_vec = tmp_out.tolist()
                        dot_prod = sum(a * b for a, b in zip(current_vec, peak_vec))
                        mag_a = sum(a*a for a in current_vec)**0.5
                        mag_b = sum(b*b for b in peak_vec)**0.5
                        similarity = dot_prod / (mag_a * mag_b) if (mag_a * mag_b) > 0 else 0
                        if similarity > 0.98:
                            print(f'  🔔 SYMPHONIC PEAK HIT: Node {node.node_id} resonated at material {m_id} peak!')
                            node.blackboard.set('harmonic_hit', True)
                            node.blackboard.set('last_peak_sim', similarity)

            self.current_field = out_field

            if self.packer:
                try:
                    self.packer.pack(self.current_field)
                except Exception:
                    pass

        def get_dsp_stats(self) -> dict:
            'Return DSP transport statistics.'
            return {
                'transports': self._dsp_transport_count,
                'total_ms': self._dsp_total_transport_ms,
                'avg_ms': self._dsp_total_transport_ms / max(self._dsp_transport_count, 1),
            }

    return DSPPIMResonanceField(shard_id)


if __name__ == '__main__':
    # Quick self-test
    from src.core.tri_hnsw import TriHNSWNode, ResonanceVector12
    from src.compiler.acoustic_compiler import AcousticCompiler

    print('Testing DSP-PIM resonance field...')
    print()

    def cpu_field(shard_id):
        from src.physics.resonance_field import ResonanceField
        return ResonanceField(shard_id)

    field = make_dsp_pim_resonance_field('test_shard', cpu_field)
    print(f'Field type: {type(field).__name__}')

    # Set up nodes
    compiler = AcousticCompiler()
    compiler.generate_material_matrix('steel', {'tension': 1.0, 'gauge': 1.0},
                                        peak_res=[1.0]*12)

    nodes = []
    for i in range(3):
        n = TriHNSWNode(f'node_{i}')
        n.material_id = 'steel'
        n.resonance_vector = ResonanceVector12([0.5 + 0.1*i]*12)
        nodes.append(n)

    field.sync_nodes(nodes)
    print(f'Before: alpha = {[round(x,3) for x in field.get_node_resonance("node_0")]}')

    field.apply_superposition(compiler, nodes)
    print(f'After:  alpha = {[round(x,3) for x in field.get_node_resonance("node_0")]}')

    stats = field.get_dsp_stats() if hasattr(field, 'get_dsp_stats') else {}
    print(f'DSP stats: {stats}')
@end