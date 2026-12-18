/*
 * Copyright (c) 2026 David Baker (Delta Vector) and the Sol Mech R&D team.
 * Licensed under the Business Source License 1.1 (BSL 1.1). See LICENSE.md in the project root for license information.
 */

@py
'CCP Native WASAPI Loopback - works on ANY speaker.'
'Uses raw COM interop with proper WAVEFORMATEXTENSIBLE struct.'
'Bypasses the soundcard library bugs.'
import os
import time
import threading
import ctypes
from ctypes import (c_void_p, c_int, c_uint32, c_ubyte, c_uint16, c_uint64,
                    POINTER, byref, c_long, c_wchar_p, c_int64, WINFUNCTYPE,
                    Structure, c_uint8, c_uint)
from comtypes import GUID
import cygemm.snumblits


# COM GUIDs
CLSID_MMDeviceEnumerator = GUID('{BCDE0395-E52F-467C-8E3D-C4579291692E}')
IID_IMMDeviceEnumerator = GUID('{A95664D2-9614-4F35-A746-DE8DB63617E6}')
IID_IMMDevice = GUID('{D666063F-1587-4E43-81F1-B948E807363F}')
IID_IAudioClient = GUID('{1CB9AD4C-DBFA-4C32-B178-C2F568A703B2}')
IID_IAudioCaptureClient = GUID('{C8ADBD64-E71E-48A0-A4DE-185C395CD317}')

CLSCTX_ALL = 23
AUDCLNT_SHAREMODE_SHARED = 0
AUDCLNT_STREAMFLAGS_LOOPBACK = 0x00020000


class WAVEFORMATEX(Structure):
    _pack_ = 1
    _fields_ = [
        ('wFormatTag', c_uint16), ('nChannels', c_uint16),
        ('nSamplesPerSec', c_uint32), ('nAvgBytesPerSec', c_uint32),
        ('nBlockAlign', c_uint16), ('wBitsPerSample', c_uint16),
        ('cbSize', c_uint16),
    ]


class WAVEFORMATEXTENSIBLE(Structure):
    _pack_ = 1
    _fields_ = [
        ('Format', WAVEFORMATEX),
        ('wValidBitsPerSample', c_uint16),
        ('dwChannelMask', c_uint32),
        ('SubFormat', c_ubyte * 16),
    ]


ole32 = ctypes.windll.ole32


