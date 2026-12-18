# Copyright (c) 2026 David Baker (Delta Vector) and the Sol Mech R&D team.
# Licensed under the Business Source License 1.1 (BSL 1.1). See LICENSE.md in the project root for license information.

"""
Wrap the unsigned SiPolicy binary in a PKCS#7 SignedData and sign with our
test cert. Output: C:\\HNSW-GE\\ccp\\hnswge_wdac_signed.cip

This is what Microsoft does with active policies - they sign the policy
content and wrap in PKCS#7. CiTool rejects unsigned policies.
"""
from __future__ import annotations
import os
import sys
import struct
import hashlib
import subprocess
from pathlib import Path


def main():
    # Use Windows certenroll/signer APIs via PowerShell to sign
    ps_script = r'''
$ErrorActionPreference = 'Stop'

# Load the unsigned policy
$policyPath = 'C:\HNSW-GE\ccp\hnswge_wdac_explicit.cip'
$outPath = 'C:\HNSW-GE\ccp\hnswge_wdac_signed.cip'
$policyBytes = [System.IO.File]::ReadAllBytes($policyPath)

# Get the test signing cert
$cert = Get-ChildItem 'Cert:\CurrentUser\My' | Where-Object { $_.Subject -eq 'CN=HNSW-GE Test Driver Signing' } | Select-Object -First 1
if (-not $cert) {
    Write-Error "Test cert not found"
    exit 1
}
Write-Host "Using cert: $($cert.Subject)"
Write-Host "Cert has private key: $($cert.HasPrivateKey)"

# Build PKCS#7 SignedData using .NET
Add-Type -AssemblyName 'System.Security'
try {
    Add-Type -AssemblyName 'System.Security.Cryptography.Pkcs' -ErrorAction SilentlyContinue
} catch {}
# Fallback: use full assembly names


# SignedData CMS structure:
#   ContentInfo {
#       contentType: id-signedData (1.2.840.113549.1.7.2)
#       content: [0] EXPLICIT SignedData {
#           version: 1
#           digestAlgorithms: SET OF AlgorithmIdentifier (sha256)
#           encapContentInfo: ContentInfo {
#               contentType: id-data (1.2.840.113549.1.7.1)
#               content: [0] EXPLICIT OCTET STRING (the policy bytes)
#           }
#           certificates [0] IMPLICIT CertificateSet
#           signerInfos: SET OF SignerInfo
#       }
#   }
#
# This is complex to build by hand. Use SignedCms class instead.

$contentInfo = New-Object System.Security.Cryptography.Pkcs.ContentInfo(@(,$policyBytes))

$SignedCms = New-Object System.Security.Cryptography.Pkcs.SignedCms($contentInfo, $false)

# Build CmsSigner
$reference = New-Object System.Security.Cryptography.Pkcs.CmsSigner($cert)
# DigestAlgorithm expects Oid on older .NET; default is fine

try {
    $SignedCms.ComputeSignature($reference)
    Write-Host "Signed successfully"
} catch {
    Write-Error "ComputeSignature failed: $_"
    exit 1
}

$encoded = $SignedCms.Encode()
[System.IO.File]::WriteAllBytes($outPath, $encoded)
Write-Host "Wrote: $outPath ($($encoded.Length) bytes)"
'''
    result = subprocess.run(
        ['powershell', '-ExecutionPolicy', 'Bypass', '-Command', ps_script],
        capture_output=True, text=True
    )
    print('STDOUT:', result.stdout)
    if result.returncode != 0:
        print('STDERR:', result.stderr)
        sys.exit(result.returncode)

    out = Path(r'C:\HNSW-GE\ccp\hnswge_wdac_signed.cip')
    if out.exists():
        print(f'Signed policy: {out} ({out.stat().st_size} bytes)')


if __name__ == '__main__':
    main()
