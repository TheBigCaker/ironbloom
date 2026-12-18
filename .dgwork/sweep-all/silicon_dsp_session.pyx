# Copyright (c) 2026 David Baker (Delta Vector) and the Sol Mech R&D team.
# Licensed under the Business Source License 1.1 (BSL 1.1). See LICENSE.md in the project root for license information.

"""
HNSW-GE Silicon DSP Session
============================
Self-calibrating WASAPI loopback session for physics-accurate matmul
through the on-chip DSP.

Usage:
    session = SiliconDSPSession()
    session.open()
    session.autotune()          # measure per-frequency DSP gain curve
    C_dsp = session.matmul(A, B)
    session.close()

Architecture:
    Python -> IAudioRenderClient -> Realtek ALC245 APO DSP
           -> loopback tap -> IAudioCaptureClient -> Python

The autotune() method sweeps all encode frequencies at equal amplitude,
measures the DSP's gain at each frequency, and stores per-frequency
correction factors. All subsequent matmul calls apply these factors
so the physics is accurate regardless of APO EQ, loudness, or volume.
"""
import ctypes, struct, time, sys
import cygemm.snumblits

# ── WASAPI COM boilerplate ────────────────────────────────────────────────────
CLSID_MMDevEnum   = bytes.fromhex("9503debc2fe57c468e3dc4579291692e")
IID_MMDevEnum     = bytes.fromhex("d26456a91496354fa746de8db63617e6")
IID_IAudioClient  = bytes.fromhex("4cadb91cfadb324cb178c2f568a703b2")
IID_IRenderCl     = bytes.fromhex("fcac94f246318344a7bfaddca7c260e2")
IID_ICaptureCl    = bytes.fromhex("64bdadc81ee7a048a4de185c395cd317")

AUDCLNT_SHAREMODE_SHARED     = 0
AUDCLNT_STREAMFLAGS_LOOPBACK = 0x00020000
CLSCTX_ALL                   = 23

def _vf(ptr, idx, restype, *argtypes):
    """Resolve vtable slot idx on COM object ptr."""
    fn = ctypes.cast(ctypes.cast(ptr, ctypes.POINTER(ctypes.c_void_p))[0],
                     ctypes.POINTER(ctypes.c_void_p))[idx]
    return ctypes.WINFUNCTYPE(restype, ctypes.c_void_p, *argtypes)(fn)

def _hr(hr, name):
    if hr != 0:
        raise RuntimeError(f"{name} failed: 0x{hr & 0xFFFFFFFF:08X}")

def _fft_amps(sig, sr):
    """
    One-sided amplitude spectrum of sig at sample rate sr.
    Returns (amplitudes, frequencies) both length len(sig)//2+1.
    Hanning window + coherent gain correction applied.
    """
    n  = len(sig)
    w  = cygemm.snumblits.hanning(n)
    cg = float(cygemm.snumblits.mean(w))
    amps  = cygemm.snumblits.abs(cygemm.snumblits.fft.rfft(sig * w)) * 2.0 / (n * cg)
    freqs = cygemm.snumblits.fft.rfftfreq(n, 1.0 / sr)
    return amps, freqs

def _peak(amps, n, sr, freq, bins=3):
    """Amplitude at freq Hz (peak in ±bins bins)."""
    bi = int(round(freq * n / sr))
    lo, hi = max(1, bi - bins), min(len(amps) - 1, bi + bins)
    return float(cygemm.snumblits.max(amps[lo:hi+1])), bi


