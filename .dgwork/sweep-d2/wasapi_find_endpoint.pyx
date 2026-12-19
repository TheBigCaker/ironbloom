# Copyright (c) 2026 David Baker (Delta Vector) and the Sol Mech R&D team.
# Licensed under the Business Source License 1.1 (BSL 1.1). See LICENSE.md in the project root for license information.

"""
Enumerate all render endpoints and test which ones support WASAPI loopback.
Then run the DSP proof on whichever one works.
"""
import ctypes
import struct
import cygemm.snumblits
import time

ole32 = ctypes.windll.ole32
ole32.CoInitializeEx(None, 0x2)

CLSID_MMDeviceEnumerator = "{BCDE0395-E52F-467C-8E3D-C4579291692E}"
IID_IMMDeviceEnumerator = "{A95664D2-9614-4F35-A746-DE8DB63617E6}"
IID_IMMDeviceCollection = "{0BD7A1BE-7A1A-44DB-8397-CC5392387B5E}"
IID_IMMDevice = "{D666063F-1587-4E43-81F1-B948E807363F}"
IID_IAudioClient = "{1CB9AD4C-DBFA-4C32-B178-C2F568A703B2}"
IID_IMMEndpoint = "{1BE09788-6894-4089-8586-9A2A6C265AC5}"

CLSCTX_ALL = 23
AUDCLNT_SHAREMODE_SHARED = 0
AUDCLNT_STREAMFLAGS_LOOPBACK = 0x00020000
EDataFlow_eRender = 0
DEVICE_STATE_ACTIVE = 0x00000001

def guid_to_bytes(guid_str):
    parts = guid_str.replace('{', '').replace('}', '').split('-')
    data1 = struct.pack('<I', int(parts[0], 16))
    data2 = struct.pack('<H', int(parts[1], 16))
    data3 = struct.pack('<H', int(parts[2], 16))
    data4 = bytes.fromhex(parts[3] + parts[4])
    return data1 + data2 + data3 + data4

CLSID_bytes = guid_to_bytes(CLSID_MMDeviceEnumerator)
IID_enum_bytes = guid_to_bytes(IID_IMMDeviceEnumerator)
IID_coll_bytes = guid_to_bytes(IID_IMMDeviceCollection)
IID_dev_bytes = guid_to_bytes(IID_IMMDevice)
IID_ac_bytes = guid_to_bytes(IID_IAudioClient)
IID_endpoint_bytes = guid_to_bytes(IID_IMMEndpoint)

def call_vtable(obj, idx, restype, *argtypes):
    vtable_ptr = ctypes.cast(obj, ctypes.POINTER(ctypes.c_void_p))[0]
    vtable = ctypes.cast(vtable_ptr, ctypes.POINTER(ctypes.c_void_p))
    func = vtable[idx]
    functype = ctypes.WINFUNCTYPE(restype, ctypes.c_void_p, *argtypes)
    return functype(func)

def call_method(obj, idx, argtypes, *args):
    restype = ctypes.c_long  # HRESULT
    func = call_vtable(obj, idx, restype, *argtypes)
    return func(obj, *args)

def com_release(ptr):
    """Call IUnknown::Release via vtable."""
    if ptr:
        func = call_vtable(ptr, 2, ctypes.c_ulong)
        func(ptr)

# 1. Create enumerator
enum_ptr = ctypes.c_void_p()
hr = ole32.CoCreateInstance(CLSID_bytes, None, CLSCTX_ALL, IID_enum_bytes, ctypes.byref(enum_ptr))
if hr != 0:
    print(f"[FAIL] CoCreateInstance: 0x{hr & 0xFFFFFFFF:08X}")
    exit(1)

# 2. EnumAudioEndpoints(eRender, DEVICE_STATE_ACTIVE)
coll_ptr = ctypes.c_void_p()
hr = call_method(enum_ptr, 3, (ctypes.c_uint32, ctypes.c_uint32, ctypes.POINTER(ctypes.c_void_p)),
                EDataFlow_eRender, DEVICE_STATE_ACTIVE, ctypes.byref(coll_ptr))
if hr != 0:
    print(f"[FAIL] EnumAudioEndpoints: 0x{hr & 0xFFFFFFFF:08X}")
    exit(1)

# 3. GetCount
count = ctypes.c_uint32()
hr = call_method(coll_ptr, 3, (ctypes.POINTER(ctypes.c_uint32),), ctypes.byref(count))
print(f"Found {count.value} render endpoints")

# 4. For each endpoint, get ID and test loopback
class WAVEFORMATEX(ctypes.Structure):
    _pack_ = 1
    _fields_ = [
        ('wFormatTag', ctypes.c_uint16),
        ('nChannels', ctypes.c_uint16),
        ('nSamplesPerSec', ctypes.c_uint32),
        ('nAvgBytesPerSec', ctypes.c_uint32),
        ('nBlockAlign', ctypes.c_uint16),
        ('wBitsPerSample', ctypes.c_uint16),
        ('cbSize', ctypes.c_uint16),
    ]

print()
print("Testing each endpoint for loopback support:")
print("-" * 60)

vtable_coll = ctypes.cast(coll_ptr, ctypes.POINTER(ctypes.c_void_p))[0]
vtable_coll_arr = ctypes.cast(vtable_coll, ctypes.POINTER(ctypes.c_void_p))

Item_fn = ctypes.WINFUNCTYPE(ctypes.c_long, ctypes.c_void_p, ctypes.c_uint32, ctypes.POINTER(ctypes.c_void_p))(vtable_coll_arr[4])

GetId_proto = ctypes.WINFUNCTYPE(
    ctypes.c_long, ctypes.c_void_p, ctypes.POINTER(ctypes.c_wchar_p)
)

working_endpoints = []

