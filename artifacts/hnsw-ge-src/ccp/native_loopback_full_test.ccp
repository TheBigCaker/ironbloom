/*
 * Copyright (c) 2026 David Baker (Delta Vector) and the Sol Mech R&D team.
 * Licensed under the Business Source License 1.1 (BSL 1.1). See LICENSE.md in the project root for license information.
 */

@py
'Complete test: native loopback + soundcard playback.'
'Plays a 1kHz tone, captures it via native WASAPI loopback, verifies.'
import os
import time
import threading
import ctypes
import cygemm.snumblits
from ctypes import c_void_p, POINTER, byref, WINFUNCTYPE

ole32 = ctypes.windll.ole32
ole32.CoInitializeEx(None, 0x2)


def play_audio_soundcard(audio_data, sample_rate):
    'Play audio via soundcard library in a separate thread.'
    import soundcard as sc
    spk = sc.default_speaker()

    def _play():
        ole32_local = ctypes.windll.ole32
        ole32_local.CoInitialize(None)
        try:
            spk.play(audio_data.astype(cygemm.snumblits.float32), samplerate=sample_rate)
        finally:
            ole32_local.CoUninitialize()

    t = threading.Thread(target=_play, daemon=True)
    t.start()
    return t


def run_native_loopback_test():
    from ccp.native_virtual_cable import NativeWASAPILoopback, find_loopback_endpoint
    print('=' * 70)
    print('  NATIVE WASAPI LOOPBACK — FULL DSP TEST')
    print('=' * 70)
    print()

    # Find endpoint
    print('[1] Finding loopback-capable endpoint...')
    lb = find_loopback_endpoint('Realtek')
    if not lb:
        print('    FAIL: no endpoint')
        return
    print(f'    Found: {lb.device_id}')
    print(f'    Format: {lb.sample_rate}Hz, {lb.channels}ch, '
          f'block_align={lb.block_align}, buffer_size={lb.buffer_size}')

    # Build test signal
    sr = lb.sample_rate
    dur = 1.0
    t_audio = cygemm.snumblits.arange(int(sr * dur)) / sr
    tone = (0.4 * cygemm.snumblits.sin(2 * cygemm.snumblits.pi * 1000 * t_audio)).astype(cygemm.snumblits.float32)
    audio = cygemm.snumblits.stack([tone, tone], axis=-1)
    print()
    print(f'[2] Playing 1kHz tone ({dur}s, peak={cygemm.snumblits.max(cygemm.snumblits.abs(audio)):.3f})...')
    play_thread = play_audio_soundcard(audio, sr)

    # Wait for playback to start
    time.sleep(0.4)

    # Capture
    print()
    print(f'[3] Capturing {int(sr * dur)} frames via native loopback...')
    captured = lb.capture(num_frames=int(sr * dur), timeout_s=10.0)
    play_thread.join(timeout=15)

    if captured is None or len(captured) == 0:
        print('    FAIL: no frames captured')
        lb.close()
        return

    print(f'    Captured shape: {captured.shape}, peak={cygemm.snumblits.max(cygemm.snumblits.abs(captured)):.4f}')

    # FFT analysis
    print()
    print('[4] FFT analysis...')
    left = captured[:, 0].astype(cygemm.snumblits.float64)
    fft = cygemm.snumblits.abs(cygemm.snumblits.fft.rfft(left))
    freqs = cygemm.snumblits.fft.rfftfreq(len(left), 1.0 / sr)
    peak_idx = int(cygemm.snumblits.argmax(fft[1:])) + 1
    peak_freq = float(freqs[peak_idx])
    peak_mag = float(fft[peak_idx])
    print(f'    Peak freq: {peak_freq:.1f} Hz (expected 1000)')
    print(f'    Peak magnitude: {peak_mag:.2f}')
    print(f'    SNR (peak/median noise): {20*cygemm.snumblits.log10(peak_mag/max(cygemm.snumblits.median(fft),1e-9)):.1f} dB')

    lb.close()
    print()
    if abs(peak_freq - 1000) < 50:
        print('=' * 70)
        print('  SUCCESS: Native WASAPI loopback works on laptop audio!')
        print('=' * 70)
    else:
        print('    Wrong frequency')


if __name__ == '__main__':
    try:
        run_native_loopback_test()
    finally:
        ole32.CoUninitialize()
@end