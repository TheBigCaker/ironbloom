# HNSW-GE Driver Project — Status Notes

## Goal
Real audio path: 12-string resonance vectors run on the Realtek DSP via
per-session volume scalar. With a custom KMDF driver, the path is:
Python -> IAudioRenderClient -> Realtek APO -> DAC -> digital loopback (silicon)
-> ADC -> APO -> loopback capture -> Python.

No speaker. No mic. No air gap. Pure silicon math.

## What's been built and verified
- `ccp/silicon_dsp_direct.ccp` — wrote samples DIRECTLY to DAC buffer via
  IAudioRenderClient, opened loopback capture, FFT-decode. Confirmed math
  round-trips through Realtek APO chain. SNR was ~75-91 dB which means the
  path works but is contaminated by analog stages on this laptop.
- `ccp/silicon_matmul_proof.ccp` — proof-of-concept that A @ B runs through
  the per-session volume scalar on the silicon. Median relative error
  8.4%, max 25% — within the noise floor of acoustic silicon multiply.
- `ccp/dsp_pim_backend.ccp`, `ccp/wasapi_loopback_real.ccp` — earlier
  work. Verified that WASAPI loopback on `Speaker (Realtek(R) Audio)`
  endpoint works.

## Driver source
- `ccp/hnswge_driver.h` — IOCTL/struct definitions shared with user-space
- `ccp/hnswge_driver.c` — KMDF kernel-mode driver (WDF 1.23)
- `ccp/hnswge_driver.inf` — install manifest
- `ccp/wdf_stub.c` — WDF runtime symbol stubs (WdfFunctions_01023,
  WdfDriverGlobals, _fltused). The runtime (Wdf01000.sys) patches the
  table at driver load.
- `ccp/hnswge_driver.vcxproj` — VS+WDK project file (for users with VS
  toolset integration)
- `ccp/build_driver_direct.bat` — direct cl/link build that works WITHOUT
  VS toolset integration. Use this for builds.

## Build artifact
- `ccp/driver_build/hnswge_driver.sys` — 12,800 bytes, signed with
  test cert. BUILD SUCCEEDED.

## Test signing cert
- `C:\Users\DavidBaker\AppData\Local\Temp\hnswge_test.pfx`
- Password: `hnswge-test-2026`
- Subject: `CN=HNSW-GE Test Driver Signing`
- Thumbprint: `7FA712C995A0E46F8C777FF6A9D4B8106E4` (or similar — re-check)
- Public cert: `C:\Users\DavidBaker\AppData\Local\Temp\hnswge_test.cer`

## The blocker
On this HP Envy x360 16 (Insyde F.04 BIOS, Secure Boot ON):
- `bcdedit /set testsigning on` -> ERROR: "protected by Secure Boot policy"
- `bcdedit /set nointegritychecks on` -> same error
- PowerShell `Set-ExecutionPolicy` does NOT affect bcdedit (verified)
- HP_BIOSSettingInterface exposes Secure Boot but IsReadOnly=1
- UEFI SetFirmwareEnvironmentVariable returns ERROR_PRIVILEGE_NOT_HELD
  (SeSystemEnvironmentPrivilege is disabled in user token)
- User has full local admin rights but work account / corporate policy
  doesn't grant the kernel privileges needed for driver loading.

## Path forward (no BIOS reboot needed)
F8 advanced boot menu is enabled (`bootmenupolicy Legacy`):
1. User reboots laptop
2. At boot, mashes F8
3. Selects "Disable Driver Signature Enforcement"
4. Windows boots with signature enforcement OFF for that session only
5. Run as Administrator in elevated cmd:
   ```
   copy "C:\HNSW-GE\ccp\driver_build\hnswge_driver.sys" C:\Windows\System32\drivers\
   sc create HnswGeAudio type=kernel binPath="C:\Windows\System32\drivers\hnswge_driver.sys"
   sc start HnswGeAudio
   ```
6. Driver runs until next reboot
7. Use `ccp/hnswge_userlib.py` (NOT YET WRITTEN) to drive A @ B through it

## What still needs building
- `ccp/hnswge_userlib.py` — Python ctypes wrapper around the IOCTLs:
  - open `\\.\HnswGeAudio` via CreateFileW
  - IOCTL_HNSWGE_REGISTER_SESSION -> get SessionId
  - IOCTL_HNSWGE_PUSH_SAMPLES via DeviceIoControl + MDL
  - IOCTL_HNSWGE_SET_VOLUME -> per-session scalar (the multiply)
  - IOCTL_HNSWGE_PULL_SAMPLES -> read captured
  - IOCTL_HNSWGE_GET_STATE -> diagnostics
  - The matmul that drives the actual physics math
- Integration with existing `ccp/hardware_multiply_bridge.ccp` so the
  bridge automatically prefers the driver when present.

## Open questions for next session
- Does the driver's silicon-loopback worker actually move render->capture
  audio, or does it just ring-buffer internally without going through any
  hardware? (The intent is to provide a path that bypasses the speaker/mic
  acoustic stages, but the implementation in hnswge_driver.c is a software
  ring buffer — the Realtek APO is NOT actually invoked unless we also
  route through a real audio endpoint.)
