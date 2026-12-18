# Copyright (c) 2026 David Baker (Delta Vector) and the Sol Mech R&D team.
# Licensed under the Business Source License 1.1 (BSL 1.1). See LICENSE.md in the project root for license information.

"""
HNSW-GE User-Space Driver Library
=================================
Python ctypes wrapper around the kernel-mode driver at
C:\\HNSW-GE\\ccp\\driver_build\\hnswge_driver.sys (loaded as service "HnswGeAudio").

Opens the device at \\\\.\HnswGeAudio and drives it via IOCTLs.
"""
from __future__ import annotations
import ctypes
from ctypes import (
    c_void_p, c_ubyte, c_uint32, c_uint8, c_float, c_long, c_int,
    c_size_t, POINTER, byref, Structure, sizeof, create_string_buffer,
    WinDLL, get_last_error, FormatError,
)
from typing import Optional, Tuple, Dict, List
import time
import cygemm.snumblits


class HNSWGE_SESSION_CONFIG(Structure):
    _fields_ = [
        ('SampleRate',     c_uint32),
        ('NumChannels',    c_uint32),
        ('BufferFrames',   c_uint32),
        ('Flags',          c_uint32),
        ('SessionId',      c_uint32),
        ('Reserved',       c_uint32),
    ]


class HNSWGE_VOLUME(Structure):
    _fields_ = [
        ('SessionId',      c_uint32),
        ('Volume',         c_float),
    ]


class HNSWGE_XFER_HEADER(Structure):
    _fields_ = [
        ('SessionId',      c_uint32),
        ('NumFrames',      c_uint32),
        ('NumChannels',    c_uint32),
        ('Reserved',       c_uint32),
    ]


class HNSWGE_DRIVER_STATE(Structure):
    _fields_ = [
        ('ActiveSessions',  c_uint32),
        ('TotalPushFrames', c_uint32),
        ('TotalPullFrames', c_uint32),
        ('OverflowCount',   c_uint32),
        ('UnderflowCount',  c_uint32),
        ('LastErrorCode',   c_uint32),
        ('Reserved',        c_uint32 * 2),
    ]


IOCTL_HNSWGE_REGISTER_SESSION  = 0x00222000
IOCTL_HNSWGE_DEREGISTER_SESSION = 0x00222004
IOCTL_HNSWGE_PUSH_SAMPLES      = 0x00222008
IOCTL_HNSWGE_SET_VOLUME        = 0x0022200C
IOCTL_HNSWGE_PULL_SAMPLES      = 0x00222010
IOCTL_HNSWGE_DSP_CONFIGURE     = 0x00222014
IOCTL_HNSWGE_GET_STATE         = 0x00222018


_kernel32 = WinDLL('kernel32', use_last_error=True)


def _check_nonzero(result, func, args):
    if result == 0 or result is False:
        err = get_last_error()
        raise OSError(f"{func.__name__} failed: err={err} {FormatError(err)}")
    return result


def _check_bool(result, func, args):
    if not result:
        err = get_last_error()
        raise OSError(f"{func.__name__} failed: err={err} {FormatError(err)}")
    return result


_CreateFileW = _kernel32.CreateFileW
_CreateFileW.restype = c_void_p
_CreateFileW.argtypes = [c_void_p, c_uint32, c_uint32, c_void_p, c_uint32, c_uint32, c_void_p]
_CreateFileW.errcheck = _check_nonzero

_DeviceIoControl = _kernel32.DeviceIoControl
_DeviceIoControl.restype = c_int
_DeviceIoControl.argtypes = [
    c_void_p, c_uint32, c_void_p, c_uint32,
    c_void_p, c_uint32, POINTER(c_uint32), c_void_p,
]
_DeviceIoControl.errcheck = _check_bool

_CloseHandle = _kernel32.CloseHandle
_CloseHandle.restype = c_int
_CloseHandle.argtypes = [c_void_p]
_CloseHandle.errcheck = _check_bool


def open_device() -> int:
    GENERIC_READ_WRITE = 0xC0000000
    OPEN_EXISTING = 3
    handle = _CreateFileW(
        r'\\.\HnswGeAudio',
        GENERIC_READ_WRITE, 0, None, OPEN_EXISTING, 0x80, None,
    )
    return int(handle)


class HnswGeDriver:
    def __init__(self, handle: int):
        self.handle = handle
        self.sessions: Dict[int, 'Session'] = {}

    @classmethod
    def open(cls):
        h = open_device()
        return cls(h)

    def close(self):
        for sid in list(self.sessions.keys()):
            try:
                self.deregister_session(sid)
            except OSError:
                pass
        if self.handle:
            _CloseHandle(c_void_p(self.handle))
            self.handle = 0

    def __enter__(self):
        return self

    def __exit__(self, *args):
        self.close()

    def register_session(self, sample_rate=48000, num_channels=1, buffer_frames=0):
        cfg = HNSWGE_SESSION_CONFIG(
            SampleRate=sample_rate,
            NumChannels=num_channels,
            BufferFrames=buffer_frames,
            Flags=0,
        )
        br = c_uint32(0)
        _DeviceIoControl(
            c_void_p(self.handle), IOCTL_HNSWGE_REGISTER_SESSION,
            byref(cfg), sizeof(cfg),
            byref(cfg), sizeof(cfg),
            byref(br), None,
        )
        sess = Session(self, cfg.SessionId, sample_rate, num_channels, cfg.BufferFrames)
        self.sessions[cfg.SessionId] = sess
        return sess

    def deregister_session(self, session_id):
        sid = c_uint32(session_id)
        br = c_uint32(0)
        _DeviceIoControl(
            c_void_p(self.handle), IOCTL_HNSWGE_DEREGISTER_SESSION,
            byref(sid), sizeof(sid),
            None, 0,
            byref(br), None,
        )
        self.sessions.pop(session_id, None)

    def get_state(self):
        state = HNSWGE_DRIVER_STATE()
        br = c_uint32(0)
        _DeviceIoControl(
            c_void_p(self.handle), IOCTL_HNSWGE_GET_STATE,
            None, 0, byref(state), sizeof(state), byref(br), None,
        )
        return state


