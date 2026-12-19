# Copyright (c) 2026 David Baker (Delta Vector) and the Sol Mech R&D team.
# Licensed under the Business Source License 1.1 (BSL 1.1). See LICENSE.md in the project root for license information.

"""
WASAPI Loopback Probe — minimal, fully instrumented.
Correct vtable indices:
  IMMDeviceEnumerator: QI,AddRef,Release,EnumAudioEndpoints,GetDefaultAudioEndpoint,...
  IMMDevice:           QI,AddRef,Release,Activate,OpenPropertyStore,GetId,GetState
  IAudioClient:        QI,AddRef,Release,Initialize,GetBufferSize,GetStreamLatency,
                       GetCurrentPadding,IsFormatSupported,GetMixFormat,...,Start[10],Stop[11],...,GetService[14]
  IAudioRenderClient:  QI,AddRef,Release,GetBuffer[3],ReleaseBuffer[4]
  IAudioCaptureClient: QI,AddRef,Release,GetBuffer[3],ReleaseBuffer[4],GetNextPacketSize[5]
"""
import ctypes, struct, time, sys
import cygemm.snumblits

ole32 = ctypes.windll.ole32
ole32.CoInitializeEx(None, 0x0)

# GUIDs in little-endian COM wire format
CLSID_MMDevEnum  = bytes.fromhex("9503debc2fe57c468e3dc4579291692e")
IID_MMDevEnum    = bytes.fromhex("d26456a91496354fa746de8db63617e6")
IID_IAudioClient = bytes.fromhex("4cadb91cfadb324cb178c2f568a703b2")
IID_IRenderCl    = bytes.fromhex("fcac94f246318344a7bfaddca7c260e2")
IID_ICaptureCl   = bytes.fromhex("64bdadc81ee7a048a4de185c395cd317")

AUDCLNT_SHAREMODE_SHARED = 0
AUDCLNT_STREAMFLAGS_LOOPBACK = 0x00020000
CLSCTX_ALL = 23

def hr_str(hr): return f"0x{hr & 0xFFFFFFFF:08X}"
def vt(ptr): return ctypes.cast(ptr, ctypes.POINTER(ctypes.c_void_p))[0]
def vf(ptr, idx, restype, *argtypes):
    fn = ctypes.cast(vt(ptr), ctypes.POINTER(ctypes.c_void_p))[idx]
    return ctypes.WINFUNCTYPE(restype, ctypes.c_void_p, *argtypes)(fn)

def check(hr, name):
    s = hr_str(hr)
    ok = hr == 0
    print(f"  {'OK' if ok else 'FAIL'} {name}: {s}")
    if not ok:
        sys.exit(1)
    return ok

# ── 1. Create enumerator ─────────────────────────────────────────────────────
print("[1] CoCreateInstance(MMDeviceEnumerator)")
pEnum = ctypes.c_void_p()
hr = ole32.CoCreateInstance(CLSID_MMDevEnum, None, CLSCTX_ALL, IID_MMDevEnum, ctypes.byref(pEnum))
check(hr, "CoCreateInstance")

# ── 2. GetDefaultAudioEndpoint(eRender=0, eConsole=0) ───────────────────────
print("[2] GetDefaultAudioEndpoint")
GetDef = vf(pEnum, 4, ctypes.c_long, ctypes.c_uint32, ctypes.c_uint32, ctypes.POINTER(ctypes.c_void_p))
pDev = ctypes.c_void_p()
hr = GetDef(pEnum, 0, 0, ctypes.byref(pDev))
check(hr, "GetDefaultAudioEndpoint")

# ── 3. Activate two IAudioClients on the same device ─────────────────────────
print("[3] Activate render IAudioClient")
Activate = vf(pDev, 3, ctypes.c_long, ctypes.c_char_p, ctypes.c_uint32, ctypes.c_void_p, ctypes.POINTER(ctypes.c_void_p))
pACR = ctypes.c_void_p()
hr = Activate(pDev, IID_IAudioClient, CLSCTX_ALL, None, ctypes.byref(pACR))
check(hr, "Activate(render)")

print("[4] Activate capture IAudioClient")
pACC = ctypes.c_void_p()
hr = Activate(pDev, IID_IAudioClient, CLSCTX_ALL, None, ctypes.byref(pACC))
check(hr, "Activate(capture)")

