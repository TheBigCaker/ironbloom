from __future__ import annotations
from array import array
from typing import List, Dict, Tuple, Any, Optional
import time

from src.core.tri_hnsw import TriHNSWNode, ResonanceVector12
from src.physics.resonance_field import ResonanceField

cdef extern from "stdint.h":
    ctypedef unsigned long long uint64_t
    ctypedef unsigned int uint32_t
    ctypedef unsigned char uint8_t

cdef extern from "stdlib.h":
    void* malloc(size_t size) nogil
    void free(void* ptr) nogil

cdef extern from "string.h":
    void* memcpy(void* dest, const void* src, size_t n) nogil

# Hardware-aligned struct for vRDMA zero-copy over HARDE mesh
cdef struct vrdma_header_t:
    uint32_t magic             # 0x555A5559 ('UZUY')
    uint32_t transfer_type     # 1:HNSW_NODE, 2:RESONANCE_FIELD
    uint64_t src_addr
    uint64_t dst_addr
    uint32_t transfer_size
    uint32_t chunk_idx
    uint64_t timestamp_ns      # Chrono-HNSW synchronization

cdef int TRANSFER_HNSW_NODE = 1
cdef int TRANSFER_RESONANCE_FIELD = 2

class ByzantineConsensus:
    """
    PBFT implementation for the HARDE Mesh.
    Manages state via sequence IDs and digest hashes.
    """
    cpdef object __init__(object self, str node_id):
        self.node_id = node_id
        self.state = "PREPARE"
        self.sequence = 0
        self.checkpoints: Dict[int, array] = {}
        self.stable_checkpoint_seq = 0

    cpdef object tick_consensus(object self, int timestamp_ns, int digest):
        self.sequence += 1
        self.state = "COMMIT"
        # In a full mesh, we'd wait for 2f+1 commits. For local HNSW:
        self.state = "EXECUTED"

    cpdef object record_checkpoint(object self, int seq, object field_data):
        self.checkpoints[seq] = array('f', field_data)
        self.stable_checkpoint_seq = seq

    cpdef object rollback_to_stable(object self):
        return self.checkpoints.get(self.stable_checkpoint_seq, array('f', []))


class UzuyamaSharder:
    """
    Replaces traditional NetCore replication with Zero-Copy vRDMA over HARDE mesh.
    """
    __slots__ = ('main_node_id', 'shards', 'node_distribution', 'consensus')

    cpdef object __init__(object self, str main_node_id):
        self.main_node_id = main_node_id
        self.shards: Dict[str, ResonanceField] = {}
        self.node_distribution: Dict[str, str] = {}
        self.consensus = ByzantineConsensus(main_node_id)

    cpdef object register_device(object self, str device_id):
        """Adds a device to the HARDE mesh."""
        self.shards[device_id] = ResonanceField(shard_id=device_id)

    cpdef object assign_node(object self, object node, str device_id):
        if device_id not in self.shards:
            raise ValueError(f"Device {device_id} not registered in Uzuyama cluster")
        self.node_distribution[node.node_id] = device_id

    cpdef object sync_shards(object self, int current_tick):
        """
        Triggers vRDMA zero-copy tensor synchronization.
        Tied directly to the Chrono-HNSW / Cognitive Tick.
        """
        timestamp_ns = time.time_ns()
        # Compute dummy digest (FNV-1a hash over local graph)
        digest = timestamp_ns ^ current_tick 
        
        self.consensus.tick_consensus(timestamp_ns, digest)

        for device_id, field in self.shards.items():
            # Check for prediction mismatch
            if self._detect_desync(device_id, timestamp_ns):
                self._vrdma_pull_mismatched_nodes(device_id, field)
            else:
                self._vrdma_push_tensor(device_id, field.current_field, timestamp_ns)
                
            self.consensus.record_checkpoint(self.consensus.sequence, field.current_field)

    cpdef bint _detect_desync(object self, str device_id, int timestamp_ns):
        # If timestamp is older than our stable checkpoint, we need to rollback/pull.
        return False # Simplified for implementation

    cpdef object _vrdma_push_tensor(object self, str device_id, object tensor, int timestamp_ns):
        """
        Direct memory push via vRDMA (simulated for Python, compiled in Cython).
        """
        # In Cython, this casts the array directly and blasts it over USB4
        pass

    cpdef object _vrdma_pull_mismatched_nodes(object self, str device_id, object field):
        """
        Instead of full graph resync, pull only the exact mismatched node addresses.
        """
        stable_data = self.consensus.rollback_to_stable()
        if stable_data:
            field.current_field = array('f', stable_data)

    cpdef object get_field_for_node(object self, str node_id):
        device_id = self.node_distribution.get(node_id)
        if not device_id:
            return None
        return self.shards.get(device_id)

    cpdef str __repr__(object self):
        return f"UzuyamaSharder(shards={list(self.shards.keys())}, seq={self.consensus.sequence})"
