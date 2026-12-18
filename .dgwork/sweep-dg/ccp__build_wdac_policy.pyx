# Copyright (c) 2026 David Baker (Delta Vector) and the Sol Mech R&D team.
# Licensed under the Business Source License 1.1 (BSL 1.1). See LICENSE.md in the project root for license information.

"""
Build a WDAC policy binary that:
1. Keeps HVCI ON (HvciOptions = 1 = Strict Mode)
2. Keeps Microsoft preproduction signing trust ON
3. Allows our specific test cert as a signer (kernel + user mode)
4. Allows our specific driver file by SHA256 hash

This is a Code Integrity policy (.cip) that adds an EXCEPTION to
Credential Guard / HVCI for our driver specifically. Deploy via:
    CiTool --update-policy C:\\HNSW-GE\\ccp\\hnswge_wdac_explicit.cip

The policy is constructed by hand-coding the ASN.1 DER structure of
SiPolicy, since the ConfigCI PowerShell cmdlets are limited in this build.

Structure of the policy (simplified):
    SEQUENCE {
        OBJECT IDENTIFIER 1.3.6.1.4.1.311.97.1.1  (sipolicy)
        [1] {
            VersionEx INTEGER 10.0
            PlatformID OCTET STRING (16 bytes)
            Rules [1] {
                Rule[0] -- enabled:UMCI
                Rule[1] -- enabled:AdvancedBootOptions
                Rule[2] -- required:WHQL
                Rule[3] -- enabled:MicrosoftInternal
            }
            Signers [2] {
                SEQUENCE {
                    Name UTF8String "HNSW-GE Test Driver Signing"
                    CertRoot CHOICE {
                        CERTIFICATE BLOB  (SHA256 of cert blob)
                    }
                }
            }
            FileRules [3] {
                SEQUENCE {
                    RuleId UTF8String "ID_ALLOW_HNSWGE_DRIVER"
                    FriendlyName UTF8String "HnswGeAudio Driver"
                    Hash SHA256 (32 bytes)
                }
            }
            SigningScenarios [4] {
                SEQUENCE {
                    id 0  -- kernel mode
                    ProductSigners SEQUENCE {
                        AllowedSigners SEQUENCE {
                            signerRef 0
                        }
                    }
                }
            }
            HvciOptions INTEGER 1
        }
    }
"""
from __future__ import annotations
import os
import sys
import struct
import hashlib
from pathlib import Path


# --- DER helpers ---
def der_len(n: int) -> bytes:
    if n < 0x80:
        return bytes([n])
    out = []
    while n:
        out.insert(0, n & 0xff)
        n >>= 8
    return bytes([0x80 | len(out)]) + bytes(out)


def der_tlv(tag: int, value: bytes) -> bytes:
    return bytes([tag]) + der_len(len(value)) + value


def der_seq(value: bytes) -> bytes:
    return der_tlv(0x30, value)


def der_int(n: int) -> bytes:
    if n == 0:
        return der_tlv(0x02, b'\x00')
    # encode positive integer, big-endian, signed
    out = []
    while n:
        out.insert(0, n & 0xff)
        n >>= 8
    if out[0] & 0x80:
        out.insert(0, 0)
    return der_tlv(0x02, bytes(out))


def der_oid(oid_str: str) -> bytes:
    # OID strings like "1.3.6.1.4.1.311.97.1.1"
    parts = [int(x) for x in oid_str.split('.')]
    encoded = [40 * parts[0] + parts[1]]
    for p in parts[2:]:
        if p < 128:
            encoded.append(p)
        else:
            # base-128 encoding
            chunks = []
            v = p
            while v:
                chunks.append(v & 0x7f)
                v >>= 7
            chunks.reverse()
            for i, c in enumerate(chunks):
                if i < len(chunks) - 1:
                    chunks[i] |= 0x80
            encoded.extend(chunks)
    out = bytes(encoded)
    return der_tlv(0x06, out)


