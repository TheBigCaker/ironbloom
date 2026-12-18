# Copyright (c) 2026 David Baker (Delta Vector) and the Sol Mech R&D team.
# Licensed under the Business Source License 1.1 (BSL 1.1). See LICENSE.md in the project root for license information.

"""
AsioBufferReceiver - Receives processed resonance field from ASIO hardware loopback.

This is the return path in the Hardware Ping sequence:
1. AsioBufferPacker.pack() → ASIO hardware output
2. Hardware DSP processes the resonance field
3. AsioBufferReceiver.pull_processed_field() ← ASIO hardware input

The receiver reads the processed buffer back into the Python/Cython domain,
enabling closed-loop resonance verification.
"""
from __future__ import annotations
from array import array
from typing import Optional, List

# distutils: language = c
# cython: language_level=3
# cython: boundscheck=False
# cython: wraparound=False

from libc.stdlib cimport malloc, free
from libc.string cimport memcpy, memset
from libc.stdint cimport uint32_t, uint64_t, uint8_t
from libc.stdio cimport FILE, fopen, fclose, fread, fwrite


cdef uint32_t MAGIC_NUMBER = 0x484E5357
cdef int STRINGS_PER_NODE = 12
cdef int SLOT_SIZE = 64
cdef int HEADER_SIZE = 32

cdef struct AsioFrameHeader:
    uint32_t magic
    uint32_t version
    uint32_t n_nodes
    uint32_t n_strings
    uint64_t timestamp
    uint64_t checksum

cdef class AsioBufferReceiver:
    """
    Receives processed resonance field from ASIO hardware.
    
    In production, this would interface with:
    - ASIO SDK for audio driver communication
    - Shared memory for inter-process communication
    - Memory-mapped files for kernel-mode driver output
    
    For development, supports:
    - File-based loopback (for testing)
    - Direct memory copy (for simulation)
    """
    
    cdef void* receive_buffer
    cdef size_t buffer_size
    cdef size_t capacity
    cdef bint owns_buffer
    cdef str loopback_file
    
    def __init__(self, capacity: int = 1024, loopback_file: Optional[str] = None):
        """
        Initialize receiver.
        
        Args:
            capacity: Maximum number of nodes to receive
            loopback_file: Optional file path for file-based loopback testing
        """
        self.buffer_size = HEADER_SIZE + (capacity * SLOT_SIZE)
        self.receive_buffer = malloc(self.buffer_size)
        if self.receive_buffer == NULL:
            raise MemoryError("Failed to allocate receive buffer")
        memset(self.receive_buffer, 0, self.buffer_size)
        self.owns_buffer = True
        self.capacity = capacity
        self.loopback_file = loopback_file
    
    def __dealloc__(self):
        """Free receive buffer on destruction."""
        if self.owns_buffer and self.receive_buffer != NULL:
            free(self.receive_buffer)
            self.receive_buffer = NULL
    
    cdef bint validate_header(self, const AsioFrameHeader* header) nogil:
        """Validate frame header."""
        if header.magic != MAGIC_NUMBER:
            return False
        if header.version != 1:
            return False
        if header.n_nodes > self.capacity:
            return False
        return True
    
    def pull_from_memory(self, const unsigned char[::1] source_buffer, int n_nodes):
        """
        Pull processed field from memory (simulated hardware loopback).
        
        Args:
            source_buffer: memoryview to source buffer (from AsioBufferPacker)
            n_nodes: Number of nodes to read
        
        Returns:
            array.array('f') with processed resonance data
        """
        if n_nodes > self.capacity:
            raise ValueError(f"Cannot receive {n_nodes} nodes, capacity is {self.capacity}")
        
        # Copy from source to receive buffer
        cdef size_t copy_size = HEADER_SIZE + (n_nodes * SLOT_SIZE)
        if len(source_buffer) < copy_size:
            raise ValueError(f"Source buffer too small: {len(source_buffer)} < {copy_size}")
        
        memcpy(self.receive_buffer, &source_buffer[0], copy_size)
        
        # Extract resonance data
        cdef const AsioFrameHeader* header = <const AsioFrameHeader*>self.receive_buffer
        if not self.validate_header(header):
            raise ValueError("Invalid frame header in received buffer")
        
        # Convert to Python array
        cdef object result = array('f')
        cdef size_t total_floats = n_nodes * STRINGS_PER_NODE
        result.extend([0.0] * total_floats)
        
        cdef float[::1] out_mv = result
        cdef float* out_ptr = &out_mv[0]
        cdef uint8_t* slot_ptr = <uint8_t*>self.receive_buffer + HEADER_SIZE
        cdef size_t node_idx
        cdef int string_idx
        
        for node_idx in range(n_nodes):
            for string_idx in range(STRINGS_PER_NODE):
                out_ptr[node_idx * STRINGS_PER_NODE + string_idx] = (<float*>slot_ptr)[node_idx * STRINGS_PER_NODE + string_idx]
        
        return result
    
    def pull_from_file(self, int n_nodes):
        """
        Pull processed field from file (file-based loopback).
        
        Args:
            n_nodes: Number of nodes to read
        
        Returns:
            array.array('f') with processed resonance data, or None if file not found
        """
        if self.loopback_file is None:
            return None
        
        cdef FILE* f
        cdef AsioFrameHeader header
        cdef size_t data_size
        cdef object result
        cdef size_t total_floats
        cdef float[::1] out_mv
        cdef float* out_ptr
        cdef uint8_t* slot_ptr
        cdef size_t node_idx
        cdef int string_idx

        f = fopen(self.loopback_file.encode('utf-8'), "rb")
        if f == NULL:
            return None
        
        try:
            # Read header
            if fread(&header, sizeof(AsioFrameHeader), 1, f) != 1:
                return None
            
            if not self.validate_header(&header):
                return None
            
            # Read data
            data_size = header.n_nodes * SLOT_SIZE
            if fread(<void*>(<uint8_t*>self.receive_buffer + HEADER_SIZE), 1, data_size, f) != data_size:
                return None
            
            # Convert to Python array
            result = array('f')
            total_floats = header.n_nodes * STRINGS_PER_NODE
            result.extend([0.0] * total_floats)
            
            out_mv = result
            out_ptr = &out_mv[0]
            slot_ptr = <uint8_t*>self.receive_buffer + HEADER_SIZE
            
            for node_idx in range(header.n_nodes):
                for string_idx in range(STRINGS_PER_NODE):
                    out_ptr[node_idx * STRINGS_PER_NODE + string_idx] = (<float*>slot_ptr)[node_idx * STRINGS_PER_NODE + string_idx]
            
            return result
        finally:
            fclose(f)
    
    def pull_processed_field(self, n_nodes: int) -> array:
        """
        Pull processed resonance field from hardware.
        
        This is the main entry point for the Hardware Ping echo loopback.
        
        Args:
            n_nodes: Number of nodes to receive
        
        Returns:
            array.array('f') with processed resonance data
        """
        if self.loopback_file:
            result = self.pull_from_file(n_nodes)
            if result is not None:
                return result
        
        # Default: return zero-filled array (simulates hardware passthrough)
        # In production, this would interface with ASIO driver
        return array('f', [0.0] * (n_nodes * STRINGS_PER_NODE))


cpdef object create_receiver(int capacity=1024, object loopback_file=None):
    """Factory function to create AsioBufferReceiver."""
    return AsioBufferReceiver(capacity, loopback_file)
