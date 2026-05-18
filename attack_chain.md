# Attack Chain - MITRE ATT&CK Mapping

This file aggregates the ATT&CK techniques exercised across the RedLab
exploits and malware-analysis writeups. It serves as a single reference
matrix for the report appendix and for interview-style walkthroughs.

## 1. Coverage matrix

| Tactic | Technique | ID | Sub | Source |
|--------|-----------|----|-----|--------|
| Reconnaissance | Active Scanning | T1595 | .002 | VulnHawk Nmap recon |
| Initial Access | Exploit Public-Facing Application | T1190 | - | exploit_bof.py, sample1 (EternalBlue) |
| Initial Access | Phishing: Spearphishing Attachment | T1566 | .001 | sample2 dropper (assumed delivery) |
| Execution | Command and Scripting Interpreter | T1059 | .003 | shellcode dropping cmd / pwsh |
| Execution | Native API | T1106 | - | sample2 VirtualAlloc + indirect CALL |
| Execution | Exploitation for Client Execution | T1203 | - | Buffer overflow PoC chain |
| Execution | Service Execution | T1569 | .002 | sample1 mssecsvc2.0 |
| Persistence | Create or Modify System Process | T1543 | .003 | sample1 service creation |
| Defense Evasion | Obfuscated Files or Information | T1027 | - | XOR-encoded strings (sample2) |
| Defense Evasion | Indicator Removal: File Deletion | T1070 | .004 | sample1 self-delete |
| Defense Evasion | Process Injection (RWX) | T1055 | - | sample2 loader |
| Discovery | Network Service Discovery | T1046 | - | sample1 SMB sweep, VulnHawk |
| Discovery | File and Directory Discovery | T1083 | - | exploit_fmt.py read primitive |
| Credential Access | Brute Force | T1110 | - | Lab brute-force on SSH (out of repo) |
| Credential Access | Adversary-in-the-Middle | T1557 | - | Missing HSTS finding (VulnHawk) |
| Lateral Movement | Exploitation of Remote Services | T1210 | - | sample1 EternalBlue |
| Command and Control | Application Layer Protocol: Web | T1071 | .001 | sample2 HTTP fetch |
| Command and Control | Ingress Tool Transfer | T1105 | - | sample2 stage2 download |
| Impact | Data Encrypted for Impact | T1486 | - | sample1 ransomware module |
| Impact | Inhibit System Recovery | T1490 | - | sample1 vssadmin delete |

## 2. Per-exploit chain diagrams

### exploit_bof.py (stack BOF -> shellcode / ROP)

```
T1595.002 (recon) --> T1190 (exploit) --> T1203 (client exec) --> T1059 (/bin/sh)
```

### exploit_seh.py (SEH overwrite -> calc / reverse shell)

```
T1190 (exploit) --> T1203 (client exec) --> T1071.001 (C2 if reverse shell)
```

### exploit_fmt.py (format string read + write)

```
T1083 (file/dir discovery via leaked secret)  ---,
                                                  +--> T1190 -> T1059
T1190 (exploit via %n)                       ----'
```

## 3. How to read this matrix

- A technique listed under multiple "Source" entries is one the analyst
  has seen exercised in more than one lab artefact, which is generally a
  stronger signal for detection-rule prioritisation.
- The IDs follow ATT&CK Enterprise v15 nomenclature.
- Sub-techniques are listed where the writeup explicitly resolves them;
  parent IDs are used when the lab evidence does not pin a specific
  sub-technique.
