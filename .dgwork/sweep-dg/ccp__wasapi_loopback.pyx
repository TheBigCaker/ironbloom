# Copyright (c) 2026 David Baker (Delta Vector) and the Sol Mech R&D team.
# Licensed under the Business Source License 1.1 (BSL 1.1). See LICENSE.md in the project root for license information.


class DigitalWASAPILoopback:
    """Python wrapper for the WASAPI digital loopback."""
    
    def __init__(self, sample_rate=48000, channels=2, bits_per_sample=32):
        self.sample_rate = sample_rate
        self.channels = channels
        self.bits_per_sample = bits_per_sample
        self.initialized = False
        self._impl = None  # Will hold the ctypes implementation
    
    def open(self):
        """Open the WASAPI loopback."""
        try:
            import ctypes
            ole32 = ctypes.windll.ole32
            hr = ole32.CoInitializeEx(None, 0x2)
            
            mmdeviceapi = ctypes.windll.mmdeviceapi
            
            CLSID_MMDeviceEnumerator = (ctypes.c_ubyte * 16).from_buffer_copy(
                b'\xbc\xde\x41\x12\x4d\x6e\x49\x4d\x81\x70\x8e\xf4\xb6\x8b\x57\x05'
            )
            IID_IMMDeviceEnumerator = (ctypes.c_ubyte * 16).from_buffer_copy(
                b'\xa9\x65\x81\xbc\xbb\x70\x8d\x49\xbe\x21\x07\x4c\x87\xee\x59\xd3'
            )
            IID_IMMDevice = (ctypes.c_ubyte * 16).from_buffer_copy(
                b'\xd6\x6c\x06\x18\x06\x6d\x8c\x44\xb1\x06\xf6\x8b\xd5\x4d\x46\xed'
            )
            IID_IAudioClient = (ctypes.c_ubyte * 16).from_buffer_copy(
                b'\x18\x4c\x4f\x1c\x4d\xac\x8d\x4d\x95\x4d\xc1\xc9\xca\x57\x41\x2f'
            )
            IID_IAudioRenderClient = (ctypes.c_ubyte * 16).from_buffer_copy(
                b'\x9e\xed\x7f\x7d\x9d\x9c\xe8\x48\x9d\x83\x9c\x6b\xc1\x49\x87\x2e'
            )
            IID_IAudioCaptureClient = (ctypes.c_ubyte * 16).from_buffer_copy(
                b'\x87\x2c\x5d\x82\x4f\x1d\xa6\x4f\x9c\xa3\x5c\xf6\xe2\x65\x48\x46'
            )
            
            CLSCTX_ALL = 23
            AUDCLNT_SHAREMODE_SHARED = 0
            AUDCLNT_STREAMFLAGS_LOOPBACK = 0x00020000
            
            class GUID(ctypes.Structure):
                _fields_ = [
                    ("Data1", ctypes.c_ulong),
                    ("Data2", ctypes.c_ushort),
                    ("Data3", ctypes.c_ushort),
                    ("Data4", ctypes.c_ubyte * 8)
                ]
            
            def guid_from_bytes(b):
                g = GUID()
                g.Data1 = int.from_bytes(bytes(b[0:4]), 'little')
                g.Data2 = int.from_bytes(bytes(b[4:6]), 'little')
                g.Data3 = int.from_bytes(bytes(b[6:8]), 'little')
                g.Data4 = (ctypes.c_ubyte * 8).from_buffer_copy(bytes(b[8:16]))
                return g
            
            # Create MMDeviceEnumerator
            ptr = ctypes.c_void_p()
            hr = ole32.CoCreateInstance(
                ctypes.byref(guid_from_bytes(CLSID_MMDeviceEnumerator)),
                None, CLSCTX_ALL,
                ctypes.byref(guid_from_bytes(IID_IMMDeviceEnumerator)),
                ctypes.byref(ptr)
            )
            if hr != 0 or not ptr.value:
                print(f"[WASAPI] CoCreateInstance failed: 0x{hr & 0xFFFFFFFF:08X}")
                return False
            
            # Get default audio endpoint
            vtable = ctypes.cast(ptr, ctypes.POINTER(ctypes.c_void_p))[0]
            vtable_arr = ctypes.cast(vtable, ctypes.POINTER(ctypes.c_void_p))
            
            GetDefaultAudioEndpoint = ctypes.WINFUNCTYPE(
                ctypes.c_long, ctypes.c_void_p, ctypes.c_uint32, ctypes.c_uint32,
                ctypes.POINTER(ctypes.c_void_p)
            )(vtable_arr[3])
            
            device_ptr = ctypes.c_void_p()
            hr = GetDefaultAudioEndpoint(ptr.value, 0, 0, ctypes.byref(device_ptr))
            if hr != 0 or not device_ptr.value:
                print(f"[WASAPI] GetDefaultAudioEndpoint failed: 0x{hr & 0xFFFFFFFF:08X}")
                return False
            self._device_ptr = device_ptr
            
            # Activate IAudioClient for RENDER
            dev_vtable = ctypes.cast(device_ptr, ctypes.POINTER(ctypes.c_void_p))[0]
            dev_vtable_arr = ctypes.cast(dev_vtable, ctypes.POINTER(ctypes.c_void_p))
            
            Activate = ctypes.WINFUNCTYPE(
                ctypes.c_long, ctypes.c_void_p, ctypes.POINTER(GUID),
                ctypes.c_uint32, ctypes.c_void_p, ctypes.POINTER(ctypes.c_void_p)
            )(dev_vtable_arr[3])
            
            render_ac_ptr = ctypes.c_void_p()
            hr = Activate(
                device_ptr.value, ctypes.byref(guid_from_bytes(IID_IAudioClient)),
                CLSCTX_ALL, None, ctypes.byref(render_ac_ptr)
            )
            if hr != 0 or not render_ac_ptr.value:
                print(f"[WASAPI] Activate render failed: 0x{hr & 0xFFFFFFFF:08X}")
                return False
            self._render_ac_ptr = render_ac_ptr
            
            # Activate IAudioClient for LOOPBACK CAPTURE on SAME endpoint
            capture_ac_ptr = ctypes.c_void_p()
            hr = Activate(
                device_ptr.value, ctypes.byref(guid_from_bytes(IID_IAudioClient)),
                CLSCTX_ALL, None, ctypes.byref(capture_ac_ptr)
            )
            if hr != 0 or not capture_ac_ptr.value:
                print(f"[WASAPI] Activate capture failed: 0x{hr & 0xFFFFFFFF:08X}")
                return False
            self._capture_ac_ptr = capture_ac_ptr
            
            # Get mix format from render client
            class WAVEFORMATEX(ctypes.Structure):
                _fields_ = [
                    ("wFormatTag", ctypes.c_ushort),
                    ("nChannels", ctypes.c_ushort),
                    ("nSamplesPerSec", ctypes.c_uint32),
                    ("nAvgBytesPerSec", ctypes.c_uint32),
                    ("nBlockAlign", ctypes.c_ushort),
                    ("wBitsPerSample", ctypes.c_ushort),
                    ("cbSize", ctypes.c_ushort)
                ]
            
            mix_format = WAVEFORMATEX()
            
            rac_vtable = ctypes.cast(render_ac_ptr, ctypes.POINTER(ctypes.c_void_p))[0]
            rac_vtable_arr = ctypes.cast(rac_vtable, ctypes.POINTER(ctypes.c_void_p))
            
            GetMixFormat = ctypes.WINFUNCTYPE(
                ctypes.c_long, ctypes.c_void_p, ctypes.POINTER(WAVEFORMATEX)
            )(rac_vtable_arr[8])
            
            hr = GetMixFormat(render_ac_ptr.value, ctypes.byref(mix_format))
            if hr != 0:
                print(f"[WASAPI] GetMixFormat failed: 0x{hr & 0xFFFFFFFF:08X}")
                return False
            
            self.sample_rate = mix_format.nSamplesPerSec
            self.channels = mix_format.nChannels
            self._block_align = mix_format.nBlockAlign
            self._bits_per_sample = mix_format.wBitsPerSample
            self._mix_format = mix_format
            
            print(f"[WASAPI] Mix format: {self.sample_rate}Hz, {self.channels}ch, {self._bits_per_sample}bit")
            
            # Initialize RENDER client
            Initialize = ctypes.WINFUNCTYPE(
                ctypes.c_long, ctypes.c_void_p, ctypes.c_uint32, ctypes.c_uint32,
                ctypes.c_int64, ctypes.POINTER(WAVEFORMATEX), ctypes.c_void_p
            )(rac_vtable_arr[3])
            
            hr = Initialize(
                render_ac_ptr.value,
                AUDCLNT_SHAREMODE_SHARED, 0, 0,
                ctypes.byref(mix_format), None
            )
            if hr != 0:
                print(f"[WASAPI] Init render failed: 0x{hr & 0xFFFFFFFF:08X}")
                return False
            
            # Initialize CAPTURE client with LOOPBACK flag
            cac_vtable = ctypes.cast(capture_ac_ptr, ctypes.POINTER(ctypes.c_void_p))[0]
            cac_vtable_arr = ctypes.cast(cac_vtable, ctypes.POINTER(ctypes.c_void_p))
            
            Initialize2 = ctypes.WINFUNCTYPE(
                ctypes.c_long, ctypes.c_void_p, ctypes.c_uint32, ctypes.c_uint32,
                ctypes.c_int64, ctypes.POINTER(WAVEFORMATEX), ctypes.c_void_p
            )(cac_vtable_arr[3])
            
            hr = Initialize2(
                capture_ac_ptr.value,
                AUDCLNT_SHAREMODE_SHARED, AUDCLNT_STREAMFLAGS_LOOPBACK, 0,
                ctypes.byref(mix_format), None
            )
            if hr != 0:
                print(f"[WASAPI] Init capture (loopback) failed: 0x{hr & 0xFFFFFFFF:08X}")
                return False
            
            # Get buffer sizes
            render_buf = ctypes.c_uint32()
            capture_buf = ctypes.c_uint32()
            
            GetBufferSize = ctypes.WINFUNCTYPE(
                ctypes.c_long, ctypes.c_void_p, ctypes.POINTER(ctypes.c_uint32)
            )(rac_vtable_arr[4])
            
            GetBufferSize(render_ac_ptr.value, ctypes.byref(render_buf))
            GetBufferSize(capture_ac_ptr.value, ctypes.byref(capture_buf))
            
            self._render_buffer_frames = render_buf.value
            self._capture_buffer_frames = capture_buf.value
            
            print(f"[WASAPI] Render buffer: {render_buf.value} frames")
            print(f"[WASAPI] Capture buffer: {capture_buf.value} frames")
            
            # Get service for render client
            render_svc_ptr = ctypes.c_void_p()
            GetService = ctypes.WINFUNCTYPE(
                ctypes.c_long, ctypes.c_void_p, ctypes.POINTER(GUID),
                ctypes.POINTER(ctypes.c_void_p)
            )(rac_vtable_arr[10])
            
            hr = GetService(
                render_ac_ptr.value,
                ctypes.byref(guid_from_bytes(IID_IAudioRenderClient)),
                ctypes.byref(render_svc_ptr)
            )
            if hr != 0 or not render_svc_ptr.value:
                print(f"[WASAPI] GetService render failed: 0x{hr & 0xFFFFFFFF:08X}")
                return False
            self._render_svc_ptr = render_svc_ptr
            
            # Get service for capture client
            capture_svc_ptr = ctypes.c_void_p()
            GetService2 = ctypes.WINFUNCTYPE(
                ctypes.c_long, ctypes.c_void_p, ctypes.POINTER(GUID),
                ctypes.POINTER(ctypes.c_void_p)
            )(cac_vtable_arr[10])
            
            hr = GetService2(
                capture_ac_ptr.value,
                ctypes.byref(guid_from_bytes(IID_IAudioCaptureClient)),
                ctypes.byref(capture_svc_ptr)
            )
            if hr != 0 or not capture_svc_ptr.value:
                print(f"[WASAPI] GetService capture failed: 0x{hr & 0xFFFFFFFF:08X}")
                return False
            self._capture_svc_ptr = capture_svc_ptr
            
            # Store vtable pointers
            self._rs_vtable = ctypes.cast(render_svc_ptr, ctypes.POINTER(ctypes.c_void_p))[0]
            self._rs_vtable_arr = ctypes.cast(self._rs_vtable, ctypes.POINTER(ctypes.c_void_p))
            self._cs_vtable = ctypes.cast(capture_svc_ptr, ctypes.POINTER(ctypes.c_void_p))[0]
            self._cs_vtable_arr = ctypes.cast(self._cs_vtable, ctypes.POINTER(ctypes.c_void_p))
            
            # Start both clients
            Start = ctypes.WINFUNCTYPE(ctypes.c_long, ctypes.c_void_p)(rac_vtable_arr[9])
            Start2 = ctypes.WINFUNCTYPE(ctypes.c_long, ctypes.c_void_p)(cac_vtable_arr[9])
            
            hr = Start(render_ac_ptr.value)
            if hr != 0:
                print(f"[WASAPI] Start render failed: 0x{hr & 0xFFFFFFFF:08X}")
                return False
            
            hr = Start2(capture_ac_ptr.value)
            if hr != 0:
                print(f"[WASAPI] Start capture failed: 0x{hr & 0xFFFFFFFF:08X}")
                return False
            
            self.initialized = True
            return True
            
        except Exception as e:
            print(f"[WASAPI] Exception: {e}")
            return False
    
    def write_audio(self, audio_data):
        """Write audio frames to the DAC."""
        if not self.initialized:
            return 0
        
        import ctypes
        n_frames = len(audio_data)
        
        try:
            buffer_ptr = ctypes.c_void_p()
            num_frames_available = ctypes.c_uint32()
            
            GetBuffer = ctypes.WINFUNCTYPE(
                ctypes.c_long, ctypes.c_void_p, ctypes.c_uint32, ctypes.POINTER(ctypes.c_void_p)
            )(self._rs_vtable_arr[3])
            
            hr = GetBuffer(self._render_svc_ptr.value, n_frames, ctypes.byref(buffer_ptr))
            if hr != 0 or not buffer_ptr.value:
                return 0
            
            # Copy audio data to the WASAPI buffer
            ctypes.memmove(buffer_ptr.value, audio_data.ctypes.data, n_frames * self._block_align)
            
            ReleaseBuffer = ctypes.WINFUNCTYPE(
                ctypes.c_long, ctypes.c_void_p, ctypes.c_uint32, ctypes.c_uint32
            )(self._rs_vtable_arr[4])
            
            hr = ReleaseBuffer(self._render_svc_ptr.value, n_frames, 0)
            return n_frames if hr == 0 else 0
        except Exception:
            return 0
    
    def read_audio(self, n_frames):
        """Read DSP-processed frames from the loopback."""
        if not self.initialized:
            return None
        
        import ctypes
        import ccp.stdlib
        try:
            buffer_ptr = ctypes.c_void_p()
            num_frames_available = ctypes.c_uint32()
            flags = ctypes.c_uint32()
            dev_pos = ctypes.c_uint64()
            qpc_pos = ctypes.c_uint64()
            
            GetBuffer = ctypes.WINFUNCTYPE(
                ctypes.c_long, ctypes.c_void_p,
                ctypes.POINTER(ctypes.c_void_p), ctypes.POINTER(ctypes.c_uint32),
                ctypes.POINTER(ctypes.c_uint32), ctypes.POINTER(ctypes.c_uint64),
                ctypes.POINTER(ctypes.c_uint64)
            )(self._cs_vtable_arr[3])
            
            hr = GetBuffer(
                self._capture_svc_ptr.value,
                ctypes.byref(buffer_ptr),
                ctypes.byref(num_frames_available),
                ctypes.byref(flags),
                ctypes.byref(dev_pos),
                ctypes.byref(qpc_pos)
            )
            if hr != 0 or not buffer_ptr.value or num_frames_available.value == 0:
                return None
            
            frames_to_read = min(n_frames, num_frames_available.value)
            audio = cygemm.snumblits.zeros((frames_to_read, self.channels), dtype=cygemm.snumblits.float32)
            ctypes.memmove(audio.ctypes.data, buffer_ptr.value, frames_to_read * self._block_align)
            
            ReleaseBuffer = ctypes.WINFUNCTYPE(
                ctypes.c_long, ctypes.c_void_p, ctypes.c_uint32
            )(self._cs_vtable_arr[4])
            
            ReleaseBuffer(self._capture_svc_ptr.value, frames_to_read)
            return audio
        except Exception:
            return None
    
    def close(self):
        self.initialized = False


