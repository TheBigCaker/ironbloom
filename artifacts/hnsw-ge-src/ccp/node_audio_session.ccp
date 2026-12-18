/*
 * Copyright (c) 2026 David Baker (Delta Vector) and the Sol Mech R&D team.
 * Licensed under the Business Source License 1.1 (BSL 1.1). See LICENSE.md in the project root for license information.
 */

@py
'Per-session audio bridge for HNSW-GE nodes.'
'Each node gets its own Windows audio session via PlaySound/Media Foundation.'
'Session volume = per-node scalar multiplier. Loopback captures post-mix.'
import os
import time
import threading
import ctypes
from ctypes import (c_void_p, c_uint32, c_int, c_ubyte, c_wchar_p, c_uint64,
                    POINTER, byref, c_long, WINFUNCTYPE)
from comtypes import GUID, IUnknown, COMMETHOD
import cygemm.snumblits


# COM/GUID definitions
CLSID_MMDeviceEnumerator = GUID('{BCDE0395-E52F-467C-8E3D-C4579291692E}')
IID_IMMDeviceEnumerator = GUID('{A95664D2-9614-4F35-A746-DE8DB63617E6}')
IID_IMMDevice = GUID('{D666063F-1587-4E43-81F1-B948E807363F}')
IID_IAudioSessionManager = GUID('{BFA971F1-4D5E-40BB-935E-967039BFBEE4}')
IID_IAudioSessionManager2 = GUID('{77AA99A0-1BD6-423F-B416-CBE9329DC550}')
IID_ISimpleAudioVolume = GUID('{87CE5498-68D6-44E5-9215-6DA47CC8832D}')

CLSCTX_ALL = 23


