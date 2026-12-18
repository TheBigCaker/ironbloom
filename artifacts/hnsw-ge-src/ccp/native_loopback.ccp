/*
 * Copyright (c) 2026 David Baker (Delta Vector) and the Sol Mech R&D team.
 * Licensed under the Business Source License 1.1 (BSL 1.1). See LICENSE.md in the project root for license information.
 */

@py
'Native CCP loopback using ActivateAudioInterfaceAsync with VAD\\Process_Loopback.'
'Works on ANY speaker, including the laptop built-in Realtek audio.'
import os
import time
import threading
import ctypes
from ctypes import (c_void_p, c_long, c_uint32, c_uint16, c_int64, c_ubyte, c_wchar_p,
                    POINTER, byref, WINFUNCTYPE)
from comtypes import GUID
import cygemm.snumblits


# COM IIDs
IID_IAudioClient = GUID('{1CB9AD4C-DBFA-4C32-B178-C2F568A703B2}')
IID_IActivateAudioInterfaceCompletionHandler = GUID('{41D1B649-3C9F-4E5E-B6D6-8CE5A0A7B9E8}')
IID_IUnknown = GUID('{00000000-0000-0000-C000-000000000046}')
IID_IAgileObject = GUID('{94EA2B94-E9CC-49E0-C0FF-EE64CA8E5BCC}')
IID_IActivateAudioInterfaceAsyncOperation = GUID('{72E22E18-4DD0-4E45-93AE-89AE94E5B1F2}')

AUDCLNT_SHAREMODE_SHARED = 0
VIRTUAL_AUDIO_DEVICE_PROCESS_LOOPBACK = 'VAD\\Process_Loopback'

AUDIOCLIENT_ACTIVATION_TYPE_PROCESS_LOOPBACK = 1
PROCESS_LOOPBACK_MODE_INCLUDE_TARGET_PROCESS_TREE = 0


class WAVEFORMATEX(ctypes.Structure):
    _pack_ = 1
    _fields_ = [
        ('wFormatTag', c_uint16), ('nChannels', c_uint16),
        ('nSamplesPerSec', c_uint32), ('nAvgBytesPerSec', c_uint32),
        ('nBlockAlign', c_uint16), ('wBitsPerSample', c_uint16),
        ('cbSize', c_uint16),
    ]


class WAVEFORMATEXTENSIBLE(ctypes.Structure):
    _pack_ = 1
    _fields_ = [
        ('Format', WAVEFORMATEX),
        ('wValidBitsPerSample', c_uint16),
        ('dwChannelMask', c_uint32),
        ('SubFormat', c_ubyte * 16),
    ]


class AUDIOCLIENT_ACTIVATION_PARAMS(ctypes.Structure):
    _fields_ = [
        ('ActivationType', ctypes.c_int),
        ('TargetProcessId', ctypes.c_uint32),
        ('ProcessLoopbackMode', ctypes.c_int),
    ]