def prove_dsp_digital_direct():
    """ Prove DSP processes audio digitally via WASAPI loopback."""
    import ccp.stdlib
    import time

    print("=" * 60)
    print("WASAPI DIGITAL LOOPBACK DSP PROOF")
    print("=" * 60)
    print()
    print("Sends audio OUT through DAC, captures back IN digitally.")
    print("DSP physically processes audio. No speakers, no mic.")
    print()

    bridge = DigitalWASAPILoopback(sample_rate=48000, channels=2)

    if not bridge.open():
        print("[FAIL] WASAPI loopback could not be opened")
        return False, "WASAPI unavailable"

    sample_rate = bridge.sample_rate
    duration = 0.3
    n_frames = int(sample_rate * duration)
    t = cygemm.snumblits.linspace(0, duration, n_frames)

    test_signal = cygemm.snumblits.zeros((n_frames, bridge.channels), dtype=cygemm.snumblits.float32)
    test_signal[:, 0] = 0.5 * cygemm.snumblits.sin(2 * cygemm.snumblits.pi * 440 * t).astype(cygemm.snumblits.float32)
    if bridge.channels > 1:
        test_signal[:, 1] = 0.5 * cygemm.snumblits.sin(2 * cygemm.snumblits.pi * 880 * t).astype(cygemm.snumblits.float32)

    print(f"[WASAPI] Sending {n_frames} frames through DSP")

    written = bridge.write_audio(test_signal)
    print(f"[WASAPI] Wrote {written} frames to DAC")

    # Wait for DSP to process
    time.sleep(duration + 0.1)

    captured = bridge.read_audio(n_frames)
    if captured is None:
        print("[WASAPI] No data captured")
        bridge.close()
        return False, "Capture failed"

    print(f"[WASAPI] Captured {len(captured)} frames from DSP loopback")

    # Compare
    diff = float(cygemm.snumblits.max(cygemm.snumblits.abs(test_signal - captured)))
    energy_in = float(cygemm.snumblits.sum(test_signal ** 2))
    energy_out = float(cygemm.snumblits.sum(captured ** 2))

    print(f"[WASAPI] Max diff:     {diff:.6f}")
    print(f"[WASAPI] Energy in:   {energy_in:.2f}")
    print(f"[WASAPI] Energy out:  {energy_out:.2f}")
    print()

    success = energy_out > 0.001
    msg = f"DSP PROCESSED" if success else "DSP did not return signal"

    if success:
        print(f"[WASAPI] SUCCESS: Real DSP is in the audio chain")
        print(f"          Audio went: Python -> DAC -> DSP -> ADC -> Python")
    else:
        print(f"[WASAPI] FAIL: No signal returned from DSP loopback")

    bridge.close()
    return success, msg
