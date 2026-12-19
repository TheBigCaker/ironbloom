# Copyright (c) 2026 David Baker (Delta Vector) and the Sol Mech R&D team.
# Licensed under the Business Source License 1.1 (BSL 1.1). See LICENSE.md in the project root for license information.


from array import array
from typing import List, Dict, Optional
import math
import cygemm.snumblits
try:
    from cygemm.kernel import sgemm_f32
    from cygemm.engine import softmax_f32
    from cygemm.tricore_pim_dispatcher import TriCorePimDispatcher, initialize_tricore_dispatch, pin_model_weights_to_vram
except ImportError:
    sgemm_f32 = None
    softmax_f32 = None
    TriCorePimDispatcher = None
    
    def initialize_tricore_dispatch(): pass
    def pin_model_weights_to_vram(*args): pass
from src.core.tri_hnsw import TriHNSWNode, ResonanceVector12

class ResonanceField:
    """
    The ResonanceField is the physics engine of HNSW-GE.
    It treats the world as a global wave superposition where interactions
    are solved as matrix operations over the 12-string resonance vectors.
    """
    __slots__ = ('shard_id', 'current_field', 'node_map', 'packer', 'receiver', 'use_hardware_dsp', 'dsp_session', 'dsp_stream', 'dispatcher')

    def __init__(self, shard_id: str, use_hardware_dsp: bool = True):
        self.shard_id = shard_id
        self.use_hardware_dsp = use_hardware_dsp
        self.dsp_session = None
        # The field is a flat float32 buffer of size [N_nodes * 12]
        self.current_field: array = array('f')
        self.node_map: Dict[str, int] = {} # node_id -> index in the field buffer

        # INTEGRATION: CythOS Tri-Core Hardware Dispatcher
        initialize_tricore_dispatch()
        if TriCorePimDispatcher:
            self.dispatcher = TriCorePimDispatcher()
        else:
            self.dispatcher = None

        # INTEGRATION: Apex Buffer Packer for ASIO Loopback / vRDMA
        try:
            from ccp.native_asio import AsioBufferPacker
            self.packer = AsioBufferPacker()
        except ImportError:
            self.packer = None

        # INTEGRATION: Apex Buffer Receiver for ASIO Loopback
        try:
            from src.physics.asio_receiver import AsioBufferReceiver
            self.receiver = AsioBufferReceiver()
        except ImportError:
            self.receiver = None

        if self.use_hardware_dsp:
            try:
                from ccp.hnswge_userlib import HnswGeDriver
                print("[DSP] Connecting to custom HnswGeAudio kernel driver...")
                self.dsp_session = HnswGeDriver.open()
                # 2 channels (stereo max) for loopback engagement
                self.dsp_stream = self.dsp_session.register_session(sample_rate=48000, num_channels=2)
                print("[DSP] Successfully initialized custom HNSW-GE kernel driver.")
            except Exception as e:
                print(f"[WARN] Failed to initialize custom driver: {e}. Falling back to CythOS.")
                self.use_hardware_dsp = False

    def close(self):
        """
        Closes the hardware DSP session if active.
        """
        if self.dsp_session:
            try:
                self.dsp_session.close()
            except Exception:
                pass
            self.dsp_session = None

    def sync_nodes(self, nodes: List[TriHNSWNode]):
        """
        Updates the field state to match the current set of active nodes.
        """
        self.node_map = {node.node_id: i for i, node in enumerate(nodes)}
        n_nodes = len(nodes)

        # Initialize field with current node resonance values
        data = []
        for node in nodes:
            data.extend(node.resonance_vector.to_list())

        self.current_field = array('f', data)

    def apply_superposition(self, compiler: 'AcousticCompiler', nodes: List[TriHNSWNode]):
        """
        Computes the new field state via material-grouped wave superposition
        and detects non-linear harmonic peaks.
        Leverages CythOS Tri-Core Dispatcher and VRAM pinned matrices.
        """
        n_nodes = len(self.node_map)
        if n_nodes == 0:
            return

        out_field = array('f', [0.0] * (n_nodes * 12))

        # 1. Group nodes by material_id
        groups: Dict[str, List[int]] = {}
        for node_id, idx in self.node_map.items():
            node = next((n for n in nodes if n.node_id == node_id), None)
            m_id = node.material_id if node else "default"
            groups.setdefault(m_id, []).append(idx)

        # 2. Process each material group via GEMM
        for m_id, indices in groups.items():
            matrix = compiler.material_library.get(m_id)
            if not matrix:
                continue
                
            # PIN TO VRAM via CythOS (Zero PCIe Latency physics)
            pin_model_weights_to_vram(m_id, matrix)

            group_in = array('f')
            for idx in indices:
                group_in.extend(self.current_field[idx * 12 : (idx + 1) * 12])

            group_out = array('f', [0.0] * (len(indices) * 12))

            if self.use_hardware_dsp and self.dsp_session:
                try:
                    # Perform matrix multiplication on the physical Realtek DSP silently
                    A_tensor = cygemm.snumblits.array(group_in, dtype=cygemm.snumblits.float64).reshape(len(indices), 12)
                    B_tensor = cygemm.snumblits.array(matrix, dtype=cygemm.snumblits.float64).reshape(12, 12)
                    
                    if self.dispatcher:
                        C_tensor = self.dispatcher.matmul(A_tensor, B_tensor)
                    else:
                        C_tensor = cygemm.snumblits.dot(A_tensor, B_tensor)
                    group_out = array('f', C_tensor.flatten().astype(cygemm.snumblits.float32).tolist())
                except Exception as e:
                    print(f"[WARN] Hardware DSP matmul failed: {e}. Falling back to CythOS/numpy.")
                    if self.dispatcher:
                        self.dispatcher.matmul(group_in, matrix, group_out, backend="auto")
                    else:
                        A_tensor = cygemm.snumblits.array(group_in, dtype=cygemm.snumblits.float64).reshape(len(indices), 12)
                        B_tensor = cygemm.snumblits.array(matrix, dtype=cygemm.snumblits.float64).reshape(12, 12)
                        C_tensor = cygemm.snumblits.dot(A_tensor, B_tensor)
                        group_out = array('f', C_tensor.flatten().astype(cygemm.snumblits.float32).tolist())
            else:
                # CythOS Tri-Core Dispatcher automatically routes to NPU/iGPU/CPU
                if self.dispatcher:
                    self.dispatcher.matmul(group_in, matrix, group_out, backend="auto")
                else:
                    A_tensor = cygemm.snumblits.array(group_in, dtype=cygemm.snumblits.float64).reshape(len(indices), 12)
                    B_tensor = cygemm.snumblits.array(matrix, dtype=cygemm.snumblits.float64).reshape(12, 12)
                    C_tensor = cygemm.snumblits.dot(A_tensor, B_tensor)
                    group_out = array('f', C_tensor.flatten().astype(cygemm.snumblits.float32).tolist())

            for i, idx in enumerate(indices):
                for j in range(12):
                    out_field[idx * 12 + j] = group_out[i * 12 + j]

        # 3. Normalize and Detect Harmonics
        for i in range(n_nodes):
            row_data = out_field[i * 12 : (i + 1) * 12]
            tmp_in = array('f', row_data)
            tmp_out = array('f', [0.0] * 12)
            try:
                softmax_f32(tmp_in, tmp_out, 12)
            except Exception:
                pass

            if all(v == 0.0 for v in tmp_out):
                max_val = max(tmp_in) if tmp_in else 0.0
                exps = [math.exp(v - max_val) for v in tmp_in]
                sum_exps = sum(exps)
                if sum_exps > 0:
                    for j in range(12):
                        tmp_out[j] = exps[j] / sum_exps
                else:
                    for j in range(12):
                        tmp_out[j] = 1.0 / 12.0

            for j in range(12):
                out_field[i * 12 + j] = tmp_out[j]

            # SYMPHONIC PEAK DETECTION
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

                    if similarity > 0.98: # 98% alignment = Harmonic Peak
                        node.blackboard.set("harmonic_hit", True)
                        node.blackboard.set("last_peak_sim", similarity)

        self.current_field = out_field

        if self.packer:
            self.packer.pack(self.current_field)

    def apply_echo(self, n_nodes: int):
        """
        The Return Path: Pulls processed resonance from hardware and updates the field.
        """
        if not self.receiver:
            return

        processed_field = self.receiver.pull_processed_field(n_nodes)
        if len(processed_field) != n_nodes * 12:
            return
        # With no hardware loopback attached the receiver hands back a zero-filled
        # passthrough buffer; assigning it blanks the field and the renderer then
        # projects nothing. Keep the CPU superposition result in that case.
        if not any(processed_field):
            return
        self.current_field = processed_field

    def get_node_resonance(self, node_id: str) -> List[float]:
        """
        Returns the current resonance state of a specific node.
        """
        idx = self.node_map.get(node_id)
        if idx is None:
            return [0.0] * 12
        return self.current_field[idx * 12 : (idx + 1) * 12]

    def __repr__(self) -> str:
        return f"ResonanceField(shard={self.shard_id}, nodes={len(self.node_map)})"

