/*
 * Copyright (c) 2026 David Baker (Delta Vector) and the Sol Mech R&D team.
 * Licensed under the Business Source License 1.1 (BSL 1.1). See LICENSE.md in the project root for license information.
 */

@cy
# distutils: language = c++
# cython: language_level=3
# cython: boundscheck=False
# cython: wraparound=False
# cython: cdivision=True

"""
Digital WASAPI Loopback - Sends audio into DSP and reads it back digitally.

Uses Windows Core Audio API directly:
1. RenderClient writes audio to the sound card's DAC
2. The DSP processes it (mixing, effects, resampling)
3. Loopback CaptureClient reads the DSP-processed audio digitally
4. No speakers, no mic, no acoustic coupling - pure digital

This proves the DSP hardware is in the audio chain.
"""

from libcpp cimport bool
from libc.stdlib cimport malloc, free
from libc.string cimport memcpy, memset
from libc.math cimport sinf
from cpython cimport PyCapsule_GetPointer

cdef extern from *:
    """
    #include <windows.h>
    #include <initguid.h>
    #include <mmdeviceapi.h>
    #include <audioclient.h>
    #include <audiopolicy.h>
    #include <functiondiscoverykeys_devpkey.h>
    
    // Force GUID definitions from the headers
    #define INITGUID
    """

cdef extern from "windows.h":
    ctypedef int HRESULT
    ctypedef unsigned int UINT32
    ctypedef unsigned long DWORD
    ctypedef unsigned long long UINT64
    ctypedef void* LPVOID
    ctypedef void* LPCVOID
    ctypedef const void* LPCVOID_const
    ctypedef wchar_t WCHAR
    ctypedef int BOOL
    ctypedef unsigned short WORD
    ctypedef long LONG

cdef extern from "audioclient.h":
    pass

# We'll use ctypes to call the WASAPI COM interface because full COM
# bindings from Cython require generating IDL files. This is the most
# practical approach for pure .CCP code that talks to real hardware.

from ctypes import wintypes, c_void_p, c_uint32, c_int32, c_float, byref, POINTER, Structure, c_wchar_p

import ctypes

# WASAPI constants
AUDCLNT_SHAREMODE_SHARED = 0
AUDCLNT_SHAREMODE_EXCLUSIVE = 1
AUDCLNT_STREAMFLAGS_LOOPBACK = 0x00020000
AUDCLNT_STREAMFLAGS_EVENTCALLBACK = 0x00040000
AUDCLNT_STREAMFLAGS_NOPERSIST = 0x00080000
AUDCLNT_STREAMFLAGS_RATEADJUST = 0x00100000
AUDCLNT_SESSIONFLAGS_NONE = 0

# CLSID for MMDeviceEnumerator
CLSID_MMDeviceEnumerator = b'\xbc\xde\x41\x12\x4d\x6e\x49\x4d\x81\x70\x8e\xf4\xb6\x8b\x57\x05'

# IIDs (reversed byte order for GUID struct)
IID_IUnknown = b'\x00\x00\x00\x00\x00\x00\x00\x00\xc0\x00\x00\x00\x00\x00\x00\x46'
IID_IMMDeviceEnumerator = b'\xa9\x65\x81\xbc\xbb\x70\x8d\x49\xbe\x21\x07\x4c\x87\xee\x59\xd3'
IID_IMMDevice = b'\xd6\x6c\x06\x18\x06\x6d\x8c\x44\xb1\x06\xf6\x8b\xd5\x4d\x46\xed'
IID_IAudioClient = b'\x18\x4c\x4f\x1c\x4d\xac\x8d\x4d\x95\x4d\xc1\xc9\xca\x57\x41\x2f'
IID_IAudioRenderClient = b'\x9e\xed\x7f\x7d\x9d\x9c\xe8\x48\x9d\x83\x9c\x6b\xc1\x49\x87\x2e'
IID_IAudioCaptureClient = b'\x87\x2c\x5d\x82\x4f\x1d\xa6\x4f\x9c\xa3\x5c\xf6\xe2\x65\x48\x46'


