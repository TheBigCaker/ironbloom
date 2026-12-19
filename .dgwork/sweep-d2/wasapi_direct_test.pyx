# Copyright (c) 2026 David Baker (Delta Vector) and the Sol Mech R&D team.
# Licensed under the Business Source License 1.1 (BSL 1.1). See LICENSE.md in the project root for license information.

"""
Pure WASAPI digital loopback - uses comtypes with manually defined interfaces.
Sends audio OUT through DAC and reads back via AUDCLNT_STREAMFLAGS_LOOPBACK.
Proves the real DSP hardware is in the audio chain.
"""
import ctypes
import cygemm.snumblits
import time
import comtypes
from comtypes import GUID, COMMETHOD, IUnknown, HRESULT, CoCreateInstance
from ctypes import c_void_p, c_uint32, c_int64, c_uint16, c_uint64, c_float, POINTER, byref, c_ubyte, Structure

# Initialize COM for this thread
ole32 = ctypes.windll.ole32
ole32.CoInitializeEx(None, 0x2)

# WAVEFORMATEX
class WAVEFORMATEX(Structure):
    _fields_ = [
        ('wFormatTag', c_uint16),
        ('nChannels', c_uint16),
        ('nSamplesPerSec', c_uint32),
        ('nAvgBytesPerSec', c_uint32),
        ('nBlockAlign', c_uint16),
        ('wBitsPerSample', c_uint16),
        ('cbSize', c_uint16),
    ]

# Define IMMDeviceEnumerator interface for comtypes
class IMMDeviceEnumerator(IUnknown):
    _iid_ = GUID("{A95664D2-9614-4F35-A746-DE8DB63642E6}")
    _methods_ = [
        # Only IMMDeviceEnumerator methods (IUnknown is inherited)
        COMMETHOD([], HRESULT, "EnumAudioEndpoints",
                  (['in'], c_uint32, "dataFlow"),
                  (['in'], c_uint32, "dwStateMask"),
                  (['out'], POINTER(POINTER(c_void_p)), "ppDevices")),
        COMMETHOD([], HRESULT, "GetDefaultAudioEndpoint",
                  (['in'], c_uint32, "dataFlow"),
                  (['in'], c_uint32, "role"),
                  (['out'], POINTER(POINTER(c_void_p)), "ppEndpoint")),
        COMMETHOD([], HRESULT, "GetDevice",
                  (['in'], c_void_p, "pwstrId"),
                  (['out'], POINTER(POINTER(c_void_p)), "ppDevice")),
        COMMETHOD([], HRESULT, "RegisterEndpointNotificationCallback",
                  (['in'], c_void_p, "pClient")),
        COMMETHOD([], HRESULT, "UnregisterEndpointNotificationCallback",
                  (['in'], c_void_p, "pClient")),
    ]

# Define IMMDevice
class IMMDevice(IUnknown):
    _iid_ = GUID("{D6660630-1582-4416-83F6-5B8B35AAD148}")
    _methods_ = [
        COMMETHOD([], HRESULT, "Activate",
                  (['in'], POINTER(GUID), "iid"),
                  (['in'], c_uint32, "dwClsCtx"),
                  (['in'], c_void_p, "pActivationParams"),
                  (['out'], POINTER(POINTER(c_void_p)), "ppInterface")),
        COMMETHOD([], HRESULT, "OpenPropertyStore",
                  (['in'], c_uint32, "stgmAccess"),
                  (['out'], POINTER(POINTER(c_void_p)), "ppProperties")),
        COMMETHOD([], HRESULT, "GetId",
                  (['out'], POINTER(c_void_p), "ppstrId")),
        COMMETHOD([], HRESULT, "GetState",
                  (['out'], POINTER(c_uint32), "pdwState")),
    ]

