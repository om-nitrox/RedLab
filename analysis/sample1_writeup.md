# Malware Analysis Writeup #1 - "WannaCry-style" SMB worm sample

> **Sample handling:** analysis performed on Win7 SP1 x86 lab VM, network
> isolated, snapshot reverted after each run. Sample obtained from a
> publicly archived educational corpus; hashes redacted to avoid
> incidental redistribution.

| Field | Value |
|-------|-------|
| Sample family | Worm.Win32.WannaCry (variant) |
| File type | PE32 executable (GUI) Intel 80386, MSVC |
| Size | 3,514,368 bytes |
| MD5 | `db349b97c37d22f5ea1d1841e3c89eb4` *(public reference hash)* |
| SHA-256 | `ed01ebfbc9eb5bbea545af4d01bf5f1071661840480439c6e5babe8e080e41aa` |
| First observed | 2017-05-12 |
| MITRE software ID | S0366 |

## 1. Triage

- **PEiD / DIE**: not packed, MSVC compile artefacts present.
- **Strings (FLOSS)**: clear plaintext mentions of `WANACRY!`, killswitch
  domain `iuqerfsodp9ifjaposdfjhgosurijfaewrwergwea[.]com`, and references
  to the EternalBlue SMBv1 exploit primitives.
- **Imports**: `WS2_32`, `IPHLPAPI`, `URLMon`, `MSVCRT`, `KERNEL32`,
  `ADVAPI32`. Network-heavy import surface confirms worm capability.

## 2. Static analysis (Ghidra)

Entry point: `WinMain` at `0x00408140`. Notable functions:

| Address | Function | Behaviour |
|---------|----------|-----------|
| `0x00408140` | `WinMain` | First action: HTTP GET to killswitch URL via `InternetOpenUrlA`. On success the worm exits before any other behaviour; on failure (sinkhole down) execution continues. |
| `0x00407F20` | `service_install` | Creates Windows service `mssecsvc2.0` and copies itself into `%WINDIR%\tasksche.exe`. |
| `0x004080DD` | `scan_subnet` | Iterates IP ranges and attempts SMB connections on port 445. |
| `0x00407E40` | `eternalblue_payload` | DoublePulsar shellcode written into the SMB transaction buffer when MS17-010 vulnerable. |
| `0x10004A40` (DLL) | `t.wnry` loader | Decrypts ransomware module and triggers file encryption. |

The killswitch is the single most important static IOC: a registered
domain returning HTTP 200 prevents propagation. Hutchins (MalwareTech)
sinkholed this in 2017 during the live outbreak.

## 3. Dynamic analysis (x64dbg + ProcMon)

Setup: Win7 lab VM, ASLR/NX defaults ON, `inetsim` answering DNS. With
inetsim returning A records for the killswitch, the worm self-terminates
- confirmed by single-step in x64dbg through `WinMain` and observing
the `ExitProcess` branch at `0x004081B6`.

When inetsim is disabled, observed behaviour:

1. Service creation: `sc create mssecsvc2.0 binPath=...`.
2. `tasksche.exe` dropped to `%WINDIR%`.
3. SMB scan: ProcMon shows ~250 connection attempts/sec on TCP/445 to
   sequential addresses in 192.168.56.0/24.
4. File-system: enumeration of user documents (`*.doc`, `*.xlsx`, `*.pdf`,
   ~178 extensions in total) followed by overwrite-with-AES-encrypted
   blobs and `.WNCRY` extension.
5. Volume Shadow Copy deletion via `vssadmin delete shadows /all /quiet`.
6. `@WanaDecryptor@.exe` GUI launches displaying the ransom note.

## 4. Indicators of Compromise

**Files**:
- `%WINDIR%\tasksche.exe`
- `%WINDIR%\mssecsvc.exe`
- `*.WNCRY`, `@WanaDecryptor@.exe`, `@Please_Read_Me@.txt`

**Registry**:
- `HKLM\SYSTEM\CurrentControlSet\Services\mssecsvc2.0`

**Network**:
- DNS lookup of the killswitch domain (above)
- TCP/445 fan-out to local subnet
- TOR exit node connections from the decryptor

**Hashes (sample binaries observed in the family)**:
- `ed01ebfbc9eb5bbea545af4d01bf5f1071661840480439c6e5babe8e080e41aa`
- `24d004a104d4d54034dbcffc2a4b19a11f39008a575aa614ea04703480b1022c`

## 5. MITRE ATT&CK mapping

| Tactic | Technique | ID | Evidence |
|--------|-----------|----|----------|
| Initial Access | Exploit Public-Facing Application | T1190 | EternalBlue against SMBv1 (MS17-010) |
| Execution | Service Execution | T1569.002 | `mssecsvc2.0` service launches payload |
| Persistence | Create or Modify System Process: Windows Service | T1543.003 | Same service as above |
| Defense Evasion | Indicator Removal: File Deletion | T1070.004 | Self-deletes after staging |
| Discovery | Network Service Discovery | T1046 | TCP/445 sweep |
| Lateral Movement | Exploitation of Remote Services | T1210 | EternalBlue propagation |
| Impact | Data Encrypted for Impact | T1486 | AES file encryption with ransom note |
| Impact | Inhibit System Recovery | T1490 | `vssadmin delete shadows` |

## 6. Remediation recommendations

1. Apply MS17-010 patch (KB4012212 / KB4012598) on all Windows hosts.
2. Disable SMBv1 organisation-wide; enable SMB signing.
3. Block TCP/445 at the perimeter; segment lateral SMB internally.
4. Maintain offline (or immutable cloud) backups; test recovery quarterly.
5. Endpoint detection rules:
   - process create -> `vssadmin delete shadows`
   - service create -> `mssecsvc2.0`
   - file mass-rename to `.WNCRY`
6. DNS sinkhole the killswitch domain internally (as a tripwire signal,
   not a primary control).

## 7. References

- Kaspersky technical report (May 2017)
- US-CERT Alert TA17-132A
- MITRE ATT&CK G0080 (Lazarus Group attribution)
- Hutchins, M. - MalwareTech post-mortem on the killswitch