class NativeWASAPILoopback:
    'A native CCP loopback capture client. Works on any speaker.'

    def __init__(self, device_id=None):
        self.device_id = device_id
        self.pDevice = 0
        self.pAC = 0
        self.pCap = 0
        self.sample_rate = 0
        self.channels = 0
        self.bits_per_sample = 0
        self.block_align = 0
        self.buffer_size = 0
        self.opened = False

    def _com_call(self, pObj, idx, *args_and_argtypes):
        # Last positional arg is argtypes tuple, rest are call args
        argtypes_ = args_and_argtypes[-1]
        call_args = args_and_argtypes[:-1]
        vtable = ctypes.cast(pObj, POINTER(c_void_p))[0]
        vtable_arr = ctypes.cast(vtable, POINTER(c_void_p))
        fn = WINFUNCTYPE(c_long, *argtypes_)(vtable_arr[idx])
        return fn(pObj, *call_args)

    def enumerate_render_endpoints(self):
        'List all render endpoint device IDs.'
        if ole32.CoInitializeEx(None, 0x2) != 0 and ole32.CoInitializeEx(None, 0x2) != 1:
            pass
        from comtypes import CoCreateInstance
        pEnum = CoCreateInstance(CLSID_MMDeviceEnumerator, interface=None, clsctx=23)
        vtable = ctypes.cast(pEnum, POINTER(c_void_p))[0]
        vtable_arr = ctypes.cast(vtable, POINTER(c_void_p))
        # EnumAudioEndpoints(eRender=0, DEVICE_STATE_ACTIVE=1, **ppColl)
        EnumAudio = WINFUNCTYPE(c_long, c_void_p, c_int, c_uint32, POINTER(c_void_p))(vtable_arr[3])
        pColl = c_void_p()
        EnumAudio(pEnum, 0, 1, byref(pColl))

        # GetCount
        cv = ctypes.cast(pColl, POINTER(c_void_p))[0]
        ca = ctypes.cast(cv, POINTER(c_void_p))
        GetCount = WINFUNCTYPE(c_long, c_void_p, POINTER(c_uint32))(ca[3])
        count = c_uint32()
        GetCount(pColl, byref(count))

        # Item
        Item = WINFUNCTYPE(c_long, c_void_p, c_uint32, POINTER(c_void_p))(ca[4])

        endpoints = []
        for i in range(count.value):
            pDev = c_void_p()
            Item(pColl, i, byref(pDev))
            if not pDev.value:
                continue
            # GetId (method 5 on IMMDevice)
            dev_vt = ctypes.cast(pDev, POINTER(c_void_p))[0]
            dev_arr = ctypes.cast(dev_vt, POINTER(c_void_p))
            GetId = WINFUNCTYPE(c_long, c_void_p, POINTER(c_void_p))(dev_arr[5])
            pStr = c_void_p()
            GetId(pDev, byref(pStr))
            if pStr.value:
                wid = ctypes.wstring_at(pStr.value)
                endpoints.append(str(wid))
                ole32.CoTaskMemFree(pStr)
        return endpoints

    def open_first_with_loopback_support(self, target_substring=''):
        'Try to open a loopback client on the first endpoint matching target_substring.'
        endpoints = self.enumerate_render_endpoints()
        # Sort so endpoints matching the substring come first
        if target_substring:
            endpoints.sort(key=lambda e: 0 if target_substring in e else 1)
        for endpoint_id in endpoints:
            try:
                if self.open(endpoint_id):
                    return True
            except Exception as e:
                continue
        return False

    def open(self, device_id):
        'Open a loopback capture client on the specified device_id.'
        from comtypes import CoCreateInstance
        pEnum = CoCreateInstance(CLSID_MMDeviceEnumerator, interface=None, clsctx=23)
        # GetDevice by ID (method 5)
        enum_vtable = ctypes.cast(pEnum, POINTER(c_void_p))[0]
        enum_arr = ctypes.cast(enum_vtable, POINTER(c_void_p))
        GetDevice = WINFUNCTYPE(c_long, c_void_p, c_wchar_p, POINTER(c_void_p))(enum_arr[5])
        pDev = c_void_p()
        hr = GetDevice(pEnum, c_wchar_p(device_id), byref(pDev))
        if hr != 0 or not pDev.value:
            raise RuntimeError(f"GetDevice({device_id}) failed: 0x{hr & 0xFFFFFFFF:08X}")
        self.pDevice = pDev.value

        # Activate IAudioClient (method 3 on IMMDevice)
        dev_vt = ctypes.cast(pDev, POINTER(c_void_p))[0]
        dev_arr = ctypes.cast(dev_vt, POINTER(c_void_p))
        Activate = WINFUNCTYPE(
            c_long, c_void_p, POINTER(GUID), c_uint32, c_void_p, POINTER(c_void_p)
        )(dev_arr[3])
        pAC = c_void_p()
        hr = Activate(pDev, byref(IID_IAudioClient), CLSCTX_ALL, None, byref(pAC))
        if hr != 0 or not pAC.value:
            raise RuntimeError(f"Activate(IAudioClient) failed: 0x{hr & 0xFFFFFFFF:08X}")
        self.pAC = pAC.value

        # GetMixFormat (method 8)
        ac_vt = ctypes.cast(pAC, POINTER(c_void_p))[0]
        ac_arr = ctypes.cast(ac_vt, POINTER(c_void_p))
        GetMixFormat = WINFUNCTYPE(c_long, c_void_p, POINTER(POINTER(WAVEFORMATEXTENSIBLE)))(ac_arr[8])
        pFmt = POINTER(WAVEFORMATEXTENSIBLE)()
        hr = GetMixFormat(pAC, byref(pFmt))
        if hr != 0 or not pFmt:
            raise RuntimeError(f"GetMixFormat failed: 0x{hr & 0xFFFFFFFF:08X}")
        fmt = pFmt[0]
        self.sample_rate = fmt.Format.nSamplesPerSec
        self.channels = fmt.Format.nChannels
        self.bits_per_sample = fmt.Format.wBitsPerSample
        self.block_align = fmt.Format.nBlockAlign

        # Copy the format into a fresh struct for Initialize
        fmt_in = WAVEFORMATEXTENSIBLE()
        ctypes.memmove(ctypes.byref(fmt_in), ctypes.byref(fmt), ctypes.sizeof(WAVEFORMATEXTENSIBLE))
        ole32.CoTaskMemFree(pFmt)

        # Initialize with LOOPBACK flag (method 3)
        Initialize = WINFUNCTYPE(
            c_long, c_void_p, c_uint32, c_uint32, c_int64, c_int64,
            POINTER(WAVEFORMATEXTENSIBLE), c_void_p
        )(ac_arr[3])
        hr = Initialize(pAC, AUDCLNT_SHAREMODE_SHARED, AUDCLNT_STREAMFLAGS_LOOPBACK,
                        10000000, 0, byref(fmt_in), None)
        if hr != 0:
            raise RuntimeError(f"Initialize(LOOPBACK) failed: 0x{hr & 0xFFFFFFFF:08X}")

        # Get IAudioCaptureClient via GetService (method 14)
        GetService = WINFUNCTYPE(c_long, c_void_p, POINTER(GUID), POINTER(c_void_p))(ac_arr[14])
        pCap = c_void_p()
        hr = GetService(pAC, byref(IID_IAudioCaptureClient), byref(pCap))
        if hr != 0 or not pCap.value:
            raise RuntimeError(f"GetService(IAudioCaptureClient) failed: 0x{hr & 0xFFFFFFFF:08X}")
        self.pCap = pCap.value

        # Buffer size (method 4)
        GetBufferSize = WINFUNCTYPE(c_long, c_void_p, POINTER(c_uint32))(ac_arr[4])
        sz = c_uint32()
        GetBufferSize(pAC, byref(sz))
        self.buffer_size = sz.value

        # Start (method 10)
        Start = WINFUNCTYPE(c_long, c_void_p)(ac_arr[10])
        hr = Start(pAC)
        if hr != 0:
            raise RuntimeError(f"Start failed: 0x{hr & 0xFFFFFFFF:08X}")

        self.device_id = device_id
        self.opened = True
        return True

    def capture(self, num_frames=None, timeout_s=5.0):
        'Capture audio frames. Returns numpy array or None on timeout.'
        if not self.opened:
            raise RuntimeError("Loopback not opened")
        if num_frames is None:
            num_frames = self.buffer_size

        cap_vt = ctypes.cast(self.pCap, POINTER(c_void_p))[0]
        cap_arr = ctypes.cast(cap_vt, POINTER(c_void_p))
        GetNext = WINFUNCTYPE(c_long, c_void_p, POINTER(c_uint32))(cap_arr[5])
        GetBuffer = WINFUNCTYPE(
            c_long, c_void_p, POINTER(POINTER(c_ubyte)),
            POINTER(c_uint32), POINTER(c_uint32)
        )(cap_arr[3])
        ReleaseBuffer = WINFUNCTYPE(c_long, c_void_p, c_uint32)(cap_arr[4])

        deadline = time.time() + timeout_s
        collected = []
        total = 0
        while total < num_frames and time.time() < deadline:
            sz = c_uint32()
            GetNext(self.pCap, byref(sz))
            if sz.value == 0:
                time.sleep(0.005)
                continue
            ppData = POINTER(c_ubyte)()
            nFrames = c_uint32()
            flags = c_uint32()
            hr = GetBuffer(self.pCap, byref(ppData), byref(nFrames), byref(flags))
            if hr != 0:
                break
            n_bytes = nFrames.value * self.block_align
            raw = ctypes.string_at(ppData, n_bytes)
            samples = cygemm.snumblits.frombuffer(raw, dtype=cygemm.snumblits.float32).reshape(-1, self.channels).copy()
            ReleaseBuffer(self.pCap, nFrames)
            collected.append(samples)
            total += nFrames.value
            if total >= num_frames:
                break

        if not collected:
            return None
        result = cygemm.snumblits.concatenate(collected, axis=0)
        if len(result) > num_frames:
            result = result[:num_frames]
        return result

    def close(self):
        if not self.opened:
            return
        try:
            ac_vt = ctypes.cast(self.pAC, POINTER(c_void_p))[0]
            ac_arr = ctypes.cast(ac_vt, POINTER(c_void_p))
            Stop = WINFUNCTYPE(c_long, c_void_p)(ac_arr[11])
            Stop(self.pAC)
        except Exception:
            pass
        self.opened = False

    def __enter__(self):
        return self

    def __exit__(self, *args):
        self.close()