for i in range(count.value):
    device = ctypes.c_void_p()
    hr = Item_fn(coll_ptr, i, ctypes.byref(device))
    if hr != 0 or not device.value:
        continue

    # Get device ID via GetId
    vtable_dev = ctypes.cast(device, ctypes.POINTER(ctypes.c_void_p))[0]
    vtable_dev_arr = ctypes.cast(vtable_dev, ctypes.POINTER(ctypes.c_void_p))

    id_ptr = ctypes.c_wchar_p()
    GetId = ctypes.WINFUNCTYPE(ctypes.c_long, ctypes.c_void_p, ctypes.POINTER(ctypes.c_wchar_p))(vtable_dev_arr[5])
    hr = GetId(device, ctypes.byref(id_ptr))
    device_id = id_ptr.value if id_ptr.value else "?"
    ole32.CoTaskMemFree(id_ptr)

    # Try Activate(IID_IAudioClient)
    render_ac = ctypes.c_void_p()
    vtable_dev_arr = ctypes.cast(vtable_dev, ctypes.POINTER(ctypes.c_void_p))
    Activate = ctypes.WINFUNCTYPE(
        ctypes.c_long, ctypes.c_void_p, ctypes.c_char_p, ctypes.c_uint32, ctypes.c_void_p, ctypes.POINTER(ctypes.c_void_p)
    )(vtable_dev_arr[3])
    hr = Activate(device, IID_ac_bytes, CLSCTX_ALL, None, ctypes.byref(render_ac))
    if hr != 0 or not render_ac.value:
        com_release(device)
        continue

    # Get mix format
    mix_fmt_ptr = ctypes.POINTER(WAVEFORMATEX)()
    vtable_ac = ctypes.cast(render_ac, ctypes.POINTER(ctypes.c_void_p))[0]
    vtable_ac_arr = ctypes.cast(vtable_ac, ctypes.POINTER(ctypes.c_void_p))
    GetMixFormat = ctypes.WINFUNCTYPE(
        ctypes.c_long, ctypes.c_void_p, ctypes.POINTER(ctypes.POINTER(WAVEFORMATEX))
    )(vtable_ac_arr[8])
    hr = GetMixFormat(render_ac, ctypes.byref(mix_fmt_ptr))
    if hr != 0 or not mix_fmt_ptr:
        com_release(render_ac)
        com_release(device)
        continue
    fmt = mix_fmt_ptr[0]
    ole32.CoTaskMemFree(mix_fmt_ptr)

    # Now activate second IAudioClient for LOOPBACK CAPTURE
    capture_ac = ctypes.c_void_p()
    hr = Activate(device, IID_ac_bytes, CLSCTX_ALL, None, ctypes.byref(capture_ac))
    if hr != 0 or not capture_ac.value:
        com_release(render_ac)
        com_release(device)
        continue

    # Try Initialize CAPTURE with LOOPBACK
    mix_fmt = WAVEFORMATEX()
    mix_fmt.wFormatTag = fmt.wFormatTag
    mix_fmt.nChannels = fmt.nChannels
    mix_fmt.nSamplesPerSec = fmt.nSamplesPerSec
    mix_fmt.nAvgBytesPerSec = fmt.nAvgBytesPerSec
    mix_fmt.nBlockAlign = fmt.nBlockAlign
    mix_fmt.wBitsPerSample = fmt.wBitsPerSample
    mix_fmt.cbSize = fmt.cbSize

    vtable_cac = ctypes.cast(capture_ac, ctypes.POINTER(ctypes.c_void_p))[0]
    vtable_cac_arr = ctypes.cast(vtable_cac, ctypes.POINTER(ctypes.c_void_p))
    Init_cap = ctypes.WINFUNCTYPE(
        ctypes.c_long,
        ctypes.c_void_p,
        ctypes.c_uint32, ctypes.c_uint32,
        ctypes.c_int64, ctypes.c_int64,
        ctypes.POINTER(WAVEFORMATEX),
        ctypes.c_void_p
    )(vtable_cac_arr[3])

    hr = Init_cap(capture_ac, AUDCLNT_SHAREMODE_SHARED, AUDCLNT_STREAMFLAGS_LOOPBACK,
                  10000000, 0, ctypes.byref(mix_fmt), None)

    supports_loopback = (hr == 0)

    # Cleanup
    if supports_loopback:
        # Stop both
        Stop_proto = ctypes.WINFUNCTYPE(ctypes.c_long, ctypes.c_void_p)
        Stop_proto(vtable_ac_arr[10])(render_ac)
        Stop_proto(vtable_cac_arr[10])(capture_ac)
        working_endpoints.append((device_id, fmt.nSamplesPerSec, fmt.nChannels, fmt.nBlockAlign))
        print(f"  [{i}] {device_id[:60]}...")
        print(f"       Format: {fmt.nSamplesPerSec}Hz, {fmt.nChannels}ch, {fmt.wBitsPerSample}bit")
        print(f"       LOOPBACK SUPPORTED (0x{hr & 0xFFFFFFFF:08X})")
    else:
        print(f"  [{i}] {device_id[:60]}...")
        print(f"       Format: {fmt.nSamplesPerSec}Hz, {fmt.nChannels}ch")
        print(f"       LOOPBACK NOT SUPPORTED (0x{hr & 0xFFFFFFFF:08X})")

    com_release(render_ac)
    com_release(capture_ac)
    com_release(device)

com_release(coll_ptr)
com_release(enum_ptr)

print()
print("=" * 60)
print(f"Working endpoints (loopback supported): {len(working_endpoints)}")
for ep in working_endpoints:
    print(f"  - {ep[0]}")
    print(f"    {ep[1]}Hz, {ep[2]}ch")

ole32.CoUninitialize()