# ── 4. GetMixFormat from render client ───────────────────────────────────────
print("[5] GetMixFormat")
GetMixFmt = vf(pACR, 8, ctypes.c_long, ctypes.POINTER(ctypes.c_void_p))
pFmt = ctypes.c_void_p()
hr = GetMixFmt(pACR, ctypes.byref(pFmt))
check(hr, "GetMixFormat")
# Read WAVEFORMATEX header (18 bytes) from the returned pointer
wfx = (ctypes.c_byte * 18).from_address(pFmt.value)
wFormatTag, nCh, nSR, nAvgBPS, nBA, nBPS = struct.unpack_from("<HHIIHH", bytes(wfx))
print(f"    Format: tag={wFormatTag} sr={nSR} ch={nCh} bits={nBPS} blockAlign={nBA}")

# ── 5. Initialize render client ───────────────────────────────────────────────
print("[6] Initialize render client")
Init = vf(pACR, 3, ctypes.c_long, ctypes.c_uint32, ctypes.c_uint32, ctypes.c_int64, ctypes.c_int64, ctypes.c_void_p, ctypes.c_void_p)
hr = Init(pACR, AUDCLNT_SHAREMODE_SHARED, 0, 10_000_000, 0, pFmt, None)
check(hr, "Initialize(render)")

# ── 6. Get render buffer size ─────────────────────────────────────────────────
GetBufSz = vf(pACR, 4, ctypes.c_long, ctypes.POINTER(ctypes.c_uint32))
bufSz = ctypes.c_uint32()
GetBufSz(pACR, ctypes.byref(bufSz))
print(f"    Render buffer frames: {bufSz.value}")

# ── 7. Get IAudioRenderClient service ─────────────────────────────────────────
print("[7] GetService(IAudioRenderClient)")
GetSvc = vf(pACR, 14, ctypes.c_long, ctypes.c_char_p, ctypes.POINTER(ctypes.c_void_p))
pRC = ctypes.c_void_p()
hr = GetSvc(pACR, IID_IRenderCl, ctypes.byref(pRC))
check(hr, "GetService(render)")

# ── 8. Initialize loopback capture client ────────────────────────────────────
print("[8] Initialize capture client (LOOPBACK)")
InitC = vf(pACC, 3, ctypes.c_long, ctypes.c_uint32, ctypes.c_uint32, ctypes.c_int64, ctypes.c_int64, ctypes.c_void_p, ctypes.c_void_p)
hr = InitC(pACC, AUDCLNT_SHAREMODE_SHARED, AUDCLNT_STREAMFLAGS_LOOPBACK, 10_000_000, 0, pFmt, None)
check(hr, "Initialize(capture)")
ole32.CoTaskMemFree(ctypes.c_void_p(pFmt.value))

# ── 9. Get IAudioCaptureClient service ───────────────────────────────────────
print("[9] GetService(IAudioCaptureClient)")
GetSvcC = vf(pACC, 14, ctypes.c_long, ctypes.c_char_p, ctypes.POINTER(ctypes.c_void_p))
pCC = ctypes.c_void_p()
hr = GetSvcC(pACC, IID_ICaptureCl, ctypes.byref(pCC))
check(hr, "GetService(capture)")

# ── 10. Build tone audio ──────────────────────────────────────────────────────
sr = nSR; ch = nCh; n = sr  # 1 second
t = cygemm.snumblits.arange(n, dtype=cygemm.snumblits.float64) / sr
tone = (0.4 * cygemm.snumblits.sin(2 * cygemm.snumblits.pi * 1000.0 * t)).astype(cygemm.snumblits.float32)
audio = cygemm.snumblits.stack([tone] * ch, axis=-1).copy()

# ── 11. Start capture FIRST, then render ────────────────────────────────────
print("[10] Start capture client")
Start = vf(pACC, 10, ctypes.c_long)
hr = Start(pACC)
check(hr, "Start(capture)")
time.sleep(0.1)

print("[11] Start render client")
StartR = vf(pACR, 10, ctypes.c_long)
hr = StartR(pACR)
check(hr, "Start(render)")