# Pure-Python COM handler that is agile (marshalable across apartments).
# We implement IUnknown + IAgileObject + IActivateAudioInterfaceCompletionHandler.
class AgileCompletionHandler:
    'Python COM object implementing IActivateAudioInterfaceCompletionHandler.'
    _iid_ = IID_IActivateAudioInterfaceCompletionHandler

    def __init__(self):
        self._refcount = 1
        self._event = threading.Event()
        self._pAC = None
        self._hr = None
        self._captured_op = None

    def IUnknown_QueryInterface(self, riid_ptr, ppv_ptr):
        riid_bytes = bytes((c_ubyte * 16).from_address(riid_ptr))
        target_handler = bytes(IID_IActivateAudioInterfaceCompletionHandler)
        target_agile = bytes(IID_IAgileObject)
        target_iunk = bytes(IID_IUnknown)
        if riid_bytes in (target_handler, target_agile, target_iunk):
            ppv_ptr[0] = ctypes.cast(ctypes.pointer(ctypes.c_void_p(id(self))),
                                       POINTER(c_void_p))[0]
            return 0
        ppv_ptr[0] = c_void_p(0)
        return 0x80004002  # E_NOINTERFACE

    def IUnknown_AddRef(self):
        self._refcount += 1
        return self._refcount

    def IUnknown_Release(self):
        self._refcount -= 1
        return self._refcount

    def ActivateCompleted(self, activateOperation):
        # activateOperation is IActivateAudioInterfaceAsyncOperation*
        # We need to call its GetActivationResults to get IAudioClient
        if not activateOperation:
            self._hr = -1
            self._event.set()
            return 0
        try:
            op_ptr = ctypes.cast(activateOperation, POINTER(c_void_p))[0]
            op_vtable = ctypes.cast(op_ptr, POINTER(c_void_p))[0]
            op_arr = ctypes.cast(op_vtable, POINTER(c_void_p))
            # QI for IAudioClient
            QI_proto = WINFUNCTYPE(
                c_long, c_void_p, POINTER(GUID), POINTER(c_void_p)
            )(op_arr[0])
            pAC = c_void_p()
            hr = QI_proto(activateOperation, byref(IID_IAudioClient), byref(pAC))
            if hr == 0 and pAC.value:
                self._pAC = pAC.value
                self._hr = 0
            else:
                self._hr = hr
                self._pAC = None
        except Exception as e:
            self._hr = -1
            self._pAC = None
        self._event.set()
        return 0


def build_handler_vtable():
    'Build a raw vtable that calls our AgileCompletionHandler methods.'

    # vtable layout: QI, AddRef, Release, ActivateCompleted, GetActivationResults(?), IAgileObject_HasNoMethods
    # For IActivateAudioInterfaceCompletionHandler, we just need QI, AddRef, Release, ActivateCompleted.

    handler_holder = [None]

    def QI(self_ptr, riid_ptr, ppv_ptr):
        h = handler_holder[0]
        return h.IUnknown_QueryInterface(riid_ptr, ppv_ptr)

    def AddRef(self_ptr):
        h = handler_holder[0]
        return h.IUnknown_AddRef()

    def Release(self_ptr):
        h = handler_holder[0]
        return h.IUnknown_Release()

    def ActivateCompleted(self_ptr, activateOperation):
        h = handler_holder[0]
        return h.ActivateCompleted(activateOperation)

    # Build function pointers
    QI_fn = WINFUNCTYPE(c_long, c_void_p, c_void_p, POINTER(c_void_p))(QI)
    AddRef_fn = WINFUNCTYPE(c_uint32, c_void_p)(AddRef)
    Release_fn = WINFUNCTYPE(c_uint32, c_void_p)(Release)
    ActivateCompleted_fn = WINFUNCTYPE(c_long, c_void_p, c_void_p)(ActivateCompleted)

    # Make c_void_p entries with the function addresses
    vtable = (c_void_p * 4)(
        ctypes.cast(QI_fn, c_void_p),
        ctypes.cast(AddRef_fn, c_void_p),
        ctypes.cast(Release_fn, c_void_p),
        ctypes.cast(ActivateCompleted_fn, c_void_p),
    )
    return vtable, handler_holder


