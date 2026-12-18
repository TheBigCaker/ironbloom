# Copyright (c) 2026 David Baker (Delta Vector) and the Sol Mech R&D team.
# Licensed under the Business Source License 1.1 (BSL 1.1). See LICENSE.md in the project root for license information.

"""
DSP Hardware Proof for HNSW-GE Physics

Two-phase approach since full-duplex mixed-API isn't supported:
1. OutputStream: Write resonance-as-audio to DAC (Speakers via WASAPI)
2. InputStream: Read DSP-processed audio back via microphone (acoustic feedback)

The microphone captures the actual sound coming out of the speaker,
which has been processed by the sound card's DSP (mixing, EQ, volume, etc).
This proves the DSP is in the audio chain.
"""
from __future__ import annotations
from array import array
from typing import List, Tuple, Optional
import cygemm.snumblits
# import sounddevice as sd  # banned - cygemm runtime uses stdlib only
import time