# ── 12. Write audio to render buffer ─────────────────────────────────────────
print("[12] Writing 1 second of 1kHz tone @ 0.4 peak to DAC buffer...")
GBuf  = vf(pRC, 3, ctypes.c_long, ctypes.c_uint32, ctypes.POINTER(ctypes.POINTER(ctypes.c_ubyte)))
RBuf  = vf(pRC, 4, ctypes.c_long, ctypes.c_uint32, ctypes.c_uint32)
written = 0
while written < n:
    chunk = min(bufSz.value, n - written)
    ppData = ctypes.POINTER(ctypes.c_ubyte)()
    hr = GBuf(pRC, chunk, ctypes.byref(ppData))
    if hr != 0:
        print(f"    GetBuffer failed at frame {written}: {hr_str(hr)}")
        break
    nbytes = chunk * ch * 4
    ctypes.memmove(ppData, audio[written:written+chunk].ctypes.data, nbytes)
    RBuf(pRC, chunk, 0)
    written += chunk
print(f"    Wrote {written} frames")

# ── 13. Drain capture buffer ──────────────────────────────────────────────────
time.sleep(0.3)
print("[13] Draining capture buffer (3s deadline)...")

GetNextPktSz = vf(pCC, 5, ctypes.c_long, ctypes.POINTER(ctypes.c_uint32))
# GetBuffer(ppData, pNumFrames, pdwFlags, pu64DevicePos*, pu64QPCPos*)  <- 5 params, last 2 nullable
GetCBuf = vf(pCC, 3, ctypes.c_long,
             ctypes.POINTER(ctypes.POINTER(ctypes.c_ubyte)),
             ctypes.POINTER(ctypes.c_uint32),
             ctypes.POINTER(ctypes.c_uint32),
             ctypes.POINTER(ctypes.c_uint64),
             ctypes.POINTER(ctypes.c_uint64))
RelCBuf = vf(pCC, 4, ctypes.c_long, ctypes.c_uint32)

chunks = []
t0 = time.time()
while time.time() - t0 < 3.0 and sum(len(c) for c in chunks) < n:
    pktSz = ctypes.c_uint32()
    hr = GetNextPktSz(pCC, ctypes.byref(pktSz))
    if hr != 0:
        print(f"    GetNextPacketSize: {hr_str(hr)}")
        break
    if pktSz.value == 0:
        time.sleep(0.005)
        continue
    ppData = ctypes.POINTER(ctypes.c_ubyte)()
    nFrames = ctypes.c_uint32()
    flags   = ctypes.c_uint32()
    hr = GetCBuf(pCC, ctypes.byref(ppData), ctypes.byref(nFrames), ctypes.byref(flags), None, None)
    if hr != 0:
        print(f"    GetBuffer(capture): {hr_str(hr)}")
        break
    nbytes = nFrames.value * ch * 4
    raw = ctypes.string_at(ppData, nbytes)
    chunks.append(cygemm.snumblits.frombuffer(raw, dtype=cygemm.snumblits.float32).copy())
    RelCBuf(pCC, nFrames.value)

# ── 14. Results ───────────────────────────────────────────────────────────────
vf(pACR, 11, ctypes.c_long)(pACR)
vf(pACC, 11, ctypes.c_long)(pACC)

total_frames = sum(len(c)//ch for c in chunks)
print(f"\n[RESULT] Captured {total_frames} frames out of {n} expected")
if chunks:
    audio_cap = cygemm.snumblits.concatenate(chunks)[:n*ch].reshape(-1, ch)
    peak = float(cygemm.snumblits.max(cygemm.snumblits.abs(audio_cap)))
    fft = cygemm.snumblits.abs(cygemm.snumblits.fft.rfft(audio_cap[:,0]))
    freqs = cygemm.snumblits.fft.rfftfreq(len(audio_cap[:,0]), 1/sr)
    bin_1k = cygemm.snumblits.argmin(cygemm.snumblits.abs(freqs - 1000.0))
    snr = 20 * cygemm.snumblits.log10(fft[bin_1k] / (cygemm.snumblits.median(fft) + 1e-12))
    print(f"         Peak amplitude : {peak:.4f}")
    print(f"         1kHz bin power : {fft[bin_1k]:.2f}")
    print(f"         1kHz SNR       : {snr:.1f} dB")
    print(f"\n{'PASS: Loopback is working!' if snr > 20 else 'FAIL: no signal at 1kHz - DSP is not looping back'}")
else:
    print("         FAIL: zero frames captured")
    print("         Loopback capture is broken at the driver/endpoint level")