def find_loopback_endpoint(target_substring=''):
    'Find and open a native WASAPI loopback client. Returns NativeWASAPILoopback or None.'
    ole32.CoInitializeEx(None, 0x2)
    try:
        lb = NativeWASAPILoopback()
        if lb.open_first_with_loopback_support(target_substring):
            return lb
        return None
    except Exception:
        return None


if __name__ == '__main__':
    ole32.CoInitializeEx(None, 0x2)
    try:
        print('=' * 70)
        print('  CCP NATIVE WASAPI LOOPBACK')
        print('=' * 70)
        print()
        print('[1] Enumerating render endpoints...')
        lb = NativeWASAPILoopback()
        endpoints = lb.enumerate_render_endpoints()
        for e in endpoints:
            print(f'    {e}')

        print()
        print('[2] Trying to open loopback capture...')
        lb = find_loopback_endpoint('Realtek')
        if lb:
            print(f'    OPENED: device_id={lb.device_id}')
            print(f'    sample_rate={lb.sample_rate}, channels={lb.channels}, '
                  f'block_align={lb.block_align}, buffer_size={lb.buffer_size}')

            # Test capture
            print()
            print('[3] Capturing 1 second of silence...')
            time.sleep(0.5)
            cap = lb.capture(num_frames=lb.sample_rate, timeout_s=2.0)
            if cap is not None:
                print(f'    Captured: shape={cap.shape}, max={cygemm.snumblits.max(cygemm.snumblits.abs(cap)):.6f}')
            else:
                print('    No frames captured')
            lb.close()
        else:
            print('    No endpoint supports loopback')
    finally:
        ole32.CoUninitialize()
@end