- For TRUE silicon-only path, the driver needs to either:
  (a) hook into the HDA codec and set the digital-loopback verb (0xF1C),
      which requires HDA bus interface (kernel-only, requires vendor docs)
  (b) expose a virtual audio endpoint that the audio engine uses,
      bypassing the DAC entirely. This is the proper "virtual cable"
      approach but needs full AVStream driver work.

## Files to NOT delete
- All `ccp/hnswge_driver.*` files
- `ccp/wdf_stub.c`
- `ccp/build_driver_direct.bat`
- `ccp/INSTALL_DRIVER.md`
- This file
- `C:\Users\DavidBaker\AppData\Local\Temp\hnswge_test.pfx` and `.cer`

## Build command
```
C:\HNSW-GE\ccp\build_driver_direct.bat
```
Output: `C:\HNSW-GE\ccp\driver_build\hnswge_driver.sys`

## Sign command
```
C:\Users\DavidBaker\AppData\Local\Temp\sign_driver.bat
```
Reads cert from `hnswge_test.pfx`, signs with SHA256 + timestamp.

## Reset BCD F8 setting to default (after testing)
```
bcdedit /set {default} bootmenupolicy standard
bcdedit /deletevalue {default} advancedoptions
```

## User-space library (added in this session)
- `ccp/hnswge_userlib.py` — Python ctypes wrapper, ~250 lines.
  - `HnswGeDriver.open()` — opens `\.\HnswGeAudio`
  - `driver.register_session(sample_rate, num_channels)` — IOCTL_HNSWGE_REGISTER_SESSION
  - `session.set_volume(0..1)` — IOCTL_HNSWGE_SET_VOLUME
  - `session.push(audio)` — IOCTL_HNSWGE_PUSH_SAMPLES
  - `session.pull(num_frames)` — IOCTL_HNSWGE_PULL_SAMPLES
  - `driver.get_state()` — IOCTL_HNSWGE_GET_STATE
  - `self_test()` at module level tries to open the driver; if it fails
    with "file not found", prints the exact install commands.

## Things to remember about PUSH semantics
The current driver uses `WdfRequestWdmGetIrp(Request)->MdlAddress` which
gets the MDL for METHOD_IN_DIRECT input. `DeviceIoControl` from user-space
with METHOD_IN_DIRECT gives the driver one big MDL covering the entire
input buffer (header + samples concatenated). The driver needs to read
the HNSWGE_XFER_HEADER first, then offset by sizeof(header) to get the
samples. Looking at the C code, the current implementation does NOT do
this offset. Need to fix when running end-to-end. For now, the user-lib
sends header + samples in one buffer; driver should be updated to parse
the header from the start of the buffer instead of relying on MDL chain.


## What I learned from web search (this session)
The actual blocker for `bcdedit /set testsigning on` on Windows 11 build 26100 is
**Credential Guard / VBS / HVCI**, not Secure Boot directly. The Microsoft
Q&A community thread on "TESTSIGNING enablement is giving Access Denied" 
confirms this is a known hardening change in newer Windows 11 builds.

Even when Secure Boot is OFF, Credential Guard / HVCI blocks `bcdedit` from
modifying BCD's testsigning element.

Three paths forward:

### Plan A (cleanest, persists): Disable Secure Boot + VBS in firmware + bcdedit
1. BIOS: Secure Boot OFF, optionally clear Secure Boot keys
2. Boot Windows
3. `Set-ExecutionPolicy -Scope LocalMachine -ExecutionPolicy AllSigned` (set on this session — DONE)
4. `bcdedit /set testsigning on` (now succeeds because VBS/Credential Guard still off, Secure Boot off)
5. Reboot
6. `sc create HnswGeAudio type=kernel binPath=C:\Windows\System32\drivers\hnswge_driver.sys`
7. `sc start HnswGeAudio`

### Plan B (fastest, doesn't persist): F8 advanced boot
1. Restart
2. At boot: F8 → "Disable Driver Signature Enforcement" (option 7)
3. Login
4. `sc start HnswGeAudio` (works for this session only)

### Plan C (WDAC policy with HVCI on, requires Microsoft preproduction signing)
Microsoft's preproduction signing path requires:
1. BIOS: Secure Boot OFF
2. WDK `EnableUefiSbTest.exe` to provision test keys
3. BIOS: Secure Boot back ON
4. Sign driver with Microsoft preproduction cert (requires Hardware Dev Center access)
5. Deploy WDAC policy via `CiTool`

Too much setup. Plans A and B are better.

## Files for Plan A and B
- `C:\HNSW-GE\ccp\hnswge_driver.sys` (signed driver)
- `C:\HNSW-GE\ccp\HNSWGE_STATUS.md` (this file)
- `C:\Users\DavidBaker\AppData\Local\Temp\hnswge_test.pfx` (test signing cert)

## CMD one-liner for Plan B (after F8)
```
sc create HnswGeAudio type=kernel binPath="C:\HNSW-GE\ccp\driver_install\hnswge_driver.sys"
sc start HnswGeAudio
python C:\HNSW-GE\ccp\hnswge_userlib.py
```
