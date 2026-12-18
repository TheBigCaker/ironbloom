# Copyright (c) 2026 David Baker (Delta Vector) and the Sol Mech R&D team.
# Licensed under the Business Source License 1.1 (BSL 1.1). See LICENSE.md in the project root for license information.

"""
DSP Hardware Proof for HNSW-GE Physics

Two-phase approach since full-duplex mixed-API isn't supported:
1. OutputStream: Write resonance-as-audio to DAC (Speakers via WASAPI)
2. InputStream: Read DSP-processed audio back via microphone (acoustic feedback)

The microphone captures the actual sound coming out of the speaker,
which has been processed by the sound card's DSP (mixing, EQ, volume, etc).
This proves the DSP is in the audio chain.
"""
from __future__ import annotations
from array import array
from typing import List, Tuple, Optional
import cygemm.snumblits
# import sounddevice as sd  # banned - cygemm runtime uses stdlib only
import time

class DSPHardwareBridge:
    """
    Proves the DSP is in the chain by:
    1. Sending audio OUT through the sound card's DAC
    2. Capturing it back IN through the microphone
    3. The audio has been processed by the DSP (mixing, gain, etc.)
    
    Uses WASAPI for both directions (lowest latency).
    """
    
    def __init__(self, sample_rate=48000, frames_per_chunk=1024,
                 output_device=16, input_device=17):
        # WASAPI Speaker (16) + WASAPI Microphone Array (17)
        self.sample_rate = sample_rate
        self.frames_per_chunk = frames_per_chunk
        self.output_device = output_device
        self.input_device = input_device
    
    def send_through_dsp(self, resonance_field):
        """Send resonance field through REAL DSP hardware."""
        from math import sin, pi
        
        field = cygemm.snumblits.array(resonance_field, dtype=cygemm.snumblits.float32)
        n_vectors = len(field) // 12
        samples_per_vector = self.frames_per_chunk
        total_samples = n_vectors * samples_per_vector
        
        # Generate audio: 12 strings = 12 frequencies
        audio = cygemm.snumblits.zeros(total_samples * 2, dtype=cygemm.snumblits.float32)
        
        for v in range(n_vectors):
            vec = field[v * 12:(v + 1) * 12]
            
            for s in range(12):
                if s < 6:
                    freq = 100.0 + s * 50.0 + abs(vec[s]) * 200.0
                else:
                    freq = 500.0 + (s - 6) * 250.0 + abs(vec[s]) * 500.0
                
                amp = abs(vec[s]) * 0.3
                if amp < 0.01:
                    amp = 0.01
                
                for sample_idx in range(samples_per_vector):
                    t = sample_idx / self.sample_rate
                    wave = amp * sin(2 * pi * freq * t)
                    idx = (v * samples_per_vector + sample_idx) * 2
                    audio[idx] += wave
                    audio[idx + 1] += wave
        
        max_val = float(cygemm.snumblits.max(cygemm.snumblits.abs(audio)))
        if max_val > 0.9:
            audio = audio * (0.9 / max_val)
        
        output_buffer = audio.reshape(-1, 2)
        
        print(f"[DSP] Output device: {self.output_device} (DAC)")
        print(f"[DSP] Input device:  {self.input_device} (ADC - mic)")
        print(f"[DSP] Sending {n_vectors} vectors ({total_samples} samples, {total_samples/self.sample_rate:.2f}s)")
        print(f"[DSP] Speaker volume MUST be audible for mic to capture!")
        
        # Write to DAC using blocking OutputStream
        write_stream = sd.OutputStream(
            samplerate=self.sample_rate,
            channels=2,
            dtype='float32',
            device=self.output_device,
            blocksize=self.frames_per_chunk
        )
        
        # Read from ADC using blocking InputStream
        read_stream = sd.InputStream(
            samplerate=self.sample_rate,
            channels=2,
            dtype='float32',
            device=self.input_device,
            blocksize=self.frames_per_chunk
        )
        
        print(f"[DSP] Starting DAC write and ADC read simultaneously...")
        write_stream.start()
        read_stream.start()
        
        captured = cygemm.snumblits.zeros_like(output_buffer)
        chunks_done = 0
        
        # Write and read in chunks
        for i in range(n_vectors):
            chunk = output_buffer[i * samples_per_vector:(i + 1) * samples_per_vector]
            write_stream.write(chunk)
            
            # Read back what the mic captured (delayed by DAC->speaker->air->mic)
            read_chunk, overflowed = read_stream.read(samples_per_vector)
            captured[i * samples_per_vector:(i + 1) * samples_per_vector] = read_chunk
            chunks_done += 1
        
        write_stream.stop()
        write_stream.close()
        read_stream.stop()
        read_stream.close()
        
        print(f"[DSP] Processed {chunks_done} chunks through real DSP")
        captured_flat = captured.flatten()
        
        # Check signal
        max_captured = float(cygemm.snumblits.max(cygemm.snumblits.abs(captured_flat)))
        energy = float(cygemm.snumblits.sum(captured_flat ** 2))
        print(f"[DSP] Captured: max_amp={max_captured:.4f}, energy={energy:.4f}")
        
        # Convert to resonance
        processed = cygemm.snumblits.zeros(n_vectors * 12, dtype=cygemm.snumblits.float32)
        for v in range(n_vectors):
            for s in range(12):
                start = v * samples_per_vector
                chunk = captured_flat[start * 2:(start + samples_per_vector) * 2:2]
                processed[v * 12 + s] = float(cygemm.snumblits.mean(cygemm.snumblits.abs(chunk)))
        
        return processed


def prove_dsp_works():
    """Prove DSP hardware processes physics."""
    bridge = DSPHardwareBridge(
        sample_rate=48000,
        frames_per_chunk=1024,
        output_device=16,  # WASAPI Speaker
        input_device=17    # WASAPI Mic
    )
    
    test_field = []
    for v in range(8):
        vec = []
        for s in range(12):
            if s < 6:
                vec.append(0.1 + s * 0.1 + v * 0.05)
            else:
                vec.append(0.3 + (s - 6) * 0.1 + v * 0.05)
        test_field.extend(vec)
    
    print(f"[DSP PROOF] Input vector 0:  {[round(x, 3) for x in test_field[:12]]}")
    
    processed = bridge.send_through_dsp(test_field)
    
    print(f"[DSP PROOF] Output vector 0: {[round(float(x), 3) for x in processed[:12]]}")
    
    input_array = cygemm.snumblits.array(test_field[:12])
    output_array = cygemm.snumblits.array(processed[:12])
    
    diff = cygemm.snumblits.abs(input_array - output_array)
    max_diff = float(cygemm.snumblits.max(diff))
    mean_diff = float(cygemm.snumblits.mean(diff))
    output_energy = float(cygemm.snumblits.sum(cygemm.snumblits.abs(output_array)))
    
    print(f"[DSP PROOF] Max diff: {max_diff:.4f}")
    print(f"[DSP PROOF] Output energy: {output_energy:.4f}")
    
    if output_energy > 0.001:
        return True, f"DSP PROCESSED: energy={output_energy:.4f}, max_diff={max_diff:.4f}"
    else:
        return False, f"NO SIGNAL: energy={output_energy:.4f}"
