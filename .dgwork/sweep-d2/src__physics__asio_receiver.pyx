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


class AsioBufferReceiver:
    """
    Python fallback implementation for testing and development.
    
    Provides the same interface as the Cython version for file-based
    and memory-based loopback testing.
    """
    
    MAGIC_NUMBER = 0x484E5357
    VERSION = 1
    STRINGS_PER_NODE = 12
    SLOT_SIZE = 64
    HEADER_SIZE = 32
    
    def __init__(self, capacity: int = 1024, loopback_file: Optional[str] = None):
        """Initialize receiver."""
        self.capacity = capacity
        self.loopback_file = loopback_file
        self.buffer = bytearray(self.HEADER_SIZE + (capacity * self.SLOT_SIZE))
    
    def _read_header(self, buffer: bytes) -> dict:
        """Read and validate frame header."""
        import struct
        magic, version, n_nodes, n_strings, timestamp, checksum = struct.unpack(
            '<IIIQQ', buffer[0:self.HEADER_SIZE]
        )
        
        if magic != self.MAGIC_NUMBER:
            raise ValueError(f"Invalid magic number: {hex(magic)}")
        if version != self.VERSION:
            raise ValueError(f"Unsupported version: {version}")
        
        return {
            "magic": hex(magic),
            "version": version,
            "n_nodes": n_nodes,
            "n_strings": n_strings,
            "timestamp": timestamp,
            "checksum": hex(checksum)
        }
    
    def pull_from_memory(self, source_buffer: memoryview, n_nodes: int) -> array:
        """Pull processed field from memory."""
        if n_nodes > self.capacity:
            raise ValueError(f"Cannot receive {n_nodes} nodes, capacity is {self.capacity}")
        
        # Copy from source
        copy_size = self.HEADER_SIZE + (n_nodes * self.SLOT_SIZE)
        if len(source_buffer) < copy_size:
            raise ValueError(f"Source buffer too small: {len(source_buffer)} < {copy_size}")
        
        self.buffer[0:copy_size] = bytes(source_buffer[0:copy_size])
        
        # Read header
        header = self._read_header(bytes(self.buffer[0:self.HEADER_SIZE]))
        
        # Extract resonance data
        import struct
        result = array('f')
        for node_idx in range(header["n_nodes"]):
            slot_start = self.HEADER_SIZE + (node_idx * self.SLOT_SIZE)
            node_data = struct.unpack('<12f', self.buffer[slot_start:slot_start + 48])
            result.extend(node_data)
        
        return result
    
    def pull_from_file(self, n_nodes: int) -> Optional[array]:
        """Pull processed field from file."""
        if self.loopback_file is None:
            return None
        
        try:
            with open(self.loopback_file, 'rb') as f:
                buffer = f.read()
            
            if len(buffer) < self.HEADER_SIZE:
                return None
            
            header = self._read_header(buffer[0:self.HEADER_SIZE])
            
            import struct
            result = array('f')
            for node_idx in range(header["n_nodes"]):
                slot_start = self.HEADER_SIZE + (node_idx * self.SLOT_SIZE)
                node_data = struct.unpack('<12f', buffer[slot_start:slot_start + 48])
                result.extend(node_data)
            
            return result
        except FileNotFoundError:
            return None
    
    def pull_processed_field(self, n_nodes: int) -> array:
        """
        Pull processed resonance field from hardware.
        
        Main entry point for Hardware Ping echo loopback.
        """
        if self.loopback_file:
            result = self.pull_from_file(n_nodes)
            if result is not None:
                return result
        
        # Default: zero-filled array (simulates hardware passthrough)
        return array('f', [0.0] * (n_nodes * self.STRINGS_PER_NODE))

def create_receiver(capacity: int = 1024, loopback_file: Optional[str] = None) -> AsioBufferReceiver:
    """Factory function to create AsioBufferReceiver."""
    return AsioBufferReceiver(capacity, loopback_file)
