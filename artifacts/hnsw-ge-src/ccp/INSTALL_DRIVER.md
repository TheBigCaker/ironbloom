# HNSW-GE Driver — Install Guide

## What was built
- **Driver binary**: `C:\HNSW-GE\ccp\driver_build\hnswge_driver.sys` (12,800 bytes)
- **Stub library**: `C:\HNSW-GE\ccp\wdf_stub.c` + compiled `wdf_stub.obj`
- **Headers**: `C:\HNSW-GE\ccp\hnswge_driver.h` (shared with user-space)
- **INF**: `C:\HNSW-GE\ccp\hnswge_driver.inf` (install manifest)
- **Build script**: `C:\HNSW-GE\ccp\build_driver_direct.bat` (no VS toolset required)
- **Test signing cert**: `C:\Users\DavidBaker\AppData\Local\Temp\hnswge_test.pfx` (password: `hnswge-test-2026`)
- **Public cert (for trusted root)**: `C:\Users\DavidBaker\AppData\Local\Temp\hnswge_test.cer`

## Driver is signed
`signtool verify /pa` passes the embedded signature check. The "root not trusted" warning is normal — the cert just needs to be added to the trusted root store.

## To install (one-time setup)
Secure Boot is currently ON, which blocks `bcdedit /set testsigning on`. To enable test signing:

1. **Reboot into BIOS** (press F10/Del at boot on most machines)
2. **Disable Secure Boot** in Security / Boot settings
3. **Boot back into Windows** as Administrator
4. **Run in elevated Command Prompt**:
   ```
   bcdedit /set testsigning on
   bcdedit /set nointegritychecks on
   shutdown /r /t 0
   ```
   Windows will boot into test-signing mode (you'll see a watermark at the bottom right).

5. **Install the test signing cert into Trusted Root CAs**:
   ```
   certutil -addstore -f -user Root "C:\Users\DavidBaker\AppData\Local\Temp\hnswge_test.cer"
   ```
   (Or run `certmgr.msc`, import to "Trusted Root Certification Authorities".)

6. **Install the driver** (as Administrator):
   ```
   copy "C:\HNSW-GE\ccp\driver_build\hnswge_driver.sys" C:\Windows\System32\drivers\
   sc create HnswGeAudio type=kernel binPath="C:\Windows\System32\drivers\hnswge_driver.sys"
   sc start HnswGeAudio
   ```

7. **Verify loaded**:
   ```
   sc query HnswGeAudio
   ```
   Expected: `STATE: RUNNING`

## To use from Python
Once the driver is running, the user-space side opens `\\.\HnswGeAudio` and uses IOCTLs:
- `IOCTL_HNSWGE_REGISTER_SESSION` (0x222000) — create a session, get a SessionId
- `IOCTL_HNSWGE_PUSH_SAMPLES` (0x222004) — write audio samples via MDL
- `IOCTL_HNSWGE_SET_VOLUME` (0x222006) — set per-session scalar (the multiply)
- `IOCTL_HNSWGE_PULL_SAMPLES` (0x222008) — read captured samples
- `IOCTL_HNSWGE_GET_STATE` (0x22200C) — diagnostics

## To remove
```
sc stop HnswGeAudio
sc delete HnswGeAudio
```

## To re-enable Secure Boot
After testing, in BIOS: re-enable Secure Boot. The test-signed driver won't load with Secure Boot on.

## To rebuild from source
```
C:\HNSW-GE\ccp\build_driver_direct.bat
```
Builds `hnswge_driver.sys` directly using cl.exe + link.exe with the WDK include/lib paths. Does NOT require the Visual Studio WindowsKernelModeDriver10.0 platform toolset (which is missing on this VS install).