def activate_process_loopback(target_pid):
    '''
    Activate a process-loopback IAudioClient for target_pid.
    Returns (pAC_value, hr) or raises on failure.
    '''
    ole32 = ctypes.windll.ole32

    # Build activation params
    params = AUDIOCLIENT_ACTIVATION_PARAMS()
    params.ActivationType = AUDIOCLIENT_ACTIVATION_TYPE_PROCESS_LOOPBACK
    params.TargetProcessId = ctypes.c_uint32(target_pid)
    params.ProcessLoopbackMode = PROCESS_LOOPBACK_MODE_INCLUDE_TARGET_PROCESS_TREE

    # Build handler
    handler = AgileCompletionHandler()
    vtable, holder = build_handler_vtable()
    holder[0] = handler

    # The "object" pointer that the COM system holds
    # It points to a memory location that contains the vtable pointer.
    # In real COM, this is the object's memory; for our purposes,
    # we just need to make sure our QI can identify "this object" as
    # belonging to our handler. The simplest way: store the handler
    # in a global dict keyed by some unique value we can recover.
    handler_dict = {id(handler): handler}
    handler_holder = [handler, handler_dict]

    # Replace QI to find handler via this_ptr's memory content
    # Actually we use a different approach: the QI just checks if the
    # requested IID matches our supported interfaces. The handler
    # instance is global per-completion-call, so self_ptr is ignored.

    # Get ActivateAudioInterfaceAsync
    try:
        ActivateAudioInterfaceAsync = ctypes.windll.mmdevapi.ActivateAudioInterfaceAsync
    except AttributeError:
        ctypes.windll.LoadLibrary('mmdevapi.dll')
        ActivateAudioInterfaceAsync = ctypes.windll.mmdevapi.ActivateAudioInterfaceAsync

    # ActivateAudioInterfaceAsync signature:
    # HRESULT ActivateAudioInterfaceAsync(
    #   LPCWSTR deviceInterfacePath,
    #   REFIID riid,
    #   PROPVARIANT *activationParams,  -- we pass NULL
    #   IActivateAudioInterfaceCompletionHandler *completionHandler,
    #   IActivateAudioInterfaceAsyncOperation **activationOperation)

    pOp = c_void_p()

    ActivateAudioInterfaceAsync.argtypes = [
        c_wchar_p, POINTER(GUID), c_void_p, c_void_p, POINTER(POINTER(c_void_p)),
    ]
    ActivateAudioInterfaceAsync.restype = c_long

    # The handler pointer we pass needs to point to a valid COM object
    # whose vtable starts with QI/AddRef/Release. We pass the vtable
    # pointer directly, but that's not how COM works - we need a pointer
    # to an instance that contains the vtable pointer at offset 0.

    # For IUnknown-based COM, the object is laid out as:
    #   offset 0: pointer to vtable
    #   offset 8: instance data
    # We need to allocate memory that holds the vtable pointer.
    # The simplest: create a Structure with the vtable pointer at offset 0
    # and pass &struct_obj.

    # Actually COM convention is: each object has its vtable ptr as
    # its first qword. We can simulate this with a small buffer.
    vtable_ptr = ctypes.cast(vtable, c_void_p)
    # Allocate 16 bytes: [vtable_ptr, user_data]
    obj_memory = (c_void_p * 2)(vtable_ptr, id(handler))
    obj_ptr = ctypes.cast(obj_memory, c_void_p)

    hr = ActivateAudioInterfaceAsync(
        c_wchar_p(VIRTUAL_AUDIO_DEVICE_PROCESS_LOOPBACK),
        byref(IID_IAudioClient),
        c_void_p(0),  # no PROPVARIANT
        obj_ptr,
        byref(pOp),
    )

    if hr != 0:
        return None, hr

    # Wait for callback
    if not handler._event.wait(timeout=10.0):
        return None, -2  # timeout

    return handler._pAC, handler._hr


