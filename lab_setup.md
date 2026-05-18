# RedLab - Isolated Offensive Security Lab Setup

This document captures the topology and configuration of the controlled
red-team lab used by the exploits and malware-analysis writeups in this
repository. The lab is fully air-gapped from the host network so live
samples cannot escape.

## 1. Hypervisor

| Item | Value |
|------|-------|
| Hypervisor | VMware Workstation Pro 17 (VirtualBox 7 also tested) |
| Host OS | Windows 11 Home |
| Host RAM | 16 GB (8 GB reserved for VMs) |
| Snapshots | Each VM has a `clean` snapshot taken immediately after first boot |

## 2. Network topology

```
                         host (192.168.0.0/24, internet)
                                    |
                                    | (NAT - disabled by default)
                                    |
   +--------------------------------+----------------------------+
   |                Host-Only / Internal "redlab"                |
   |                    192.168.56.0/24                          |
   |                                                             |
   | [Kali Linux 2025.1]    [Windows 7 SP1 x86]  [Ubuntu 18.04]  |
   |   192.168.56.10           192.168.56.20      192.168.56.30  |
   |   attacker                target (RE)         target (BOF)  |
   +-------------------------------------------------------------+
```

- **NAT is disabled** by default to prevent malware C2 callback to the
  internet. Re-enable only when inspecting outbound traffic in a closed
  inetsim/honeypot setup.
- DHCP is served by VMware on the host-only network. Static IPs are pinned
  in the VMX file for reproducibility.

## 3. Virtual machines

### 3.1 Kali Linux 2025.1 - attacker

- Tools: nmap, msfconsole, sqlmap, gdb-pwndbg, radare2, ghidra, x64dbg (wine),
  python3 + pwntools, mona.py loader, bettercap, wireshark.
- Snapshot: `kali-clean`.

### 3.2 Windows 7 SP1 x86 - exploitation / RE target

- Mitigations explicitly disabled to study foundational primitives:
  - DEP off for individual binaries (BCDEdit `nx AlwaysOff` for the lab VM).
  - ASLR off (`MoveImages = 0` via EMET / registry).
  - SafeSEH absent on locally-built lab binaries (linker `--no-seh`).
- Tools: Immunity Debugger 1.85, x64dbg, Process Hacker, Wireshark,
  ProcMon, Sysinternals suite, FLOSS, CFF Explorer.
- Snapshot: `win7-clean`, plus per-sample analysis snapshots.

### 3.3 Ubuntu 18.04 - Linux exploitation target

- ASLR disabled session-wide:
  ```bash
  echo 0 | sudo tee /proc/sys/kernel/randomize_va_space
  ```
- `gcc-multilib`, `gdb`, `pwntools`, `libc6:i386` installed.
- Snapshot: `ubuntu-clean`.

## 4. Exploit toolchain

| Tool | Use |
|------|-----|
| Nmap | Recon, service / version detection (later automated by VulnHawk) |
| Metasploit | Payload generation (`msfvenom`) and listener (`exploit/multi/handler`) |
| pwntools | Local exploit dev (`process()`, `cyclic`, `ELF()`) |
| pattern_create.rb / pattern_offset.rb | Offset discovery |
| mona.py (Immunity) | SEH gadget search, bad-char generation |
| Ghidra 11 | Static analysis, decompilation |
| Radare2 / Cutter | Static analysis, ROP gadget search |
| x64dbg | Dynamic Windows debugging |
| GDB + pwndbg | Dynamic Linux debugging |
| Wireshark | C2 traffic capture |
| INetSim | Internet simulation (DNS/HTTP/SMTP) for malware sandbox |

## 5. Sample-handling rules (OPSEC)

1. Live samples are downloaded from MalwareBazaar / theZoo ONLY into the
   Win7 RE VM, with the host-only network detached from the host machine.
2. After execution, the VM is reverted to `win7-clean` before any other
   work resumes.
3. ZIP archives containing samples are kept password-protected (`infected`)
   so host AV does not auto-quarantine and corrupt analysis.
4. Hashes (MD5 / SHA-256) are recorded for every sample in
   `analysis/<sample>_writeup.md`.
5. Reports redact internal IPs and any C2 indicators that could be
   misconstrued as targeting an in-the-wild infrastructure.

## 6. Reproducibility

A 30-second sanity check before each engagement:

```bash
# from Kali
ping -c 1 192.168.56.20    # win7 reachable?
ping -c 1 192.168.56.30    # ubuntu reachable?
ping -c 1 8.8.8.8          # MUST FAIL when NAT is off
```

If the third ping succeeds, the lab is leaking and the engagement halts
until the network configuration is corrected.

## 7. References

- *The Shellcoder's Handbook*, 2nd ed. (Anley et al.)
- *Practical Malware Analysis* (Sikorski & Honig)
- MITRE ATT&CK Enterprise v15
- Corelan exploit-writing tutorials (parts 1-3, SEH chapter)
- PWK / OSCP lab materials (course-only, not redistributed)
