/*
 * Copyright (c) 2026 David Baker (Delta Vector) and the Sol Mech R&D team.
 * Licensed under the Business Source License 1.1 (BSL 1.1). See LICENSE.md in the project root for license information.
 */

@both
"""
AsioBufferPacker - 64-byte aligned ASIO loopback buffer for HNSW-GE resonance field.
"""
from __future__ import annotations
from typing import Optional, Tuple
@end

@cy
# distutils: language = c
# cython: language_level=3
# cython: boundscheck=False
# cython: wraparound=False
# cython: cdivision=True

from libc.stdlib cimport malloc, free
from libc.string cimport memcpy, memset
from libc.stdint cimport uint32_t, uint64_t, uint8_t
from cpython.array cimport array

# Header is 36 bytes when serialized: IIII (16) + 4 padding + QQ (16)
HEADER_SIZE = 36

cdef struct AsioFrameHeader:
    uint32_t magic
    uint32_t version
    uint32_t n_nodes
    uint32_t n_strings
    uint64_t timestamp
    uint64_t checksum

cdef uint32_t MAGIC_NUMBER = 0x484E5357
cdef uint32_t VERSION = 1
cdef int STRINGS_PER_NODE = 12
cdef int SLOT_SIZE = 64
cdef int HEADER_SIZE_C = 36  # Serialized header size

cdef class AsioBufferPacker:
    cdef void* aligned_buffer
    cdef size_t buffer_size
    cdef size_t capacity
    cdef size_t n_nodes
    cdef AsioFrameHeader header
    
    def __cinit__(self, int capacity=1024):
        self.buffer_size = HEADER_SIZE_C + (capacity * SLOT_SIZE)
        self.aligned_buffer = malloc(self.buffer_size)
        if self.aligned_buffer == NULL:
            raise MemoryError("Failed to allocate ASIO buffer")
        memset(self.aligned_buffer, 0, self.buffer_size)
        self.capacity = capacity
        self.n_nodes = 0
        self.header.magic = MAGIC_NUMBER
        self.header.version = VERSION
        self.header.n_nodes = 0
        self.header.n_strings = STRINGS_PER_NODE
        self.header.timestamp = 0
        self.header.checksum = 0
    
    def __dealloc__(self):
        if self.aligned_buffer != NULL:
            free(self.aligned_buffer)
    
    cdef uint64_t fnv1a_hash64(self, const void* data, size_t length):
        cdef const unsigned char* ptr = <const unsigned char*>data
        cdef unsigned long long hash = 0xcbf29ce484222325ULL
        cdef size_t i
        cdef unsigned long long fnv_prime = 0x100000001b3ULL
        for i in range(length):
            hash ^= ptr[i]
            hash *= fnv_prime
        return hash
    
    def pack(self, field_data, n_nodes=None):
        cdef const float* field_ptr
        cdef size_t total_floats
        cdef size_t node_idx
        cdef int string_idx
        cdef uint8_t* slot_ptr
        cdef const void* data_start
        cdef size_t data_size
        cdef array arr
        cdef uint8_t* buf
        cdef uint32_t* u32_ptr
        cdef uint64_t* u64_ptr
        
        # Handle array.array input
        if isinstance(field_data, array):
            arr = field_data
            field_ptr = <const float*><size_t>arr.buffer_info()[0]
            total_floats = arr.buffer_info()[1]
        else:
            # Convert list to array first
            arr = array('f', field_data if isinstance(field_data, list) else list(field_data))
            field_ptr = <const float*><size_t>arr.buffer_info()[0]
            total_floats = len(arr)
        
        if n_nodes is None:
            n_nodes = total_floats // STRINGS_PER_NODE
        
        if n_nodes > self.capacity:
            raise ValueError(f"Field has {n_nodes} nodes, but capacity is {self.capacity}")
        
        self.n_nodes = n_nodes
        self.header.n_nodes = <uint32_t>n_nodes
        
        # Pack nodes into slots (header is 40 bytes)
        for node_idx in range(n_nodes):
            slot_ptr = <uint8_t*>self.aligned_buffer + HEADER_SIZE_C + (node_idx * SLOT_SIZE)
            for string_idx in range(STRINGS_PER_NODE):
                (<float*>slot_ptr)[string_idx] = field_ptr[node_idx * STRINGS_PER_NODE + string_idx]
        
        # Calculate checksum over data portion
        data_start = <const void*>(<uint8_t*>self.aligned_buffer + HEADER_SIZE_C)
        data_size = n_nodes * SLOT_SIZE
        self.header.checksum = self.fnv1a_hash64(data_start, data_size)
        
        # Manually serialize header matching C struct layout (40 bytes)
        buf = <uint8_t*>self.aligned_buffer
        u32_ptr = <uint32_t*>buf
        u32_ptr[0] = self.header.magic        # offset 0
        u32_ptr[1] = self.header.version      # offset 4
        u32_ptr[2] = self.header.n_nodes      # offset 8
        u32_ptr[3] = self.header.n_strings    # offset 12
        # offset 16-19: padding (zeroed)
        
        u64_ptr = <uint64_t*>(buf + 20)       # offset 20
        u64_ptr[0] = self.header.timestamp
        u64_ptr[1] = self.header.checksum     # offset 28
        
        # Return as bytes for Python consumption
        return bytes(<unsigned char[:self.buffer_size]>self.aligned_buffer)
    
    def data(self):
        return bytes(<unsigned char[:self.buffer_size]>self.aligned_buffer)
    
    def header_data(self):
        return {
            "magic": hex(self.header.magic),
            "version": self.header.version,
            "n_nodes": self.header.n_nodes,
            "n_strings": self.header.n_strings,
            "timestamp": self.header.timestamp,
            "checksum": hex(self.header.checksum)
        }
    
    def shift_window(self, int start_idx, int end_idx):
        cdef size_t window_size
        cdef uint8_t* buf
        cdef uint32_t* u32_ptr
        cdef uint64_t* u64_ptr
        cdef const void* data_start
        cdef size_t data_size
        if start_idx < 0 or end_idx > self.n_nodes or start_idx >= end_idx:
            raise ValueError(f"Invalid window: [{start_idx}:{end_idx}] for {self.n_nodes} nodes")
        self.n_nodes = end_idx - start_idx
        self.header.n_nodes = <uint32_t>self.n_nodes
        # Recalculate checksum for windowed data
        data_start = <const void*>(<uint8_t*>self.aligned_buffer + HEADER_SIZE_C + (start_idx * SLOT_SIZE))
        data_size = (end_idx - start_idx) * SLOT_SIZE
        self.header.checksum = self.fnv1a_hash64(data_start, data_size)
        # Write header (36 bytes)
        buf = <uint8_t*>self.aligned_buffer
        u32_ptr = <uint32_t*>buf
        u32_ptr[2] = self.header.n_nodes
        u64_ptr = <uint64_t*>(buf + 20)
        u64_ptr[1] = self.header.checksum
        window_size = HEADER_SIZE_C + ((end_idx - start_idx) * SLOT_SIZE)
        return bytes(<unsigned char[:window_size]>self.aligned_buffer)
@end

@py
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
@end

@both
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
@end