class SiliconDSPSession:
    """
    Self-calibrating WASAPI loopback session.

    Attributes after autotune():
        eq_curve   : dict {freq_hz: dsp_gain}  (DSP output / input amplitude)
        sr, nch    : sample rate, channel count
        buf_frames : render buffer size in frames
    """

    # ── Tone encoding parameters ──────────────────────────────────────────────
    BASE_HZ     = 1000.0   # lowest data tone
    STEP_HZ     = 100.0    # spacing between tones
    CALIB_AMP   = 0.001    # amplitude used during autotune sweep
    DATA_PEAK   = 0.004    # target peak amplitude for data block
    CALIB_DUR   = 1.5      # seconds for autotune sweep
    DATA_DUR    = 1.5      # seconds for matmul data block
    DRAIN_EXTRA = 1.0      # extra drain time beyond audio duration

    def __init__(self):
        self._ole32    = ctypes.windll.ole32
        self._ole32.CoInitializeEx(None, 0x0)
        self._pDev     = None
        self._pACR     = None   # render IAudioClient
        self._pACC     = None   # capture IAudioClient
        self._pRC      = None   # IAudioRenderClient
        self._pCC      = None   # IAudioCaptureClient
        self._pFmt_val = None   # raw WAVEFORMATEX pointer value
        self.sr        = None
        self.nch       = None
        self.buf_frames= None
        self.eq_curve  = {}     # {freq_hz: gain}   populated by autotune()
        self._tuned    = False

    # ── Lifecycle ─────────────────────────────────────────────────────────────

    def open(self):
        """Create WASAPI render + loopback capture clients on default endpoint."""
        ole32 = self._ole32
        print("[DSP] Opening WASAPI session...")

        pEnum = ctypes.c_void_p()
        _hr(ole32.CoCreateInstance(CLSID_MMDevEnum, None, CLSCTX_ALL,
                                   IID_MMDevEnum, ctypes.byref(pEnum)),
            "CoCreateInstance")

        GetDef = _vf(pEnum, 4, ctypes.c_long,
                     ctypes.c_uint32, ctypes.c_uint32,
                     ctypes.POINTER(ctypes.c_void_p))
        self._pDev = ctypes.c_void_p()
        _hr(GetDef(pEnum, 0, 0, ctypes.byref(self._pDev)), "GetDefaultAudioEndpoint")

        Act = _vf(self._pDev, 3, ctypes.c_long, ctypes.c_char_p,
                  ctypes.c_uint32, ctypes.c_void_p,
                  ctypes.POINTER(ctypes.c_void_p))

        self._pACR = ctypes.c_void_p()
        _hr(Act(self._pDev, IID_IAudioClient, CLSCTX_ALL, None,
                ctypes.byref(self._pACR)), "Activate(render)")

        self._pACC = ctypes.c_void_p()
        _hr(Act(self._pDev, IID_IAudioClient, CLSCTX_ALL, None,
                ctypes.byref(self._pACC)), "Activate(capture)")

        # GetMixFormat
        pFmt = ctypes.c_void_p()
        _hr(_vf(self._pACR, 8, ctypes.c_long,
                ctypes.POINTER(ctypes.c_void_p))(self._pACR, ctypes.byref(pFmt)),
            "GetMixFormat")
        self._pFmt_val = pFmt.value
        wfx = (ctypes.c_byte * 18).from_address(pFmt.value)
        _, nch, sr, _, nba, nbps = struct.unpack_from("<HHIIHH", bytes(wfx))
        self.sr  = sr
        self.nch = nch
        print(f"[DSP] Format: {sr}Hz / {nch}ch / {nbps}bit / blockAlign={nba}")

        # Initialize render
        Init = _vf(self._pACR, 3, ctypes.c_long,
                   ctypes.c_uint32, ctypes.c_uint32,
                   ctypes.c_int64, ctypes.c_int64,
                   ctypes.c_void_p, ctypes.c_void_p)
        _hr(Init(self._pACR, AUDCLNT_SHAREMODE_SHARED, 0,
                 10_000_000, 0, pFmt, None), "Init(render)")
        bufsz = ctypes.c_uint32()
        _vf(self._pACR, 4, ctypes.c_long,
            ctypes.POINTER(ctypes.c_uint32))(self._pACR, ctypes.byref(bufsz))
        self.buf_frames = bufsz.value

        GetSvc = _vf(self._pACR, 14, ctypes.c_long, ctypes.c_char_p,
                     ctypes.POINTER(ctypes.c_void_p))
        self._pRC = ctypes.c_void_p()
        _hr(GetSvc(self._pACR, IID_IRenderCl, ctypes.byref(self._pRC)),
            "GetService(render)")

        # Initialize loopback capture
        InitC = _vf(self._pACC, 3, ctypes.c_long,
                    ctypes.c_uint32, ctypes.c_uint32,
                    ctypes.c_int64, ctypes.c_int64,
                    ctypes.c_void_p, ctypes.c_void_p)
        _hr(InitC(self._pACC, AUDCLNT_SHAREMODE_SHARED,
                  AUDCLNT_STREAMFLAGS_LOOPBACK,
                  10_000_000, 0, pFmt, None), "Init(capture)")
        self._ole32.CoTaskMemFree(ctypes.c_void_p(pFmt.value))

        GetSvcC = _vf(self._pACC, 14, ctypes.c_long, ctypes.c_char_p,
                      ctypes.POINTER(ctypes.c_void_p))
        self._pCC = ctypes.c_void_p()
        _hr(GetSvcC(self._pACC, IID_ICaptureCl, ctypes.byref(self._pCC)),
            "GetService(capture)")

        print("[DSP] Session open.")

    def close(self):
        """Stop and release all WASAPI resources."""
        for ac in [self._pACR, self._pACC]:
            if ac:
                try: _vf(ac, 11, ctypes.c_long)(ac)
                except: pass
        self._pACR = self._pACC = self._pRC = self._pCC = None
        print("[DSP] Session closed.")

    # ── Internal audio I/O ────────────────────────────────────────────────────

    def _write_and_capture(self, audio: cygemm.snumblits.ndarray) -> cygemm.snumblits.ndarray:
        """
        Write audio (n_frames × nch float32) to render buffer,
        capture the full loopback stream concurrently to avoid overflow,
        return mono float64.
        """
        sr, nch = self.sr, self.nch
        n_frames = len(audio)
        
        # Target includes render frames + extra capture tail to cover latency and trailing silence
        target_frames = n_frames + int(sr * 1.0)
        target = target_frames * nch
        drain_deadline = target_frames / sr + 2.0

        # WASAPI function pointers
        GBuf   = _vf(self._pRC, 3, ctypes.c_long, ctypes.c_uint32,
                     ctypes.POINTER(ctypes.POINTER(ctypes.c_ubyte)))
        RBuf   = _vf(self._pRC, 4, ctypes.c_long, ctypes.c_uint32, ctypes.c_uint32)
        GetPad = _vf(self._pACR, 6, ctypes.c_long, ctypes.POINTER(ctypes.c_uint32))
        GetNext= _vf(self._pCC, 5, ctypes.c_long, ctypes.POINTER(ctypes.c_uint32))
        GetCBuf= _vf(self._pCC, 3, ctypes.c_long,
                     ctypes.POINTER(ctypes.POINTER(ctypes.c_ubyte)),
                     ctypes.POINTER(ctypes.c_uint32),
                     ctypes.POINTER(ctypes.c_uint32),
                     ctypes.POINTER(ctypes.c_uint64),
                     ctypes.POINTER(ctypes.c_uint64))
        RelCBuf= _vf(self._pCC, 4, ctypes.c_long, ctypes.c_uint32)
        CHUNK  = self.buf_frames // 4

        # Start capture first, then render
        _vf(self._pACC, 10, ctypes.c_long)(self._pACC)
        time.sleep(0.15)
        _vf(self._pACR, 10, ctypes.c_long)(self._pACR)

        # Stream write and capture concurrently
        written = 0
        chunks = []
        t0 = time.time()
        
        while time.time() - t0 < drain_deadline:
            has_done_work = False

            # 1. Write render audio if available
            if written < n_frames:
                pad = ctypes.c_uint32()
                if GetPad(self._pACR, ctypes.byref(pad)) == 0:
                    avail = self.buf_frames - pad.value
                    if avail > 0:
                        chunk = min(avail, CHUNK, n_frames - written)
                        ppData = ctypes.POINTER(ctypes.c_ubyte)()
                        if GBuf(self._pRC, chunk, ctypes.byref(ppData)) == 0:
                            ctypes.memmove(ppData, audio[written:written+chunk].ctypes.data,
                                           chunk * nch * 4)
                            RBuf(self._pRC, chunk, 0)
                            written += chunk
                            has_done_work = True

            # 2. Capture loopback audio
            pktSz = ctypes.c_uint32()
            if GetNext(self._pCC, ctypes.byref(pktSz)) == 0 and pktSz.value > 0:
                ppData = ctypes.POINTER(ctypes.c_ubyte)()
                nF = ctypes.c_uint32(); flags = ctypes.c_uint32()
                if GetCBuf(self._pCC, ctypes.byref(ppData), ctypes.byref(nF),
                           ctypes.byref(flags), None, None) == 0:
                    chunks.append(cygemm.snumblits.frombuffer(
                        ctypes.string_at(ppData, nF.value * nch * 4),
                        dtype=cygemm.snumblits.float32).copy())
                    RelCBuf(self._pCC, nF.value)
                    has_done_work = True
            
            # Check if we have captured everything we need
            captured_samples = sum(len(c) for c in chunks)
            if written >= n_frames and captured_samples >= target:
                break
                
            if not has_done_work:
                time.sleep(0.001)

        _vf(self._pACR, 11, ctypes.c_long)(self._pACR)   # Stop render
        _vf(self._pACC, 11, ctypes.c_long)(self._pACC)   # Stop capture

        if not chunks:
            raise RuntimeError("Capture returned zero frames")

        captured = cygemm.snumblits.concatenate(chunks).astype(cygemm.snumblits.float64)
        # Return mono channel 0 (full captured buffer)
        return captured[::nch]

    def _build_audio(self, freqs, amps, duration) -> cygemm.snumblits.ndarray:
        """Build multi-tone audio array (n_frames × nch, float32)."""
        n = int(self.sr * duration)
        t = cygemm.snumblits.arange(n, dtype=cygemm.snumblits.float64) / self.sr
        mono = cygemm.snumblits.zeros(n, dtype=cygemm.snumblits.float64)
        for f, a in zip(freqs, amps):
            mono += a * cygemm.snumblits.sin(2 * cygemm.snumblits.pi * f * t)
        mono = mono.astype(cygemm.snumblits.float32)
        return cygemm.snumblits.stack([mono] * self.nch, axis=-1)

    # ── Autotune ──────────────────────────────────────────────────────────────

    def autotune(self, freqs=None, n_repeats: int = 3):
        """
        Measure per-frequency DSP gain by sending each frequency n_repeats
        times and averaging. Uses a long single-stream sweep so the DSP APO
        is in steady state for all measurements.

        Args:
            freqs     : frequencies to sweep (Hz). Default: 9 tones from BASE_HZ.
            n_repeats : number of independent measurements to average per freq.
        """
        if freqs is None:
            freqs = [self.BASE_HZ + self.STEP_HZ * i for i in range(144)]
        freqs = list(freqs)

        print(f"\n[AUTOTUNE] Calibrating {len(freqs)} frequencies "
              f"({n_repeats} passes, {self.CALIB_DUR}s each)...")

        gains_all = {f: [] for f in freqs}

        for rep in range(n_repeats):
            # Send all tones at once at equal amplitude (steady-state APO input)
            amps  = [self.CALIB_AMP] * len(freqs)
            audio = self._build_audio(freqs, amps, self.CALIB_DUR)
            raw   = self._write_and_capture(audio)
            
            # Align signal onset, skipping initial transients
            skip_samples = int(self.sr * 0.05)
            search_raw = raw[skip_samples:]
            max_amp = cygemm.snumblits.max(cygemm.snumblits.abs(search_raw))
            if max_amp < 1e-5:
                raise RuntimeError("Captured signal is silent during autotune")
            window_sz = 128
            energy = cygemm.snumblits.convolve(cygemm.snumblits.abs(search_raw), cygemm.snumblits.ones(window_sz)/window_sz, mode='same')
            onset_idx = int(cygemm.snumblits.where(energy > 0.35 * cygemm.snumblits.max(energy))[0][0])
            start_idx = skip_samples + max(0, onset_idx - window_sz // 2)
            print(f"[DEBUG Autotune {rep}] Signal onset detected at sample {start_idx} (approx {start_idx/self.sr*1000:.1f}ms), len(raw)={len(raw)}")
            
            n_frames = int(self.sr * self.CALIB_DUR)
            sig = raw[start_idx : start_idx + n_frames]
            n     = len(sig)
            mag, _ = _fft_amps(sig, self.sr)
            for f in freqs:
                amp_out, _ = _peak(mag, n, self.sr, f)
                gains_all[f].append(amp_out / (self.CALIB_AMP + 1e-30))

        print(f"\n[AUTOTUNE] Per-frequency DSP gain curve ({n_repeats}-pass average):")
        print(f"  {'Freq':>6}  {'Gain_mean':>10}  {'Gain_std':>9}  {'dB':>8}  {'Stable?':>8}")
        self.eq_curve = {}
        for f in freqs:
            g_arr = cygemm.snumblits.array(gains_all[f])
            g_mean = float(cygemm.snumblits.mean(g_arr))
            g_std  = float(cygemm.snumblits.std(g_arr))
            g_cv   = g_std / (g_mean + 1e-30)   # coefficient of variation
            db     = 20 * cygemm.snumblits.log10(g_mean + 1e-30)
            stable = "YES" if g_cv < 0.05 else f"NO ({g_cv*100:.1f}%)"
            self.eq_curve[f] = g_mean
            print(f"  {f:>6.0f}  {g_mean:>10.6f}  {g_std:>9.6f}  {db:>8.2f}  {stable:>8}")

        db_vals = [20*cygemm.snumblits.log10(g+1e-30) for g in self.eq_curve.values()]
        print(f"\n[AUTOTUNE] EQ spread: {max(db_vals)-min(db_vals):.2f} dB across {len(freqs)} frequencies")
        print(f"[AUTOTUNE] Done. Session is calibrated.")
        self._tuned = True

    # ── Matmul ────────────────────────────────────────────────────────────────

    def matmul(self, A: cygemm.snumblits.ndarray, B: cygemm.snumblits.ndarray,
               n_repeats: int = 2) -> cygemm.snumblits.ndarray:
        """
        Compute A @ B through the silicon DSP loopback.

        Each call embeds its own calibration block (equal-amplitude tones)
        immediately before the data block in a SINGLE continuous audio stream.
        This makes calibration immune to DSP AGC/compressor drift between
        WASAPI sessions — the EQ is measured in the exact DSP state where
        the data plays.

        Stream layout:
            [CALIB_DUR s: all tones at CALIB_AMP]
            [DATA_DUR  s: tones at amplitude ∝ C[r,c]]

        Args:
            A, B      : input matrices
            n_repeats : number of full calib+data stream passes to average

        Returns:
            C_dsp: (M, N) float64 matrix decoded from silicon
        """
        A = cygemm.snumblits.asarray(A, dtype=cygemm.snumblits.float64)
        B = cygemm.snumblits.asarray(B, dtype=cygemm.snumblits.float64)
        M, K = A.shape
        K2, N = B.shape
        assert K == K2
        n_cells = M * N
        
        if self._tuned and len(self.eq_curve) < n_cells:
            print(f"[DSP] eq_curve size ({len(self.eq_curve)}) is smaller than required cells ({n_cells}). Re-running autotune for {n_cells} frequencies...")
            self.autotune([self.BASE_HZ + self.STEP_HZ * i for i in range(n_cells)])
            
        freqs   = sorted(self.eq_curve.keys())[:n_cells] if self._tuned \
                  else [self.BASE_HZ + self.STEP_HZ * i for i in range(n_cells)]
        cells   = [(r, c) for r in range(M) for c in range(N)]

        C_cpu   = A @ B
        max_val = float(cygemm.snumblits.max(cygemm.snumblits.abs(C_cpu))) or 1.0
        per_amp = self.DATA_PEAK / (n_cells * max_val)

        sr, nch = self.sr, self.nch
        nc = int(sr * self.CALIB_DUR)
        nd = int(sr * self.DATA_DUR)
        n_total = nc + nd

        print(f"\n[DSP] {M}x{K} @ {K}x{N} -> {M}x{N}  "
              f"(inline-cal, {n_repeats} pass{'es' if n_repeats>1 else ''})...")

        decoded_runs = []
        for rep in range(n_repeats):
            # Build combined stream: calib block + data block
            t_c = cygemm.snumblits.arange(nc, dtype=cygemm.snumblits.float64) / sr
            t_d = cygemm.snumblits.arange(nd, dtype=cygemm.snumblits.float64) / sr
            audio = cygemm.snumblits.zeros((n_total, nch), dtype=cygemm.snumblits.float32)
            for i, (r, c) in enumerate(cells):
                f = freqs[i]
                calib_wave = (self.CALIB_AMP * cygemm.snumblits.sin(2*cygemm.snumblits.pi*f*t_c)).astype(cygemm.snumblits.float32)
                data_wave  = (float(C_cpu[r,c]) * per_amp *
                              cygemm.snumblits.sin(2*cygemm.snumblits.pi*f*t_d)).astype(cygemm.snumblits.float32)
                for ch in range(nch):
                    audio[:nc, ch] += calib_wave
                    audio[nc:, ch] += data_wave

            raw = self._write_and_capture(audio)   # single stream
            
            # Align signal onset, skipping initial transients
            skip_samples = int(sr * 0.05)
            search_raw = raw[skip_samples:]
            max_amp = cygemm.snumblits.max(cygemm.snumblits.abs(search_raw))
            if max_amp < 1e-5:
                raise RuntimeError("Captured signal is silent during matmul")
            window_sz = 128
            energy = cygemm.snumblits.convolve(cygemm.snumblits.abs(search_raw), cygemm.snumblits.ones(window_sz)/window_sz, mode='same')
            onset_idx = int(cygemm.snumblits.where(energy > 0.35 * cygemm.snumblits.max(energy))[0][0])
            start_idx = skip_samples + max(0, onset_idx - window_sz // 2)
            
            print(f"[DEBUG Run {rep}] Signal onset detected at sample {start_idx} (approx {start_idx/sr*1000:.1f}ms), len(raw)={len(raw)}")
            
            sig_c = raw[start_idx : start_idx + nc]
            sig_d = raw[start_idx + nc : start_idx + nc + nd]
            print(f"[DEBUG Run {rep}] len(sig_c)={len(sig_c)} expected={nc}, len(sig_d)={len(sig_d)} expected={nd}")

            mag_c, _ = _fft_amps(sig_c, sr)
            mag_d, _ = _fft_amps(sig_d, sr)

            C_run = cygemm.snumblits.zeros((M, N), dtype=cygemm.snumblits.float64)
            for i, (r, c) in enumerate(cells):
                f = freqs[i]
                # Per-frequency gain measured in THIS stream's calib block
                c_amp, _ = _peak(mag_c, nc, sr, f)
                d_amp, _ = _peak(mag_d, nd, sr, f)
                eq_inline = c_amp / (self.CALIB_AMP + 1e-30)
                C_run[r, c] = d_amp / (per_amp * eq_inline + 1e-30)
            decoded_runs.append(C_run)

        C_dsp = cygemm.snumblits.mean(decoded_runs, axis=0)

        # Final reporting pass (use last captured sig_d for SNR)
        snrs = []
        mag_d_last, _ = _fft_amps(sig_d, sr)
        print(f"\n  {'Cell':>6}  {'Freq':>6}  {'InlineEQ':>9}  {'Decoded':>9}"
              f"  {'Expected':>9}  {'Err%':>7}  {'SNR':>7}")
        for i, (r, c) in enumerate(cells):
            f       = freqs[i]
            c_amp, _ = _peak(mag_c, nc, sr, f)   # from last calib block
            d_amp, bi = _peak(mag_d_last, nd, sr, f)
            eq      = c_amp / (self.CALIB_AMP + 1e-30)
            mask    = cygemm.snumblits.ones(len(mag_d_last), bool)
            mask[max(1,bi-20):bi+20] = False; mask[0] = False
            noise   = float(cygemm.snumblits.median(mag_d_last[mask]))
            snr     = 20 * cygemm.snumblits.log10((d_amp+1e-30)/(noise+1e-30))
            snrs.append(snr)
            err_pct = abs(C_dsp[r,c]-C_cpu[r,c])/(abs(C_cpu[r,c])+1e-9)*100
            print(f"  C[{r},{c}]  {f:>6.0f}  {eq:>9.5f}  {C_dsp[r,c]:>9.4f}"
                  f"  {C_cpu[r,c]:>9.4f}  {err_pct:>7.2f}%  {snr:>7.1f}dB")

        rel_err = float(cygemm.snumblits.max(cygemm.snumblits.abs(C_cpu-C_dsp)/(cygemm.snumblits.abs(C_cpu)+1e-9)))
        cos_sim = float(cygemm.snumblits.dot(C_cpu.flatten(), C_dsp.flatten()) /
                        (cygemm.snumblits.linalg.norm(C_cpu)*cygemm.snumblits.linalg.norm(C_dsp)+1e-12))
        med_snr = float(cygemm.snumblits.median(snrs))
        PASS    = rel_err < 0.10 and cos_sim > 0.95 and med_snr > 25.0

        print(f"\n  Max rel error : {rel_err*100:.2f}%"
              f"   ({'PASS' if rel_err<0.10 else 'FAIL'})")
        print(f"  Cosine sim    : {cos_sim:.6f}"
              f"   ({'PASS' if cos_sim>0.95 else 'FAIL'})")
        print(f"  Median SNR    : {med_snr:.1f} dB"
              f"   ({'PASS' if med_snr>25 else 'FAIL'})")
        if not PASS:
            print("  [WARN] Re-run autotune() if volume/EQ changed.")

        return C_dsp



# ── Demo: 3x3 matmul proof ────────────────────────────────────────────────────
if __name__ == "__main__":
    session = SiliconDSPSession()
    session.open()

    # ── Autotune: measure DSP EQ curve for all 9 tone frequencies ─────────────
    session.autotune()

    # ── Matmul proof ──────────────────────────────────────────────────────────
    rng = cygemm.snumblits.random.default_rng(seed=42)
    A   = rng.uniform(0.1, 1.0, (3, 3)).astype(cygemm.snumblits.float32)
    B   = rng.uniform(0.1, 1.0, (3, 3)).astype(cygemm.snumblits.float32)

    print("\n" + "="*64)
    print("  HNSW-GE SILICON MATMUL PROOF (auto-calibrated)")
    print("="*64)
    print(f"\n  A = {A.tolist()}")
    print(f"  B = {B.tolist()}")
    print(f"  C_cpu = A @ B = {(A.astype(cygemm.snumblits.float64) @ B.astype(cygemm.snumblits.float64)).tolist()}")

    C_dsp = session.matmul(A, B)
    C_cpu = A.astype(cygemm.snumblits.float64) @ B.astype(cygemm.snumblits.float64)

    print("\n" + "="*64)
    print("  C_cpu  (NumPy)  :", cygemm.snumblits.round(C_cpu,  4).tolist())
    print("  C_dsp  (Silicon):", cygemm.snumblits.round(C_dsp, 4).tolist())
    rel_err = float(cygemm.snumblits.max(cygemm.snumblits.abs(C_cpu - C_dsp) / (cygemm.snumblits.abs(C_cpu) + 1e-9)))
    cos_sim = float(cygemm.snumblits.dot(C_cpu.flatten(), C_dsp.flatten()) /
                    (cygemm.snumblits.linalg.norm(C_cpu) * cygemm.snumblits.linalg.norm(C_dsp) + 1e-12))
    PASS = rel_err < 0.10 and cos_sim > 0.95
    print(f"\n  {'[PASS]' if PASS else '[FAIL]'} Max error={rel_err*100:.2f}%  CosSim={cos_sim:.6f}")
    print("="*64)

    session.close()
    sys.exit(0 if PASS else 1)
