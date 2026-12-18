# Copyright (c) 2026 David Baker (Delta Vector) and the Sol Mech R&D team.
# Licensed under the Business Source License 1.1 (BSL 1.1). See LICENSE.md in the project root for license information.

"""
Enumerate ALL render endpoints and find one that supports WASAPI loopback.
"""
import ctypes

CLSID_MMDeviceEnumerator = bytes([0x95, 0x03, 0xDE, 0xBC, 0x2F, 0xE5, 0x7C, 0x46,
                                  0x8E, 0x3D, 0xC4, 0x57, 0x92, 0x91, 0x69, 0x2E])
IID_IMMDeviceEnumerator = bytes([0xD2, 0x64, 0x56, 0xA9, 0x14, 0x96, 0x35, 0x4F,
                                  0xA7, 0x46, 0xDE, 0x8D, 0xB6, 0x36, 0x17, 0xE6])
IID_IMMDeviceCollection = bytes([0x0B, 0xD7, 0xA1, 0xBE, 0x7A, 0x1A, 0x44, 0xDB,
                                  0x83, 0x97, 0xCC, 0x53, 0x92, 0x38, 0x7B, 0x5E])
IID_IMMDevice = bytes([0x3F, 0x06, 0x66, 0xD6, 0x87, 0x15, 0x43, 0x4E,
                        0x81, 0xF1, 0xB9, 0x48, 0xE8, 0x07, 0x36, 0x3F])
IID_IAudioClient = bytes([0x4C, 0xAD, 0xB9, 0x1C, 0xFA, 0xDB, 0x32, 0x4C,
                         0xB1, 0x78, 0xC2, 0xF5, 0x68, 0xA7, 0x03, 0xB2])

CLSCTX_ALL = 23
AUDCLNT_SHAREMODE_SHARED = 0
AUDCLNT_STREAMFLAGS_LOOPBACK = 0x00020000


class WAVEFORMATEX(ctypes.Structure):
    _fields_ = [
        ('wFormatTag', ctypes.c_uint16),
        ('nChannels', ctypes.c_uint16),
        ('nSamplesPerSec', ctypes.c_uint32),
        ('nAvgBytesPerSec', ctypes.c_uint32),
        ('nBlockAlign', ctypes.c_uint16),
        ('wBitsPerSample', ctypes.c_uint16),
        ('cbSize', ctypes.c_uint16),
    ]


def com_release(ptr):
    """Release COM object."""
    if ptr:
        vtbl = ctypes.cast(ptr, ctypes.POINTER(ctypes.c_void_p))[0]
        vtbl_arr = ctypes.cast(vtbl, ctypes.POINTER(ctypes.c_void_p))
        Release = ctypes.WINFUNCTYPE(ctypes.c_ulong, ctypes.c_void_p)(vtbl_arr[2])
        Release(ptr)


ole32 = ctypes.windll.ole32
ole32.CoInitializeEx(None, 0x2)

# Create enumerator
enum_ptr = ctypes.c_void_p()
ole32.CoCreateInstance(CLSID_MMDeviceEnumerator, None, CLSCTX_ALL,
                       IID_IMMDeviceEnumerator, ctypes.byref(enum_ptr))

# EnumAudioEndpoints(eRender=0, DEVICE_STATE_ACTIVE=1) - vtable[3]
vtbl = ctypes.cast(enum_ptr, ctypes.POINTER(ctypes.c_void_p))[0]
vtbl_arr = ctypes.cast(vtbl, ctypes.POINTER(ctypes.c_void_p))
EnumEndpoints = ctypes.WINFUNCTYPE(
    ctypes.c_long, ctypes.c_void_p, ctypes.c_uint32, ctypes.c_uint32, ctypes.POINTER(ctypes.c_void_p)
)(vtbl_arr[3])

coll_ptr = ctypes.c_void_p()
EnumEndpoints(enum_ptr, 0, 1, ctypes.byref(coll_ptr))

# GetCount - vtable[3] (QI, AddRef, Release, GetCount)
coll_vtbl = ctypes.cast(coll_ptr, ctypes.POINTER(ctypes.c_void_p))[0]
coll_vtbl_arr = ctypes.cast(coll_vtbl, ctypes.POINTER(ctypes.c_void_p))
GetCount = ctypes.WINFUNCTYPE(ctypes.c_long, ctypes.c_void_p, ctypes.POINTER(ctypes.c_uint32))(coll_vtbl_arr[3])
count = ctypes.c_uint32()
GetCount(coll_ptr, ctypes.byref(count))
print(f"Found {count.value} render endpoints\n")

# Item(n) - vtable[4]
Item = ctypes.WINFUNCTYPE(
    ctypes.c_long, ctypes.c_void_p, ctypes.c_uint32, ctypes.POINTER(c_void_p if False else ctypes.c_void_p)
)(coll_vtbl_arr[4])

# GetId - vtable[3] on IMMDevice
GetId = ctypes.WINFUNCTYPE(
    ctypes.c_long, ctypes.c_void_p, ctypes.POINTER(ctypes.c_wchar_p)
)

print("Testing each render endpoint for WASAPI LOOPBACK support:")
print("=" * 70)

working = []