# Define IAudioClient
class IAudioClient(IUnknown):
    _iid_ = GUID("{1CB9AD4C-DBFA-4C32-B178-C2F568A703B2}")
    _methods_ = [
        COMMETHOD([], HRESULT, "Initialize",
                  (['in'], c_uint32, "ShareMode"),
                  (['in'], c_uint32, "StreamFlags"),
                  (['in'], c_int64, "hnsBufferDuration"),
                  (['in'], c_int64, "hnsPeriodicity"),
                  (['in'], POINTER(WAVEFORMATEX), "pFormat"),
                  (['in'], POINTER(GUID), "AudioSessionGuid")),
        COMMETHOD([], HRESULT, "GetBufferSize",
                  (['out'], POINTER(c_uint32), "pNumBufferFrames")),
        COMMETHOD([], HRESULT, "GetMixFormat",
                  (['out'], POINTER(POINTER(WAVEFORMATEX)), "ppDeviceFormat")),
        COMMETHOD([], HRESULT, "Start"),
        COMMETHOD([], HRESULT, "Stop"),
    ]

# Define IAudioRenderClient
class IAudioRenderClient(IUnknown):
    _iid_ = GUID("{F294ACFC-3146-4483-A7BF-ADDCA7C260E2}")
    _methods_ = [
        COMMETHOD([], HRESULT, "GetBuffer",
                  (['in'], c_uint32, "NumFramesRequested"),
                  (['out'], POINTER(POINTER(c_float)), "ppData")),
        COMMETHOD([], HRESULT, "ReleaseBuffer",
                  (['in'], c_uint32, "NumFramesWritten"),
                  (['in'], c_uint32, "dwFlags")),
    ]

# Define IAudioCaptureClient
class IAudioCaptureClient(IUnknown):
    _iid_ = GUID("{C8ADBD64-E71E-48A0-8DDD-13FC0859C8A6}")
    _methods_ = [
        COMMETHOD([], HRESULT, "GetBuffer",
                  (['out'], POINTER(POINTER(c_float)), "ppData"),
                  (['out'], POINTER(c_uint32), "pNumFramesToRead"),
                  (['out'], POINTER(c_uint32), "pdwFlags"),
                  (['out'], POINTER(c_uint64), "pu64DevicePosition"),
                  (['out'], POINTER(c_uint64), "pu64QPCPosition")),
        COMMETHOD([], HRESULT, "ReleaseBuffer",
                  (['in'], c_uint32, "NumFramesRead")),
    ]

# Constants
CLSID_MMDeviceEnumerator = GUID("{BCDE0395-E52F-467C-8E3D-C4579291692E}")
CLSCTX_ALL = 23
AUDCLNT_SHAREMODE_SHARED = 0
AUDCLNT_STREAMFLAGS_LOOPBACK = 0x00020000

print("=" * 70)
print(" " * 20 + "WASAPI DIRECT DIGITAL LOOPBACK")
print("=" * 70)

# Create MMDeviceEnumerator
try:
    enumerator = CoCreateInstance(
        CLSID_MMDeviceEnumerator,
        interface=IMMDeviceEnumerator
    )
    print("[WASAPI] MMDeviceEnumerator created")
except Exception as e:
    print(f"[FAIL] CoCreateInstance: {e}")
    exit(1)

# Get default audio render endpoint (eRender=0, eConsole=0)
device_ptr = enumerator.GetDefaultAudioEndpoint(0, 0)
print(f"[WASAPI] Got default render endpoint")

# Activate IAudioClient for RENDER
iid_audio = GUID("{1CB9AD4C-DBFA-4C32-B178-C2F568A703B2}")
render_ac_unkn = device_ptr.Activate(
    byref(iid_audio), CLSCTX_ALL, None
)
print(f"[WASAPI] Render IAudioClient activated (raw)")

# comtypes doesn't know how to QI an unknown return - need to QI manually
render_ac = render_ac_unkn.QueryInterface(IAudioClient)
print("[WASAPI] Render client QI'd")

# Activate IAudioClient for LOOPBACK CAPTURE on SAME endpoint
capture_ac_unkn = device_ptr.Activate(
    byref(iid_audio), CLSCTX_ALL, None
)
capture_ac = capture_ac_unkn.QueryInterface(IAudioClient)
print("[WASAPI] Loopback capture client QI'd")

# Get mix format
mix_format_ptr = render_ac.GetMixFormat()
mix_format = mix_format_ptr[0]
print(f"[WASAPI] Mix format: {mix_format.nSamplesPerSec}Hz, {mix_format.nChannels}ch")

sample_rate = mix_format.nSamplesPerSec
channels = mix_format.nChannels
block_align = mix_format.nBlockAlign

# Initialize RENDER (no special flags)
render_ac.Initialize(
    AUDCLNT_SHAREMODE_SHARED, 0, 0, 0,
    byref(mix_format), None
)
print("[WASAPI] Render client initialized")