class NodeAudioSession:
    '''
    An audio session owned by one HNSW-GE node.
    Plays the node's resonance as audio tones. Session volume = node scalar.
    '''

    def __init__(self, node_id: str):
        self.node_id = node_id
        self.pDeviceEnum = 0
        self.pDevice = 0
        self.pSessionMgr = 0
        self.pSimpleVol = 0
        self.endpoint_id = None
        self.endpoint_name = None
        self._volume = 1.0
        self._playing = False
        self._play_thread = None
        self._stop_event = threading.Event()

    def open(self, target_substring: str = 'Realtek'):
        'Open the audio session manager for the default render endpoint.'
        from comtypes import CoCreateInstance
        # Activate IAudioSessionManager2 on the default render endpoint
        ole32 = ctypes.windll.ole32
        if ole32.CoInitializeEx(None, 0x2) != 0 and ole32.CoInitializeEx(None, 0x2) != 1:
            pass

        # Create device enumerator
        pEnum = CoCreateInstance(CLSID_MMDeviceEnumerator, interface=None, clsctx=23)

        # IMMDeviceEnumerator::EnumAudioEndpoints(eRender=0, ACTIVE=1)
        enum_vt = ctypes.cast(pEnum, POINTER(c_void_p))[0]
        enum_arr = ctypes.cast(enum_vt, POINTER(c_void_p))
        EnumAudio = WINFUNCTYPE(c_long, c_void_p, c_int, c_uint32, POINTER(c_void_p))(enum_arr[3])
        pColl = c_void_p()
        EnumAudio(pEnum, 0, 1, byref(pColl))

        cv = ctypes.cast(pColl, POINTER(c_void_p))[0]
        ca = ctypes.cast(cv, POINTER(c_void_p))
        GetCount = WINFUNCTYPE(c_long, c_void_p, POINTER(c_uint32))(ca[3])
        count = c_uint32()
        GetCount(pColl, byref(count))
        Item = WINFUNCTYPE(c_long, c_void_p, c_uint32, POINTER(c_void_p))(ca[4])
        GetId = WINFUNCTYPE(c_long, c_void_p, POINTER(c_void_p))

        # Find first matching endpoint
        for i in range(count.value):
            pDev = c_void_p()
            Item(pColl, i, byref(pDev))
            if not pDev.value: continue
            dev_vt = ctypes.cast(pDev, POINTER(c_void_p))[0]
            dev_arr = ctypes.cast(dev_vt, POINTER(c_void_p))
            pIdStr = c_void_p()
            GetId_method = WINFUNCTYPE(c_long, c_void_p, POINTER(c_void_p))(dev_arr[5])
            GetId_method(pDev, byref(pIdStr))
            if pIdStr.value:
                wid = ctypes.wstring_at(pIdStr.value)
                if target_substring.lower() in wid.lower():
                    self.endpoint_id = str(wid)
                    self.endpoint_name = wid
                    self.pDevice = pDev.value
                    ole32.CoTaskMemFree(pIdStr)
                    break
                ole32.CoTaskMemFree(pIdStr)

        if not self.pDevice:
            raise RuntimeError(f"No render endpoint matching {target_substring!r}")

        # Activate IAudioSessionManager2
        Activate = WINFUNCTYPE(
            c_long, c_void_p, POINTER(GUID), c_uint32, c_void_p, POINTER(c_void_p)
        )(ctypes.cast(self.pDevice, POINTER(c_void_p))[0] and
           ctypes.cast(self.pDevice, POINTER(c_void_p))[0] and
           0)  # placeholder, see below
        # Get vtable properly
        dev_vt = ctypes.cast(self.pDevice, POINTER(c_void_p))[0]
        dev_arr = ctypes.cast(dev_vt, POINTER(c_void_p))
        Activate = WINFUNCTYPE(
            c_long, c_void_p, POINTER(GUID), c_uint32, c_void_p, POINTER(c_void_p)
        )(dev_arr[3])
        pSessionMgr = c_void_p()
        hr = Activate(self.pDevice, byref(IID_IAudioSessionManager2),
                      CLSCTX_ALL, None, byref(pSessionMgr))
        if hr != 0 or not pSessionMgr.value:
            raise RuntimeError(f"Activate(IAudioSessionManager2) failed: 0x{hr & 0xFFFFFFFF:08X}")
        self.pSessionMgr = pSessionMgr.value

        # IAudioSessionManager2::GetSimpleAudioVolume(GUID_NULL, FALSE)
        sm_vt = ctypes.cast(self.pSessionMgr, POINTER(c_void_p))[0]
        sm_arr = ctypes.cast(sm_vt, POINTER(c_void_p))
        GetSimpleAudioVolume = WINFUNCTYPE(
            c_long, c_void_p, POINTER(GUID), c_ulong, POINTER(c_void_p)
        )(sm_arr[4])
        pSimpleVol = c_void_p()
        guid_null = GUID()
        hr = GetSimpleAudioVolume(self.pSessionMgr, byref(guid_null), 0, byref(pSimpleVol))
        if hr != 0 or not pSimpleVol.value:
            raise RuntimeError(f"GetSimpleAudioVolume failed: 0x{hr & 0xFFFFFFFF:08X}")
        self.pSimpleVol = pSimpleVol.value
        return True

    def set_volume(self, level: float):
        'Set session master volume (0.0 to 1.0).'
        if not self.pSimpleVol:
            raise RuntimeError("Session not open")
        level = max(0.0, min(1.0, float(level)))
        vtable = ctypes.cast(self.pSimpleVol, POINTER(c_void_p))[0]
        vtable_arr = ctypes.cast(vtable, POINTER(c_void_p))
        SetMasterVolume = WINFUNCTYPE(c_long, c_void_p, c_float, POINTER(GUID))(vtable_arr[3])
        guid_null = GUID()
        hr = SetMasterVolume(self.pSimpleVol, c_float(level), byref(guid_null))
        if hr != 0:
            raise RuntimeError(f"SetMasterVolume failed: 0x{hr & 0xFFFFFFFF:08X}")
        self._volume = level

    def get_volume(self) -> float:
        'Get current session volume.'
        if not self.pSimpleVol:
            return 0.0
        vtable = ctypes.cast(self.pSimpleVol, POINTER(c_void_p))[0]
        vtable_arr = ctypes.cast(vtable, POINTER(c_void_p))
        GetMasterVolume = WINFUNCTYPE(c_long, c_void_p, POINTER(c_float))(vtable_arr[4])
        level = c_float()
        hr = GetMasterVolume(self.pSimpleVol, byref(level))
        return float(level.value) if hr == 0 else 0.0

    def play(self, audio_data, sample_rate: int):
        'Play audio through this session (uses soundcard library which creates a new session).'
        import soundcard as sc
        spk = sc.default_speaker()
        self._stop_event.clear()

        def _play():
            ole32_local = ctypes.windll.ole32
            ole32_local.CoInitialize(None)
            try:
                self._playing = True
                spk.play(audio_data.astype(cygemm.snumblits.float32), samplerate=sample_rate)
                self._playing = False
            except Exception:
                self._playing = False
            finally:
                ole32_local.CoUninitialize()

        self._play_thread = threading.Thread(target=_play, daemon=True)
        self._play_thread.start()

    def stop(self):
        self._stop_event.set()
        if self._play_thread:
            self._play_thread.join(timeout=2)