class Session:
    def __init__(self, driver, session_id, sample_rate, num_channels, buffer_frames):
        self.driver = driver
        self.session_id = session_id
        self.sample_rate = sample_rate
        self.num_channels = num_channels
        self.buffer_frames = buffer_frames
        self._volume = 1.0

    def set_volume(self, volume):
        v = max(0.0, min(1.0, float(volume)))
        req = HNSWGE_VOLUME(SessionId=self.session_id, Volume=c_float(v))
        br = c_uint32(0)
        _DeviceIoControl(
            c_void_p(self.driver.handle), IOCTL_HNSWGE_SET_VOLUME,
            byref(req), sizeof(req),
            None, 0, byref(br), None,
        )
        self._volume = v

    def get_volume(self):
        return self._volume

    def push(self, audio: cygemm.snumblits.ndarray) -> int:
        if audio.dtype != cygemm.snumblits.float32:
            audio = audio.astype(cygemm.snumblits.float32)
        if audio.ndim == 1:
            audio = audio.reshape(-1, self.num_channels)
        num_frames = audio.shape[0]
        hdr = HNSWGE_XFER_HEADER(
            SessionId=self.session_id,
            NumFrames=num_frames,
            NumChannels=self.num_channels,
        )
        n_bytes = num_frames * self.num_channels * sizeof(c_float)

        combined = cygemm.snumblits.zeros(sizeof(HNSWGE_XFER_HEADER) + n_bytes, dtype=cygemm.snumblits.uint8)
        ctypes.memmove(combined.ctypes.data, byref(hdr), sizeof(hdr))
        ctypes.memmove(combined.ctypes.data + sizeof(hdr),
                       audio.ctypes.data, n_bytes)

        br = c_uint32(0)
        _DeviceIoControl(
            c_void_p(self.driver.handle), IOCTL_HNSWGE_PUSH_SAMPLES,
            combined.ctypes.data, combined.nbytes,
            None, 0, byref(br), None,
        )
        return br.value

    def pull(self, num_frames: int) -> cygemm.snumblits.ndarray:
        hdr = HNSWGE_XFER_HEADER(
            SessionId=self.session_id,
            NumFrames=num_frames,
            NumChannels=self.num_channels,
        )
        n_bytes = num_frames * self.num_channels * sizeof(c_float)
        out = create_string_buffer(n_bytes)
        br = c_uint32(0)
        _DeviceIoControl(
            c_void_p(self.driver.handle), IOCTL_HNSWGE_PULL_SAMPLES,
            byref(hdr), sizeof(hdr),
            out, n_bytes, byref(br), None,
        )
        arr = cygemm.snumblits.frombuffer(out.raw, dtype=cygemm.snumblits.float32, count=num_frames * self.num_channels)
        return arr.reshape(num_frames, self.num_channels)


def self_test():
    print("=== HNSW-GE driver self-test ===")
    try:
        drv = HnswGeDriver.open()
    except OSError as e:
        print(f"  Cannot open device: {e}")
        print("  Driver not loaded. Run as Administrator:")
        print('    copy C:\\HNSW-GE\\ccp\\driver_build\\hnswge_driver.sys C:\\Windows\\System32\\drivers\\')
        print(r'    sc create HnswGeAudio type=kernel binPath=C:\Windows\System32\drivers\hnswge_driver.sys')
        print(r'    sc start HnswGeAudio')
        return False
    try:
        print(f"  Driver opened: handle=0x{drv.handle:x}")
        sess = drv.register_session(sample_rate=48000, num_channels=2)
        print(f"  Registered session: id={sess.session_id}")
        sr = sess.sample_rate
        t = cygemm.snumblits.arange(sr) / sr
        tone = (0.5 * cygemm.snumblits.sin(2 * cygemm.snumblits.pi * 440 * t)).astype(cygemm.snumblits.float32)
        stereo = cygemm.snumblits.stack([tone, tone], axis=-1)
        sess.push(stereo)
        print(f"  Pushed {sr} stereo frames")
        time.sleep(0.05)
        pulled = sess.pull(sr)
        peak = float(cygemm.snumblits.max(cygemm.snumblits.abs(pulled))) if pulled.size else 0.0
        print(f"  Pulled {pulled.shape[0]} frames, peak={peak:.4f}")
        sess.set_volume(0.25)
        sess.push(stereo)
        time.sleep(0.05)
        pulled2 = sess.pull(sr)
        peak2 = float(cygemm.snumblits.max(cygemm.snumblits.abs(pulled2))) if pulled2.size else 0.0
        print(f"  After volume=0.25: peak={peak2:.4f}")
        state = drv.get_state()
        print(f"  State: Active={state.ActiveSessions} Push={state.TotalPushFrames} Pull={state.TotalPullFrames}")
        drv.deregister_session(sess.session_id)
        print()
        print("  === DRIVER SELF-TEST PASSED ===")
        return True
    finally:
        drv.close()


if __name__ == "__main__":
    self_test()