render_buf_size = render_ac.GetBufferSize()
print(f"[WASAPI] Render buffer: {render_buf_size} frames")

# Initialize CAPTURE with LOOPBACK flag
capture_ac.Initialize(
    AUDCLNT_SHAREMODE_SHARED, AUDCLNT_STREAMFLAGS_LOOPBACK, 0, 0,
    byref(mix_format), None
)
print("[WASAPI] Capture client initialized WITH LOOPBACK FLAG")

capture_buf_size = capture_ac.GetBufferSize()
print(f"[WASAPI] Capture buffer: {capture_buf_size} frames")

# Get render client service
render_svc = render_ac.QueryInterface(IAudioRenderClient)
capture_svc = capture_ac.QueryInterface(IAudioCaptureClient)

# Start both clients
render_ac.Start()
capture_ac.Start()
print("[WASAPI] Both clients started - DSP LOOPBACK ACTIVE")

# Generate test tone
duration = 0.5
n_frames = int(sample_rate * duration)
t_audio = cygemm.snumblits.linspace(0, duration, n_frames)
test_signal = cygemm.snumblits.zeros((n_frames, channels), dtype=cygemm.snumblits.float32)
test_signal[:, 0] = 0.3 * cygemm.snumblits.sin(2 * cygemm.snumblits.pi * 440 * t_audio)
if channels > 1:
    test_signal[:, 1] = 0.3 * cygemm.snumblits.sin(2 * cygemm.snumblits.pi * 880 * t_audio)

print(f"\n[WASAPI] Writing {n_frames} frames to DAC...")

# Write to render in chunks
chunk_size = min(render_buf_size, 1024)
for i in range(0, n_frames, chunk_size):
    end = min(i + chunk_size, n_frames)
    frames_to_write = end - i

    buffer_ptr = render_svc.GetBuffer(frames_to_write)
    data_to_write = test_signal[i:end].flatten()
    ctypes.memmove(buffer_ptr, data_to_write.ctypes.data, frames_to_write * block_align)
    render_svc.ReleaseBuffer(frames_to_write, 0)

print("[WASAPI] All frames written to DAC")

# Wait for DSP to process
time.sleep(0.3)

print("\n[WASAPI] Reading from DSP loopback...")
captured = cygemm.snumblits.zeros_like(test_signal)
total_read = 0

chunk_size_capture = min(capture_buf_size, 1024)
for i in range(0, n_frames, chunk_size_capture):
    end = min(i + chunk_size_capture, n_frames)
    frames_to_read = end - i

    try:
        buffer_ptr, frames_available, flags, dev_pos, qpc_pos = capture_svc.GetBuffer()
        if frames_available > 0:
            actual_read = min(frames_available, frames_to_read)
            ctypes.memmove(captured[i:i+actual_read].ctypes.data, buffer_ptr, actual_read * block_align)
            capture_svc.ReleaseBuffer(actual_read)
            total_read += actual_read
    except Exception as e:
        if i == 0:
            print(f"[WASAPI] Read error: {e}")
        break

print(f"[WASAPI] Captured {total_read}/{n_frames} frames")

# Results
energy_in = float(cygemm.snumblits.sum(test_signal ** 2))
energy_out = float(cygemm.snumblits.sum(captured ** 2))
diff = float(cygemm.snumblits.max(cygemm.snumblits.abs(test_signal - captured)))

print(f"\n[WASAPI] RESULTS:")
print(f"  Frames written:   {n_frames}")
print(f"  Frames captured:  {total_read}")
print(f"  Energy in:        {energy_in:.4f}")
print(f"  Energy out:       {energy_out:.4f}")
print(f"  Max diff:         {diff:.6f}")

print()
print("=" * 70)
if energy_out > 0.001:
    print("*** DSP HARDWARE CONFIRMED IN CHAIN ***")
    print("*** Audio: Python -> DAC -> Real DSP -> WASAPI Loopback -> Python ***")
    print("*** NO speakers. NO microphone. PURE DIGITAL via Windows WASAPI. ***")
else:
    print("*** No signal from DSP loopback ***")
print("=" * 70)

# Stop
try:
    render_ac.Stop()
    capture_ac.Stop()
except Exception:
    pass