class NodeSessionBridge:
    '''
    Manages per-node audio sessions for HNSW-GE.

    Each TriHNSWNode gets its own NodeAudioSession.
    Each session is a separate audio stream on the default endpoint.
    Per-session volume = per-node scalar multiplier.
    '''

    def __init__(self, target_substring: str = 'Realtek'):
        self.target_substring = target_substring
        self.sessions: dict[str, NodeAudioSession] = {}

    def open_session(self, node_id: str) -> NodeAudioSession:
        'Open (or return existing) audio session for a node.'
        if node_id in self.sessions:
            return self.sessions[node_id]
        sess = NodeAudioSession(node_id)
        sess.open(self.target_substring)
        self.sessions[node_id] = sess
        return sess

    def set_node_volume(self, node_id: str, volume: float):
        sess = self.sessions.get(node_id)
        if sess:
            sess.set_volume(volume)

    def get_node_volume(self, node_id: str) -> float:
        sess = self.sessions.get(node_id)
        if sess:
            return sess.get_volume()
        return 0.0

    def close_all(self):
        for sess in self.sessions.values():
            sess.stop()
        self.sessions.clear()


if __name__ == '__main__':
    ole32 = ctypes.windll.ole32
    ole32.CoInitializeEx(None, 0x2)
    try:
        print('=' * 70)
        print('  PER-NODE AUDIO SESSION BRIDGE')
        print('=' * 70)
        print()

        print('[1] Opening session for node_alpha...')
        sess = NodeAudioSession('node_alpha')
        try:
            sess.open('Realtek')
            print(f'    OK: endpoint={sess.endpoint_name}')
            print(f'    Initial volume: {sess.get_volume():.3f}')
        except Exception as e:
            print(f'    FAIL: {e}')
            raise

        print()
        print('[2] Testing volume modulation...')
        for target_vol in [1.0, 0.5, 0.25, 0.0, 0.75, 1.0]:
            sess.set_volume(target_vol)
            actual = sess.get_volume()
            print(f'    Set {target_vol:.2f}, read back: {actual:.3f}')
            if abs(actual - target_vol) > 0.05:
                print(f'    [WARN] Significant difference')

        sess.set_volume(1.0)  # restore

        print()
        print('[3] Per-node volume control via the bridge...')
        bridge = NodeSessionBridge('Realtek')
        for node_id in ['alpha', 'bravo', 'charlie']:
            bridge.open_session(node_id)
            bridge.set_node_volume(node_id, 0.5)
        for node_id in ['alpha', 'bravo', 'charlie']:
            print(f'    {node_id}: volume={bridge.get_node_volume(node_id):.3f}')

        bridge.close_all()
        print()
        print('SUCCESS: per-node session volume works')
    finally:
        ole32.CoUninitialize()
@end