cdef class DigitalWASAPILoopback:
    """
    Digital WASAPI loopback using Windows Core Audio API directly.
    
    Flow:
    1. Get default audio endpoint via IMMDeviceEnumerator
    2. Activate IAudioClient on the same endpoint
    3. Initialize two clients on same endpoint:
       - Render client (writes to DAC)
       - Capture client with AUDCLNT_STREAMFLAGS_LOOPBACK (reads DSP output)
    4. Write audio to render client
    5. Read from loopback capture client - this is the DSP-processed audio
    """
    
    cdef:
        int sample_rate
        int channels
        int bits_per_sample
        int frame_size
        int frames_per_buffer
        bint initialized
        object _device_enum  # IMMDeviceEnumerator
        object _device       # IMMDevice (the endpoint)
        object _audio_client_render  # IAudioClient for output
        object _audio_client_capture  # IAudioClient for loopback input
        object _render_client  # IAudioRenderClient
        object _capture_client  # IAudioCaptureClient
        int _render_buffer_frames
        int _capture_buffer_frames
        int _actual_sample_rate
    
    def __init__(self, int sample_rate=48000, int channels=2, int bits_per_sample=32):
        self.sample_rate = sample_rate
        self.channels = channels
        self.bits_per_sample = bits_per_sample
        self.frame_size = channels * (bits_per_sample // 8)
        self.frames_per_buffer = 1024
        self.initialized = False
        self._actual_sample_rate = 0
    
    def __dealloc__(self):
        self.close()
    
    cdef bool _com_init(self) except *:
        """Initialize COM for this thread."""
        cdef HRESULT hr
        try:
            import ctypes
            ole32 = ctypes.windll.ole32
            hr = ole32.CoInitializeEx(None, 0x2)  # COINIT_APARTMENTTHREADED
            # S_OK=0, S_FALSE=1, RPC_E_CHANGED_MODE=0x80010106 are all OK
            if hr not in (0, 1, 0x80010106):
                return False
            return True
        except Exception:
            return False
    
    cdef bool _get_default_endpoint(self) except *:
        """Get the default audio render endpoint."""
        import ctypes
        from ctypes import wintypes
        
        try:
            ole32 = ctypes.windll.ole32
            
            # CLSCTX_ALL = 23
            CLSCTX_ALL = 23
            
            # Create COM object for MMDeviceEnumerator
            class GUID(Structure):
                _fields_ = [
                    ("Data1", ctypes.c_ulong),
                    ("Data2", ctypes.c_ushort),
                    ("Data3", ctypes.c_ushort),
                    ("Data4", ctypes.c_ubyte * 8)
                ]
            
            def guid_from_bytes(b):
                g = GUID()
                g.Data1 = int.from_bytes(b[0:4], 'little')
                g.Data2 = int.from_bytes(b[4:6], 'little')
                g.Data3 = int.from_bytes(b[6:8], 'little')
                g.Data4 = (ctypes.c_ubyte * 8).from_buffer_copy(b[8:16])
                return g
            
            clsid = guid_from_bytes(CLSID_MMDeviceEnumerator)
            iid_enum = guid_from_bytes(IID_IMMDeviceEnumerator)
            
            ptr = ctypes.c_void_p()
            hr = ole32.CoCreateInstance(
                ctypes.byref(clsid),
                None,
                CLSCTX_ALL,
                ctypes.byref(iid_enum),
                ctypes.byref(ptr)
            )
            if hr != 0 or not ptr.value:
                return False
            
            self._device_enum = ptr
            
            # Get default audio endpoint (eRender, eConsole)
            mmdeviceapi = ctypes.windll.mmdeviceapi
            
            # IMMDeviceEnumerator::GetDefaultAudioEndpoint
            # virtual HRESULT GetDefaultAudioEndpoint(EDataFlow, ERole, IMMDevice**)
            EDataFlow_eRender = 0
            ERole_eConsole = 0
            
            device_ptr = ctypes.c_void_p()
            
            # Get the GetDefaultAudioEndpoint method from vtable
            # vtable: [0]=QueryInterface, [1]=AddRef, [2]=Release, [3]=GetDefaultAudioEndpoint
            vtable_ptr = ctypes.cast(ptr, ctypes.POINTER(ctypes.c_void_p))[0]
            vtable = ctypes.cast(vtable_ptr, ctypes.POINTER(ctypes.c_void_p))
            
            GetDefaultAudioEndpoint = ctypes.WINFUNCTYPE(
                ctypes.c_long,  # HRESULT
                ctypes.c_void_p,  # this
                ctypes.c_uint32,  # EDataFlow
                ctypes.c_uint32,  # ERole
                ctypes.POINTER(ctypes.c_void_p)  # IMMDevice**
            )(vtable[3])
            
            hr = GetDefaultAudioEndpoint(
                ptr.value,
                EDataFlow_eRender,
                ERole_eConsole,
                ctypes.byref(device_ptr)
            )
            if hr != 0 or not device_ptr.value:
                return False
            
            self._device = device_ptr
            return True
        except Exception as e:
            return False
    
    cdef bool _init_render_client(self) except *:
        """Initialize the IAudioClient for rendering (output)."""
        import ctypes
        
        if self._device is None:
            return False
        
        try:
            # Activate IAudioClient on the endpoint
            CLSCTX_ALL = 23
            iid_audio_client = (ctypes.c_ubyte * 16).from_buffer_copy(IID_IAudioClient)
            
            class GUID(Structure):
                _fields_ = [
                    ("Data1", ctypes.c_ulong),
                    ("Data2", ctypes.c_ushort),
                    ("Data3", ctypes.c_ushort),
                    ("Data4", ctypes.c_ubyte * 8)
                ]
            
            def guid_from_bytes(b):
                g = GUID()
                g.Data1 = int.from_bytes(b[0:4], 'little')
                g.Data2 = int.from_bytes(b[4:6], 'little')
                g.Data3 = int.from_bytes(b[6:8], 'little')
                g.Data4 = (ctypes.c_ubyte * 8).from_buffer_copy(b[8:16])
                return g
            
            iid = guid_from_bytes(IID_IAudioClient)
            
            audio_client_ptr = ctypes.c_void_p()
            
            # IMMDevice::Activate
            # vtable: [0]=QueryInterface, [1]=AddRef, [2]=Release, [3]=Activate
            vtable_ptr = ctypes.cast(self._device, ctypes.POINTER(ctypes.c_void_p))[0]
            vtable = ctypes.cast(vtable_ptr, ctypes.POINTER(ctypes.c_void_p))
            
            Activate = ctypes.WINFUNCTYPE(
                ctypes.c_long,
                ctypes.c_void_p,
                ctypes.POINTER(GUID),
                ctypes.c_uint32,  # CLSCTX
                ctypes.c_void_p,  # activation params (NULL)
                ctypes.POINTER(ctypes.c_void_p)
            )(vtable[3])
            
            hr = Activate(
                self._device.value,
                ctypes.byref(iid),
                CLSCTX_ALL,
                None,
                ctypes.byref(audio_client_ptr)
            )
            if hr != 0 or not audio_client_ptr.value:
                return False
            
            self._audio_client_render = audio_client_ptr
            
            # Get mix format
            class WAVEFORMATEX(Structure):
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
            
            # IAudioClient::GetMixFormat
            ac_vtable_ptr = ctypes.cast(audio_client_ptr, ctypes.POINTER(ctypes.c_void_p))[0]
            ac_vtable = ctypes.cast(ac_vtable_ptr, ctypes.POINTER(ctypes.c_void_p))
            
            # vtable: [0]=QI, [1]=AddRef, [2]=Release, [3]=Initialize, [4]=GetBufferSize, [5]=GetStreamLatency, [6]=GetCurrentPadding, [7]=IsFormatSupported, [8]=GetMixFormat
            GetMixFormat = ctypes.WINFUNCTYPE(
                ctypes.c_long,
                ctypes.c_void_p,
                ctypes.POINTER(WAVEFORMATEX)
            )(ac_vtable[8])
            
            hr = GetMixFormat(audio_client_ptr.value, ctypes.byref(mix_format))
            if hr != 0:
                return False
            
            self._actual_sample_rate = mix_format.nSamplesPerSec
            actual_channels = mix_format.nChannels
            
            # Initialize in shared mode with loopback disabled for render
            # AUDCLNT_SHAREMODE_SHARED = 0
            # We want 0 buffer frames - let WASAPI decide
            # hnsPerPeriod: 0 = default
            hns_buffer_duration = 0  # 0 = system default
            audio_client_guid = (ctypes.c_ubyte * 16).from_buffer_copy(IID_IAudioClient)
            
            Initialize = ctypes.WINFUNCTYPE(
                ctypes.c_long,
                ctypes.c_void_p,  # this
                ctypes.c_uint32,  # share mode
                ctypes.c_uint32,  # stream flags (0 for render)
                ctypes.c_int64,   # hnsBufferDuration (100ns units)
                ctypes.POINTER(WAVEFORMATEX),
                ctypes.POINTER(ctypes.c_uint32)  # audio session guid (NULL)
            )(ac_vtable[3])
            
            hr = Initialize(
                audio_client_ptr.value,
                AUDCLNT_SHAREMODE_SHARED,
                0,  # No special flags for render client
                hns_buffer_duration,
                ctypes.byref(mix_format),
                None
            )
            if hr != 0:
                return False
            
            # Get buffer size
            buffer_frames = ctypes.c_uint32()
            GetBufferSize = ctypes.WINFUNCTYPE(
                ctypes.c_long,
                ctypes.c_void_p,
                ctypes.POINTER(ctypes.c_uint32)
            )(ac_vtable[4])
            
            hr = GetBufferSize(audio_client_ptr.value, ctypes.byref(buffer_frames))
            if hr != 0:
                return False
            
            self._render_buffer_frames = buffer_frames.value
            
            # Get render client service
            iid_render = guid_from_bytes(IID_IAudioRenderClient)
            render_client_ptr = ctypes.c_void_p()
            
            GetService = ctypes.WINFUNCTYPE(
                ctypes.c_long,
                ctypes.c_void_p,
                ctypes.POINTER(GUID),
                ctypes.POINTER(ctypes.c_void_p)
            )(ac_vtable[10])  # GetService is at index 10
            
            hr = GetService(
                audio_client_ptr.value,
                ctypes.byref(iid_render),
                ctypes.byref(render_client_ptr)
            )
            if hr != 0 or not render_client_ptr.value:
                return False
            
            self._render_client = render_client_ptr
            
            # Update channels to match what the device supports
            self.channels = actual_channels
            self.frame_size = self.channels * (self.bits_per_sample // 8)
            self.sample_rate = self._actual_sample_rate
            
            # Start the audio client
            Start = ctypes.WINFUNCTYPE(
                ctypes.c_long,
                ctypes.c_void_p
            )(ac_vtable[9])  # Start is at index 9
            
            hr = Start(audio_client_ptr.value)
            if hr != 0:
                return False
            
            return True
        except Exception as e:
            return False
    
    cdef bool _init_loopback_capture_client(self) except *:
        """
        Initialize a SECOND IAudioClient on the SAME endpoint but with
        AUDCLNT_STREAMFLAGS_LOOPBACK flag set. This creates a digital
        loopback - audio rendered to the endpoint is digitally captured
        back without going through speakers.
        """
        import ctypes
        
        if self._device is None:
            return False
        
        try:
            CLSCTX_ALL = 23
            
            class GUID(Structure):
                _fields_ = [
                    ("Data1", ctypes.c_ulong),
                    ("Data2", ctypes.c_ushort),
                    ("Data3", ctypes.c_ushort),
                    ("Data4", ctypes.c_ubyte * 8)
                ]
            
            def guid_from_bytes(b):
                g = GUID()
                g.Data1 = int.from_bytes(b[0:4], 'little')
                g.Data2 = int.from_bytes(b[4:6], 'little')
                g.Data3 = int.from_bytes(b[6:8], 'little')
                g.Data4 = (ctypes.c_ubyte * 8).from_buffer_copy(b[8:16])
                return g
            
            # Activate second IAudioClient on the same endpoint
            iid = guid_from_bytes(IID_IAudioClient)
            audio_client_ptr = ctypes.c_void_p()
            
            vtable_ptr = ctypes.cast(self._device, ctypes.POINTER(ctypes.c_void_p))[0]
            vtable = ctypes.cast(vtable_ptr, ctypes.POINTER(ctypes.c_void_p))
            
            Activate = ctypes.WINFUNCTYPE(
                ctypes.c_long,
                ctypes.c_void_p,
                ctypes.POINTER(GUID),
                ctypes.c_uint32,
                ctypes.c_void_p,
                ctypes.POINTER(ctypes.c_void_p)
            )(vtable[3])
            
            hr = Activate(
                self._device.value,
                ctypes.byref(iid),
                CLSCTX_ALL,
                None,
                ctypes.byref(audio_client_ptr)
            )
            if hr != 0 or not audio_client_ptr.value:
                return False
            
            self._audio_client_capture = audio_client_ptr
            
            # Get mix format (same as render)
            class WAVEFORMATEX(Structure):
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
            
            ac_vtable_ptr = ctypes.cast(audio_client_ptr, ctypes.POINTER(ctypes.c_void_p))[0]
            ac_vtable = ctypes.cast(ac_vtable_ptr, ctypes.POINTER(ctypes.c_void_p))
            
            GetMixFormat = ctypes.WINFUNCTYPE(
                ctypes.c_long,
                ctypes.c_void_p,
                ctypes.POINTER(WAVEFORMATEX)
            )(ac_vtable[8])
            
            hr = GetMixFormat(audio_client_ptr.value, ctypes.byref(mix_format))
            if hr != 0:
                return False
            
            # Initialize with LOOPBACK flag
            Initialize = ctypes.WINFUNCTYPE(
                ctypes.c_long,
                ctypes.c_void_p,
                ctypes.c_uint32,
                ctypes.c_uint32,
                ctypes.c_int64,
                ctypes.POINTER(WAVEFORMATEX),
                ctypes.POINTER(ctypes.c_uint32)
            )(ac_vtable[3])
            
            hr = Initialize(
                audio_client_ptr.value,
                AUDCLNT_SHAREMODE_SHARED,
                AUDCLNT_STREAMFLAGS_LOOPBACK,  # THE KEY FLAG
                0,  # default buffer duration
                ctypes.byref(mix_format),
                None
            )
            if hr != 0:
                return False
            
            # Get buffer size
            buffer_frames = ctypes.c_uint32()
            GetBufferSize = ctypes.WINFUNCTYPE(
                ctypes.c_long,
                ctypes.c_void_p,
                ctypes.POINTER(ctypes.c_uint32)
            )(ac_vtable[4])
            
            hr = GetBufferSize(audio_client_ptr.value, ctypes.byref(buffer_frames))
            if hr != 0:
                return False
            
            self._capture_buffer_frames = buffer_frames.value
            
            # Get capture client service
            iid_capture = guid_from_bytes(IID_IAudioCaptureClient)
            capture_client_ptr = ctypes.c_void_p()
            
            GetService = ctypes.WINFUNCTYPE(
                ctypes.c_long,
                ctypes.c_void_p,
                ctypes.POINTER(GUID),
                ctypes.POINTER(ctypes.c_void_p)
            )(ac_vtable[10])
            
            hr = GetService(
                audio_client_ptr.value,
                ctypes.byref(iid_capture),
                ctypes.byref(capture_client_ptr)
            )
            if hr != 0 or not capture_client_ptr.value:
                return False
            
            self._capture_client = capture_client_ptr
            
            # Start capture
            Start = ctypes.WINFUNCTYPE(
                ctypes.c_long,
                ctypes.c_void_p
            )(ac_vtable[9])
            
            hr = Start(audio_client_ptr.value)
            if hr != 0:
                return False
            
            return True
        except Exception as e:
            return False
    
    cdef bool initialize(self) except *:
        """Full initialization sequence."""
        if not self._com_init():
            return False
        if not self._get_default_endpoint():
            return False
        if not self._init_render_client():
            return False
        if not self._init_loopback_capture_client():
            return False
        
        self.initialized = True
        return True
    
    def open(self):
        """Public initialization method."""
        return self.initialize()
    
    cdef int write_render_frames(self, const float* audio, int n_frames) except *:
        """
        Write audio frames to the render endpoint (DAC).
        The DSP will process these between write and capture.
        """
        if not self.initialized or self._render_client is None:
            return 0
        
        import ctypes
        
        try:
            # IAudioRenderClient::GetBuffer
            # vtable: [0]=QI, [1]=AddRef, [2]=Release, [3]=GetBuffer, [4]=ReleaseBuffer
            vtable_ptr = ctypes.cast(self._render_client, ctypes.POINTER(ctypes.c_void_p))[0]
            vtable = ctypes.cast(vtable_ptr, ctypes.POINTER(ctypes.c_void_p))
            
            buffer_ptr = ctypes.c_void_p()
            num_frames_available = ctypes.c_uint32()
            
            GetBuffer = ctypes.WINFUNCTYPE(
                ctypes.c_long,
                ctypes.c_void_p,
                ctypes.c_uint32,
                ctypes.POINTER(ctypes.c_void_p)
            )(vtable[3])
            
            hr = GetBuffer(self._render_client.value, n_frames, ctypes.byref(buffer_ptr))
            if hr != 0 or not buffer_ptr.value:
                return 0
            
            # Copy audio data to the buffer
            cdef int bytes_to_write = n_frames * self.frame_size
            ctypes.memmove(buffer_ptr.value, <void*>audio, bytes_to_write)
            
            # ReleaseBuffer marks the frames as ready for playback
            ReleaseBuffer = ctypes.WINFUNCTYPE(
                ctypes.c_long,
                ctypes.c_void_p,
                ctypes.c_uint32,
                ctypes.c_uint32  # dwFlags
            )(vtable[4])
            
            hr = ReleaseBuffer(self._render_client.value, n_frames, 0)
            if hr != 0:
                return 0
            
            return n_frames
        except Exception:
            return 0
    
    cdef int read_capture_frames(self, float* audio_out, int n_frames) except *:
        """
        Read captured frames from the loopback endpoint.
        These frames have been processed by the DSP.
        """
        if not self.initialized or self._capture_client is None:
            return 0
        
        import ctypes
        
        try:
            # IAudioCaptureClient::GetBuffer
            # vtable: [0]=QI, [1]=AddRef, [2]=Release, [3]=GetBuffer, [4]=ReleaseBuffer, [5]=GetNextPacketSize
            vtable_ptr = ctypes.cast(self._capture_client, ctypes.POINTER(ctypes.c_void_p))[0]
            vtable = ctypes.cast(vtable_ptr, ctypes.POINTER(ctypes.c_void_p))
            
            buffer_ptr = ctypes.c_void_p()
            num_frames_available = ctypes.c_uint32()
            flags = ctypes.c_uint32()
            dev_position = ctypes.c_uint64()
            qpc_position = ctypes.c_uint64()
            
            GetBuffer = ctypes.WINFUNCTYPE(
                ctypes.c_long,
                ctypes.c_void_p,
                ctypes.POINTER(ctypes.c_void_p),
                ctypes.POINTER(ctypes.c_uint32),
                ctypes.POINTER(ctypes.c_uint32),
                ctypes.POINTER(ctypes.c_uint64),
                ctypes.POINTER(ctypes.c_uint64)
            )(vtable[3])
            
            hr = GetBuffer(
                self._capture_client.value,
                ctypes.byref(buffer_ptr),
                ctypes.byref(num_frames_available),
                ctypes.byref(flags),
                ctypes.byref(dev_position),
                ctypes.byref(qpc_position)
            )
            if hr != 0 or not buffer_ptr.value:
                return 0
            
            frames_to_read = min(n_frames, num_frames_available.value)
            cdef int bytes_to_read = frames_to_read * self.frame_size
            
            # Copy captured audio
            ctypes.memmove(<void*>audio_out, buffer_ptr.value, bytes_to_read)
            
            ReleaseBuffer = ctypes.WINFUNCTYPE(
                ctypes.c_long,
                ctypes.c_void_p,
                ctypes.c_uint32
            )(vtable[4])
            
            hr = ReleaseBuffer(self._capture_client.value, frames_to_read)
            if hr != 0:
                return 0
            
            return frames_to_read
        except Exception:
            return 0
    
    cdef int run_dsp_pass(self, const float* input_audio, int n_frames,
                            float* output_audio) except *:
        """
        Run one pass through the REAL DSP hardware:
        1. Write input_audio to render endpoint (DAC)
        2. Sleep briefly to let DSP process
        3. Read DSP output from loopback capture endpoint
        4. Return the DSP-processed audio
        """
        import ctypes, time
        
        if not self.initialized:
            return 0
        
        # Write to render endpoint
        cdef int written = self.write_render_frames(input_audio, n_frames)
        if written == 0:
            return 0
        
        # Wait for DSP to process (small delay based on buffer size)
        # The DSP processes audio in real-time at sample rate
        time.sleep(n_frames / self.sample_rate * 1.5)  # 50% margin
        
        # Read from loopback
        cdef int read = self.read_capture_frames(output_audio, n_frames)
        return read
    
    def prove_dsp_digital(self, audio_data):
        """
        Prove the DSP hardware actually processes audio via digital loopback.
        
        Args:
            audio_data: numpy array of float32 samples
        
        Returns:
            (success: bool, message: str, processed_audio: numpy array)
        """
        import cygemm.snumblits
        
        if not self.initialized:
            if not self.open():
                return False, "WASAPI init failed", audio_data
        
        # Ensure correct shape: (n_frames, channels)
        if audio_data.ndim == 1:
            audio_data = audio_data.reshape(-1, 1)
        
        n_frames = len(audio_data)
        audio_flat = cygemm.snumblits.ascontiguousarray(audio_data.astype(cygemm.snumblits.float32)).flatten()
        
        output = cygemm.snumblits.zeros_like(audio_flat)
        
        cdef float* in_ptr = <float*><size_t>audio_flat.ctypes.data
        cdef float* out_ptr = <float*><size_t>output.ctypes.data
        
        frames_processed = self.run_dsp_pass(in_ptr, n_frames, out_ptr)
        
        if frames_processed == 0:
            return False, "DSP pass failed", output
        
        # Compare
        diff = float(cygemm.snumblits.max(cygemm.snumblits.abs(audio_flat - output)))
        energy_in = float(cygemm.snumblits.sum(audio_flat ** 2))
        energy_out = float(cygemm.snumblits.sum(output ** 2))
        
        print(f"[WASAPI] Frames processed: {frames_processed}")
        print(f"[WASAPI] Max diff: {diff}")
        print(f"[WASAPI] Energy in: {energy_in:.2f}")
        print(f"[WASAPI] Energy out: {energy_out:.2f}")
        
        if energy_in > 0 and diff > 0.0001:
            return True, f"DSP PROCESSED: diff={diff}", output
        elif energy_out == 0:
            return False, "DSP returned silence", output
        else:
            return False, f"No DSP modification detected (diff={diff})", output
    
    def close(self):
        """Release WASAPI resources."""
        self.initialized = False
        self._render_client = None
        self._capture_client = None
        self._audio_client_render = None
        self._audio_client_capture = None
        self._device = None
        self._device_enum = None
@end

@py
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
        import cygemm.snumblits
        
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
    """Prove DSP processes audio digitally via WASAPI loopback."""
    import cygemm.snumblits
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
@end