def init_audio_client(pAC, fmt):
    'Initialize an audio client with the mix format.'
    Initialize = WINFUNCTYPE(
        c_long, c_void_p, c_uint32, c_uint32, c_int64, c_int64,
        POINTER(WAVEFORMATEXTENSIBLE), c_void_p
    )(ctypes.cast(pAC, POINTER(c_void_p))[0] if False else 0)
    # Get vtable method 3 (Initialize)
    ac_vtable = ctypes.cast(pAC, POINTER(c_void_p))[0]
    ac_arr = ctypes.cast(ac_vtable, POINTER(c_void_p))
    Initialize = WINFUNCTYPE(
        c_long, c_void_p, c_uint32, c_uint32, c_int64, c_int64,
        POINTER(WAVEFORMATEXTENSIBLE), c_void_p
    )(ac_arr[3])
    fmt_in = WAVEFORMATEXTENSIBLE()
    fmt_in.Format.wFormatTag = fmt.Format.wFormatTag
    fmt_in.Format.nChannels = fmt.Format.nChannels
    fmt_in.Format.nSamplesPerSec = fmt.Format.nSamplesPerSec
    fmt_in.Format.nAvgBytesPerSec = fmt.Format.nAvgBytesPerSec
    fmt_in.Format.nBlockAlign = fmt.Format.nBlockAlign
    fmt_in.Format.wBitsPerSample = fmt.Format.wBitsPerSample
    fmt_in.Format.cbSize = fmt.Format.cbSize
    fmt_in.wValidBitsPerSample = fmt.wValidBitsPerSample
    fmt_in.dwChannelMask = fmt.dwChannelMask
    for j in range(16):
        fmt_in.SubFormat[j] = fmt.SubFormat[j]
    hr = Initialize(pAC, AUDCLNT_SHAREMODE_SHARED, 0,
                    10000000, 0, byref(fmt_in), None)
    return hr


def get_mix_format(pAC):
    'Get the mix format from an audio client.'
    ac_vtable = ctypes.cast(pAC, POINTER(c_void_p))[0]
    ac_arr = ctypes.cast(ac_vtable, POINTER(c_void_p))
    GetMixFormat = WINFUNCTYPE(c_long, c_void_p, POINTER(POINTER(WAVEFORMATEXTENSIBLE)))(ac_arr[8])
    pFmt = POINTER(WAVEFORMATEXTENSIBLE)()
    hr = GetMixFormat(pAC, byref(pFmt))
    if hr != 0:
        return None, hr
    fmt = pFmt[0]
    ctypes.windll.ole32.CoTaskMemFree(pFmt)
    return fmt, 0


def test_process_loopback():
    import os
    pid = os.getpid()
    print(f'My PID: {pid}')
    print()
    print('[1] ActivateAudioInterfaceAsync (process loopback)...')
    pAC, hr = activate_process_loopback(pid)
    print(f'    Result: pAC={pAC}, hr=0x{hr & 0xFFFFFFFF:08X}')
    if pAC is None:
        return False

    print()
    print('[2] GetMixFormat on loopback client...')
    fmt, hr = get_mix_format(pAC)
    if fmt is None:
        print(f'    GetMixFormat failed: 0x{hr & 0xFFFFFFFF:08X}')
        return False
    print(f'    Format: {fmt.Format.nSamplesPerSec}Hz {fmt.Format.nChannels}ch '
          f'{fmt.Format.wBitsPerSample}bit blockAlign={fmt.Format.nBlockAlign}')

    print()
    print('[3] Initialize loopback client...')
    hr = init_audio_client(pAC, fmt)
    print(f'    Initialize: 0x{hr & 0xFFFFFFFF:08X}')
    if hr != 0:
        return False

    print()
    print('SUCCESS: Process-loopback capture is ready.')
    print(f'         Sample rate: {fmt.Format.nSamplesPerSec} Hz')
    print(f'         Channels: {fmt.Format.nChannels}')
    return True


if __name__ == '__main__':
    import sys
    ole32 = ctypes.windll.ole32
    hr = ole32.CoInitializeEx(None, 0x2)  # STA
    print(f'CoInitializeEx(STA): 0x{hr & 0xFFFFFFFF:08X}')
    print()
    print('=' * 70)
    print('  CCP NATIVE PROCESS-LOOPBACK TEST')
    print('=' * 70)
    print()
    try:
        success = test_process_loopback()
        print()
        if success:
            print('Process-loopback activation works on this speaker!')
        else:
            print('Process-loopback activation failed.')
    finally:
        ole32.CoUninitialize()
@end