for i in range(count.value):
    device_ptr = ctypes.c_void_p()
    print(f"  Calling Item({i})...")
    hr = Item(coll_ptr, i, ctypes.byref(device_ptr))
    print(f"  Item({i}) returned: 0x{hr & 0xFFFFFFFF:08X}, ptr={device_ptr.value}")
    if hr != 0 or not device_ptr.value:
        print(f"  Skipping {i}")
        continue

    device_id = f"endpoint_{i}"
    print(f"    Device ptr: {device_ptr.value:#x}")

    # Activate IAudioClient
    print(f"    Activating render IAudioClient...")
    dev_vtbl = ctypes.cast(device_ptr, ctypes.POINTER(ctypes.c_void_p))[0]
    dev_vtbl_arr = ctypes.cast(dev_vtbl, ctypes.POINTER(ctypes.c_void_p))
    Activate = ctypes.WINFUNCTYPE(
        ctypes.c_long, ctypes.c_void_p, ctypes.c_char_p, ctypes.c_uint32, ctypes.c_void_p, ctypes.POINTER(ctypes.c_void_p)
    )(dev_vtbl_arr[3])

    render_ac = ctypes.c_void_p()
    hr = Activate(device_ptr, IID_IAudioClient, CLSCTX_ALL, None, ctypes.byref(render_ac))
    print(f"    Activate render: 0x{hr & 0xFFFFFFFF:08X}, ptr={render_ac.value if render_ac else None}")
    if hr != 0 or not render_ac.value:
        com_release(device_ptr)
        continue

    print(f"    Activating capture IAudioClient...")
    capture_ac = ctypes.c_void_p()
    hr = Activate(device_ptr, IID_IAudioClient, CLSCTX_ALL, None, ctypes.byref(capture_ac))
    print(f"    Activate capture: 0x{hr & 0xFFFFFFFF:08X}, ptr={capture_ac.value if capture_ac else None}")
    if hr != 0 or not capture_ac.value:
        com_release(render_ac)
        com_release(device_ptr)
        continue

    # Get mix format from render
    ac_vtbl = ctypes.cast(render_ac, ctypes.POINTER(ctypes.c_void_p))[0]
    ac_vtbl_arr = ctypes.cast(ac_vtbl, ctypes.POINTER(ctypes.c_void_p))
    GetMixFormat = ctypes.WINFUNCTYPE(
        ctypes.c_long, ctypes.c_void_p, ctypes.POINTER(ctypes.POINTER(WAVEFORMATEX))
    )(ac_vtbl_arr[8])
    mix_fmt_ptr = ctypes.POINTER(WAVEFORMATEX)()
    hr = GetMixFormat(render_ac, ctypes.byref(mix_fmt_ptr))
    print(f"    GetMixFormat: 0x{hr & 0xFFFFFFFF:08X}, ptr={mix_fmt_ptr}")
    if hr != 0 or not mix_fmt_ptr:
        com_release(render_ac)
        com_release(capture_ac)
        com_release(device_ptr)
        continue

    # CRITICAL: Read fields BEFORE freeing the pointer
    sr = mix_fmt_ptr[0].nSamplesPerSec
    ch = mix_fmt_ptr[0].nChannels
    bits = mix_fmt_ptr[0].wBitsPerSample
    ba = mix_fmt_ptr[0].nBlockAlign
    abs_sr = mix_fmt_ptr[0].nAvgBytesPerSec
    fmt_tag = mix_fmt_ptr[0].wFormatTag
    print(f"    Format: {sr}Hz, {ch}ch, {bits}bit")

    if sr == 0 or ch == 0:
        print(f"    Invalid format, skipping")
        ole32.CoTaskMemFree(mix_fmt_ptr)
        com_release(render_ac)
        com_release(capture_ac)
        com_release(device_ptr)
        continue

    # Initialize RENDER
    Initialize = ctypes.WINFUNCTYPE(
        ctypes.c_long, ctypes.c_void_p, ctypes.c_uint32, ctypes.c_uint32,
        ctypes.c_int64, ctypes.c_int64, ctypes.c_void_p, ctypes.c_void_p
    )(ac_vtbl_arr[3])
    hr = Initialize(render_ac, AUDCLNT_SHAREMODE_SHARED, 0, 10000000, 0, mix_fmt_ptr, None)

    if hr == 0:
        # Initialize CAPTURE with LOOPBACK
        cac_vtbl = ctypes.cast(capture_ac, ctypes.POINTER(ctypes.c_void_p))[0]
        cac_vtbl_arr = ctypes.cast(cac_vtbl, ctypes.POINTER(ctypes.c_void_p))
        Init_cap = ctypes.WINFUNCTYPE(
            ctypes.c_long, ctypes.c_void_p, ctypes.c_uint32, ctypes.c_uint32,
            ctypes.c_int64, ctypes.c_int64, ctypes.c_void_p, ctypes.c_void_p
        )(cac_vtbl_arr[3])
        hr_loop = Init_cap(capture_ac, AUDCLNT_SHAREMODE_SHARED,
                          AUDCLNT_STREAMFLAGS_LOOPBACK, 10000000, 0,
                          mix_fmt_ptr, None)
    else:
        hr_loop = hr  # If render init fails, capture will too

    # Free the mix format memory now that clients are initialized
    ole32.CoTaskMemFree(mix_fmt_ptr)

    supports_loopback = (hr_loop == 0)

    status = "LOOPBACK SUPPORTED" if supports_loopback else f"FAIL 0x{hr_loop & 0xFFFFFFFF:08X}"
    print(f"[{i}] {device_id[:80]}")
    print(f"    {sr}Hz, {ch}ch, {bits}bit")
    print(f"    {status}")
    print()

    if supports_loopback:
        working.append((device_id, render_ac, capture_ac, device_ptr, None))

    # Cleanup
    if hr == 0:
        Stop = ctypes.WINFUNCTYPE(ctypes.c_long, ctypes.c_void_p)
        Stop(ac_vtbl_arr[11])(render_ac)
    com_release(render_ac)
    com_release(capture_ac)
    com_release(device_ptr)

com_release(coll_ptr)
com_release(enum_ptr)

print("=" * 70)
print(f"Working endpoints (loopback supported): {len(working)}")
for ep_id, _, _, _, _ in working:
    print(f"  - {ep_id}")