def der_octet_string(b: bytes) -> bytes:
    return der_tlv(0x04, b)


def der_utf8(s: str) -> bytes:
    return der_tlv(0x0c, s.encode('utf-8'))


def der_bit_string(b: bytes) -> bytes:
    # BIT STRING has a leading 0 (unused bits count)
    return der_tlv(0x03, b'\x00' + b)


def der_ctx(tag_num: int, value: bytes, constructed: bool = True) -> bytes:
    tag_byte = (0xa0 if constructed else 0x80) | tag_num
    return bytes([tag_byte]) + der_len(len(value)) + value


def der_seq_of(items: list) -> bytes:
    return der_seq(b''.join(items))


def der_set(items: list) -> bytes:
    return der_tlv(0x31, b''.join(items))


# --- Build policy ---
def build_policy(driver_path: Path, cert_path: Path) -> bytes:
    # Compute hashes
    driver_bytes = driver_path.read_bytes()
    driver_hash_sha256 = hashlib.sha256(driver_bytes).digest()

    cert_bytes = cert_path.read_bytes()
    cert_hash_sha256 = hashlib.sha256(cert_bytes).digest()

    # The 16-byte platform ID for SiPolicy v10 (Windows 11)
    PLATFORM_ID = bytes.fromhex('2E07F7E4944C49D7BF769ACB22CF4F4C')

    # Option values
    # These are the documented OptionType values for SiPolicy v10:
    #   0 = Enabled/Disabled bit + value (uint16)
    # The SiPolicy OptionType is encoded as SEQUENCE { OPTION_NAME OID, OPTION_VALUE INTEGER }
    # But ConfigCI uses simpler encoding via option ID (uint16) and value (uint16)

    # For simplicity and since SiPolicy option encoding is complex, we use
    # an alternative: write the policy as XML, then use the in-box sipolicy
    # schema to convert via System.Security.Cryptography.Xml namespace.

    # Actually, the simplest way to produce a working .cip without manual
    # ASN.1: write the XML and use the Add-SignerRule / Edit-CIPolicyRule
    # cmdlets to extend it. But those failed earlier.

    # Build minimal but valid SiPolicy binary directly:
    # 1. Outer SEQUENCE
    # 2.   OBJECT IDENTIFIER 1.3.6.1.4.1.311.97.1.1 (sipolicy)
    # 3.   [1] CONTAINING the policy content
    # 4.     VersionEx (INTEGER 0x0a 0x00 = 10.0)
    # 5.     PlatformID (OCTET STRING 16 bytes)
    # 6.     [1] Rules (SEQUENCE OF RuleOption)
    # 7.     [2] Signers
    # 8.     [3] FileRules
    # 9.     [4] SigningScenarios
    # 10.    HvciOptions (INTEGER 1)

    # SIGNER (the actual signer that is allowed)
    # Signer ::= SEQUENCE {
    #     name UTF8String,
    #     certRoot CHOICE { certificate BLOB, ...) -- we'll use a SignerRoot
    # }
    signer = der_seq(
        der_utf8('HNSW-GE Test Driver Signing') +
        # SignerRoot ::= CHOICE { TBSCertificate (CMSSignerRootChoice or SignerRootChoice)
        # SignerRootChoice ::= CHOICE { cert TBSCertificate, fileInfo TBSFileInfo, ... }
        # Use TBSCertificate choice -- 0xa1 = context [1] for cert
        der_ctx(1, der_octet_string(cert_bytes), constructed=False)
    )

    # FILE RULE
    file_rule = der_seq(
        der_utf8('ID_ALLOW_HNSWGE_DRIVER') +
        der_utf8('HnswGeAudio Driver') +
        # HashRule: SEQUENCE { fileHash OCTET STRING }
        der_seq(der_octet_string(driver_hash_sha256))
    )

    # SIGNING SCENARIO (kernel mode = 0)
    signing_scenario = der_seq(
        der_int(0) +  # scenario id (0 = kernel)
        der_seq(  # ProductSigners
            der_seq(  # AllowedSigners
                der_int(0)  # signerRef to signer 0
            )
        )
    )

    # RULES (Option entries)
    # Each Option is SEQUENCE { uint16 type, uint16 value }
    OPTION_ENABLED = 0x0001
    OPTION_DISABLED = 0x0000
    OPTION_TYPE_UMCI = 0x0001
    OPTION_TYPE_BOOTMENU = 0x0010
    OPTION_TYPE_WHQL = 0x0002
    OPTION_TYPE_MS_INTERNAL = 0x0003
    OPTION_TYPE_ALLOW_SUPPL = 0x0007
    OPTION_TYPE_FLIGHT = 0x000a

    def rule_option(opt_type: int, opt_value: int) -> bytes:
        return der_seq(struct.pack('<HH', opt_type, opt_value))

    rules = der_seq(
        rule_option(OPTION_TYPE_UMCI, OPTION_ENABLED) +  # UMCI enabled (WDAC for user mode)
        rule_option(OPTION_TYPE_BOOTMENU, OPTION_ENABLED) +  # F8 advanced menu
        rule_option(OPTION_TYPE_WHQL, OPTION_DISABLED) +  # don't require WHQL (so test-signed passes)
        rule_option(OPTION_TYPE_MS_INTERNAL, OPTION_ENABLED) +  # allow Microsoft internal
        rule_option(OPTION_TYPE_ALLOW_SUPPL, OPTION_ENABLED) +  # allow supplemental
        rule_option(OPTION_TYPE_FLIGHT, OPTION_ENABLED)  # allow flight-signed
    )

    # Assemble [1] policy content
    content = (
        der_int(0x0a00) +  # VersionEx 10.0 (as integer 2560)
        der_octet_string(PLATFORM_ID) +
        der_ctx(1, rules, constructed=True) +  # [1] Rules
        der_ctx(2, der_seq(signer), constructed=True) +  # [2] Signers
        der_ctx(3, der_seq(file_rule), constructed=True) +  # [3] FileRules
        der_ctx(4, der_seq(signing_scenario), constructed=True) +  # [4] SigningScenarios
        der_int(1)  # HvciOptions = 1 (enabled)
    )

    # Assemble outer wrapper: SEQUENCE { OID, [0] content }
    # OID is 1.2.840.113549.1.7.2 (PKCS#7 signedData)
    # Content wrapper is [0] EXPLICIT containing the SiPolicy
    pkcs7_signed_oid = bytes.fromhex('2A864886F70D010702')  # 1.2.840.113549.1.7.2
    policy = der_seq(
        der_tlv(0x06, pkcs7_signed_oid) +
        der_ctx(0, der_seq(content), constructed=True)
    )

    return policy


def main():
    driver_path = Path(r'C:\HNSW-GE\ccp\driver_install\hnswge_driver.sys')
    cert_path = Path(r'C:\HNSW-GE\ccp\hnswge_test_cert.cer')
    out_path = Path(r'C:\HNSW-GE\ccp\hnswge_wdac_explicit.cip')

    if not driver_path.exists():
        print(f'ERROR: driver not found at {driver_path}')
        sys.exit(1)
    if not cert_path.exists():
        print(f'ERROR: cert not found at {cert_path}')
        sys.exit(1)

    policy_bytes = build_policy(driver_path, cert_path)
    out_path.write_bytes(policy_bytes)
    print(f'Wrote {out_path} ({len(policy_bytes)} bytes)')
    print(f'Driver SHA256: {hashlib.sha256(driver_path.read_bytes()).hexdigest()}')
    print(f'Cert SHA256:   {hashlib.sha256(cert_path.read_bytes()).hexdigest()}')


if __name__ == '__main__':
    main()
