# Copyright (c) 2026 David Baker (Delta Vector) and the Sol Mech R&D team.
# Licensed under the Business Source License 1.1 (BSL 1.1). See LICENSE.md in the project root for license information.

"""
AsioBufferPacker - 64-byte aligned ASIO loopback buffer for HNSW-GE resonance field.
"""
from __future__ import annotations
from typing import Optional, Tuple


class AsioBufferPacker:
    """Python fallback - same interface as Cython version."""
    
    MAGIC_NUMBER = 0x484E5357
    VERSION = 1
    STRINGS_PER_NODE = 12
    SLOT_SIZE = 64
    HEADER_SIZE = 40  # C struct alignment: IIII + 4 padding + QQ
    
    def __init__(self, capacity: int = 1024):
        self.capacity = capacity
        self.n_nodes = 0
        self.buffer = bytearray(self.HEADER_SIZE + (capacity * self.SLOT_SIZE))
        self._write_header()
    
    def _write_header(self, timestamp: int = 0, checksum: int = 0):
        import struct
        # 40 bytes: IIII + 4 bytes padding + QQ
        header = struct.pack('<IIII4xQQ', self.MAGIC_NUMBER, self.VERSION, self.n_nodes, self.STRINGS_PER_NODE, timestamp, checksum)
        self.buffer[0:len(header)] = header
    
    def _fnv1a_hash64(self, data: bytes) -> int:
        hash_value = 0xcbf29ce484222325
        fnv_prime = 0x100000001b3
        for byte in data:
            hash_value ^= byte
            hash_value = (hash_value * fnv_prime) & 0xFFFFFFFFFFFFFFFF
        return hash_value
    
    def pack(self, field_data, n_nodes: Optional[int] = None) -> bytes:
        import struct
        data = field_data.tolist() if hasattr(field_data, 'tolist') else list(field_data)
        if n_nodes is None:
            n_nodes = len(data) // self.STRINGS_PER_NODE
        if n_nodes > self.capacity:
            raise ValueError(f"Field has {n_nodes} nodes, but capacity is {self.capacity}")
        self.n_nodes = n_nodes
        for node_idx in range(n_nodes):
            slot_start = self.HEADER_SIZE + (node_idx * self.SLOT_SIZE)
            struct.pack_into('<12f', self.buffer, slot_start, *data[node_idx * self.STRINGS_PER_NODE:(node_idx + 1) * self.STRINGS_PER_NODE])
        data_portion = bytes(self.buffer[self.HEADER_SIZE:self.HEADER_SIZE + (n_nodes * self.SLOT_SIZE)])
        checksum = self._fnv1a_hash64(data_portion)
        self._write_header(checksum=checksum)
        return bytes(self.buffer)
    
    def data(self) -> bytes:
        return bytes(self.buffer)
    
    def header_data(self) -> dict:
        import struct
        magic, version, n_nodes, n_strings, _, timestamp, checksum = struct.unpack('<IIII4xQQ', self.buffer[0:self.HEADER_SIZE])
        return {"magic": hex(magic), "version": version, "n_nodes": n_nodes, "n_strings": n_strings, "timestamp": timestamp, "checksum": hex(checksum)}
    
    def shift_window(self, start_idx: int, end_idx: int) -> bytes:
        import struct
        if start_idx < 0 or end_idx > self.n_nodes or start_idx >= end_idx:
            raise ValueError(f"Invalid window: [{start_idx}:{end_idx}] for {self.n_nodes} nodes")
        self.n_nodes = end_idx - start_idx
        window_data = bytes(self.buffer[self.HEADER_SIZE:self.HEADER_SIZE + (self.n_nodes * self.SLOT_SIZE)])
        checksum = self._fnv1a_hash64(window_data)
        self._write_header(checksum=checksum)
        window_size = self.HEADER_SIZE + ((end_idx - start_idx) * self.SLOT_SIZE)
        return bytes(self.buffer[0:window_size])

def create_packer(capacity: int = 1024) -> AsioBufferPacker:
    return AsioBufferPacker(capacity)

def validate_packet(buffer: bytes) -> Tuple[bool, str]:
    import struct
    HEADER_SIZE = 36
    SLOT_SIZE = 64
    if len(buffer) < HEADER_SIZE:
        return False, "Buffer too small for header"
    # Layout: IIII (offset 0-15) + 4 padding (offset 16-19) + QQ (offset 20-35)
    magic, version, n_nodes, n_strings = struct.unpack('<IIII', buffer[0:16])
    timestamp, stored_checksum = struct.unpack('<QQ', buffer[20:36])
    if magic != 0x484E5357:
        return False, f"Invalid magic number: {hex(magic)}"
    if version != 1:
        return False, f"Unsupported version: {version}"
    data_start = HEADER_SIZE
    # For windowed buffers, use the actual buffer size minus header
    # For full buffers, use n_nodes * SLOT_SIZE
    data_size = n_nodes * SLOT_SIZE
    actual_data_size = len(buffer) - data_start
    # Use the smaller of the two (handles windowed buffers)
    check_size = min(data_size, actual_data_size)
    if check_size < SLOT_SIZE:
        return False, f"Buffer too small for {n_nodes} nodes"
    hash_value = 0xcbf29ce484222325
    fnv_prime = 0x100000001b3
    for byte in buffer[data_start:data_start + check_size]:
        hash_value ^= byte
        hash_value = (hash_value * fnv_prime) & 0xFFFFFFFFFFFFFFFF
    if hash_value != stored_checksum:
        return False, f"Checksum mismatch: calculated {hex(hash_value)}, stored {hex(stored_checksum)}"
    return True, "Valid packet"
