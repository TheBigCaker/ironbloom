# HNSW-GE: Hierarchical Navigable Small World Cognitive Physics Engine

HNSW-GE is a cognitive physics engine that combines Hierarchical Navigable Small World graphs with 12-string resonance vectors, ASIO hardware loopback, and holographic voxel rendering. 

This repository includes a custom kernel-mode audio driver (`HnswGeAudio`) that enables silent, hardware-level routing and digital loopback for high-dimensional wave calculations.

---

## Repository Structure

```
HNSW-GE/
├── ccp/
│   ├── hnswge_driver.c               # Kernel-mode WDF Control Device implementation
│   ├── hnswge_driver.h               # Device and IOCTL definitions
│   ├── hnswge_userlib.py             # User-space ctypes Python wrapper for the driver
│   ├── native_asio.ccp               # ASIO buffer packer (64-byte aligned, Cython)
│   ├── native_db.py                  # SQLite event storage wrapper
│   └── scriptographs.py              # Dragon blueprint execution registry
├── src/
│   ├── core/tri_hnsw.ccp             # TriHNSWGraph, TriHNSWNode, ResonanceVector12
│   ├── physics/
│   │   ├── resonance_field.ccp       # Wave superposition, DSP session orchestration
│   │   └── asio_receiver.ccp         # Hardware loopback receiver (Cython)
│   ├── cognition/aism_aizen.ccp      # 16-state cognitive loop & blueprint execution
│   └── compiler/acoustic_compiler.ccp # Material matrix generator & peak detector
├── driver_matmul_proof.py            # Silent driver-based matmul verification script
├── driver_physics_proof.py           # Silent driver-based resonance physics loop verification
├── run_dsp_loop.py                   # Driver-based physics loop runner
├── main.ccp                          # Entry point: hardware ping sequence orchestration
└── setup.py                          # Cython extension compilation configurations
```

---

## Silent Kernel Driver: `HnswGeAudio`

To execute calculations silently using the hardware sub-system without blasting audio through physical speakers, the repository includes a custom Windows WDF Control Device driver (`HnswGeAudio`).

### Driver Architecture & Capabilities
1. **KMDF Control Device**: Communicates with user-space via IOCTLs (pushing/pulling float32 sample blocks).
2. **Codec-Level Muting**: On initialization, the driver queries the HDAudio bus interface (`GUID_HDAUDIO_BUS_INTERFACE_V2`) and sends hardware-level verbs directly to the Realtek codec to:
   - **Mute physical speaker pin complexes** (Node `0x14`, `0x15`, `0x1A`, `0x1B`, `0x21`).
   - **Enable internal digital loopback** (Vendor Node `0x20` processing coefficient `0x0C` -> `0x0002`).
3. **Stoppable Lifecycle**: Properly registers unload handlers so the service can be stopped and restarted dynamically without requiring a system reboot.

### How to Install and Run the Driver
1. Open an elevated Command Prompt or PowerShell (Run as Administrator).
2. Copy the driver binary to the drivers folder:
   ```cmd
   copy ccp\driver_install\HnswGeAudio.sys C:\Windows\System32\drivers\
   ```
3. Register the service:
   ```cmd
   sc create HnswGeAudio type=kernel binPath=C:\Windows\System32\drivers\HnswGeAudio.sys
   ```
4. Start the service:
   ```cmd
   sc start HnswGeAudio
   ```
5. (Optional) Stop the service:
   ```cmd
   sc stop HnswGeAudio
   ```

---

## Verification Scripts

Two silent verification scripts are provided to test the system integrity:

### 1. Matrix Multiplication (Matmul) Test
Verifies that multi-tone encoded matrix multiplication is properly routed and captured via the driver interface.
```cmd
python driver_matmul_proof.py
```
* **Expected Result**: Matrix $C_{dsp}$ is decoded via FFT and compared to $A \times B$ computed on the CPU. Output is 100% silent, with maximum relative error $< 1\%$ and cosine similarity $> 0.99999$.

### 2. Resonance Field Physics Test
Verifies the complete physics superposition loop (GEMM + softmax + peak detection) routed silently through the driver.
```cmd
python driver_physics_proof.py
```
* **Expected Result**: Node resonance states are updated, mapped to 12 distinct frequency tones, pushed to the driver session, pulled back, and verified with a cosine similarity of $1.000000$ in absolute silence.

---

## Development and Compilation

To transpile `.ccp` source files into Python and Cython:
```cmd
ccp C:/HNSW-GE --recursive
```

To build Cython extensions (`.pyx` -> `.pyd`):
```cmd
python setup.py build_ext --inplace
```
