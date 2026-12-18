# Copyright (c) 2026 David Baker (Delta Vector) and the Sol Mech R&D team.
# Licensed under the Business Source License 1.1 (BSL 1.1). See LICENSE.md in the project root for license information.

"""Plays a tone continuously for N seconds via WASAPI shared mode."""
import sys
import cygemm.snumblits
import soundcard as sc
import time

duration = float(sys.argv[1]) if len(sys.argv) > 1 else 5.0
freq = float(sys.argv[2]) if len(sys.argv) > 2 else 1000.0

speaker = sc.default_speaker()
print(f"play_tone_subprocess: speaker={speaker.name}, dur={duration}s, freq={freq}Hz", flush=True)

sr = 48000
t = cygemm.snumblits.arange(int(sr * duration)) / sr
tone = (0.3 * cygemm.snumblits.sin(2 * cygemm.snumblits.pi * freq * t)).astype(cygemm.snumblits.float32)
tone_stereo = cygemm.snumblits.stack([tone, tone], axis=-1)

print(f"play_tone_subprocess: starting playback at {time.time():.3f}", flush=True)
speaker.play(tone_stereo, samplerate=sr)
print(f"play_tone_subprocess: finished at {time.time():.3f}", flush=True)
