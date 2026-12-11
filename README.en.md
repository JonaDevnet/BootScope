# BootScope

[![build](https://github.com/JonaDevnet/BootScope/actions/workflows/build.yml/badge.svg)](https://github.com/JonaDevnet/BootScope/actions/workflows/build.yml)

**Boot and system state analyzer for Windows 11/10, written in C.**

[Español](README.md) | **English**

BootScope measures where boot time goes, inventories services, startup entries,
remote access and hardware, and explains every finding with measured data.
Native Win32 UI (Nuklear over GDI).

> Status: **v1.4.0 — modern Windows 11 tweaks and more privacy.**

## Download

Each release ships `bootscope-vX.Y.Z-mingw-x64.exe`, `LICENSE.txt` and
`SHA256SUMS.txt`. Binaries are **not Authenticode-signed yet**, so Windows may
show SmartScreen. Verify the hash before running, or build from source.

```powershell
# Compare with SHA256SUMS.txt from the release
Get-FileHash .\bootscope-v1.4.0-mingw-x64.exe -Algorithm SHA256
```

See [docs/release.md](docs/release.md) for the release process and signing
policy.

## Phases

| Version | Content | Status |
|---------|---------|--------|
| 0.0.1 | Win32 + Nuklear skeleton, build and license | ✅ |
| 0.1.0 | Collectors (boot, services, startup, network, hardware) + JSON | ✅ |
| 0.2.0 | Dashboard, timeline and inventory with real data | ✅ |
| 0.3.0 | Action engine: backup, apply, verify, undo | ✅ |
| 0.4.0 | Recommendation profiles and documentation | ✅ |
| 0.4.1 – 0.5.0 | Clicks, repaint, click-to-select and the "On apply" column | ✅ |
| 0.6.0 – 0.6.1 | Windows Sandbox lab + safety interlocks | ✅ |
| 0.7.0 | 9-phase boot breakdown, boot history, measured impact | ✅ |
| 0.8.0 | Privacy tweak catalog using the same engine | ✅ |
| 0.9.0 | Scheduled tasks, system/Explorer/gaming tweaks and filters | ✅ |
| 0.10.0 | Measured cleanup (size per target, confirmation, MB freed) | ✅ |
| 0.11.0 | Context-menu integrations (Take ownership, Open with CMD) | ✅ |
| 0.12.0 | Table search, status bar and UI polish | ✅ |
| 0.13.0 | Per-interface DNS and HOSTS editor with backup/restore | ✅ |
| 1.0.0 | Stable release, CI with tests and SHA256 binaries | ✅ |
| 1.1.0 | Change plan preview, `--dry-run` and more UI tests | ✅ |
| 1.2.0 | UI redesign, clearer actions and guided flow | ✅ |
| 1.3.0 | Backup history, selective restore and CLI | ✅ |
| 1.4.0 | Recall, ads, web search and taskbar icons | ✅ |

---

## What it measures

| Area | Data |
|------|------|
| **Boot** | Firmware/UEFI time (`Kernel-Boot` 30), **9-phase breakdown** of event 100 (loader, PnP, drivers, devices, smss, services, profile, Explorer, post-boot), **boot history** with median/best/delta, **measured impact** per app/service/driver (101/102/103), fast startup (29), dirty shutdowns (41/6008) and drivers that failed to load (7026). |
| **Services** | Every Automatic-start service with state, type, delayed start and path. Third-party services can be set to Manual; Windows and security services are blocked. |
| **Startup** | `Run`/`RunOnce` keys (HKCU/HKLM/32-bit), Startup folders, real state from `StartupApproved`, and **scheduled tasks** with boot/logon triggers (disable and revert). |
| **Network & remote** | Listening ports, established connections, RDP, Chrome Remote Desktop, TeamViewer/AnyDesk/RustDesk/VNC/ScreenConnect and Remote Assistance. On active interfaces you can pick automatic DNS, Cloudflare, Google or Quad9 for IPv4/IPv6 (Windows 10 2004+); a byte-for-byte HOSTS copy is created before opening the editor. Both changes can be undone. |
| **Tweaks** | 42 entries in 5 filterable groups: **Privacy** (Cortana, Copilot, Recall, history, ads, web search, telemetry), **System** (registry backup, SysMain, printing), **Explorer** (extensions, menus, Quick Access, ads, Widgets/Chat icons), **Gaming** (DVR, capture, Xbox services) and **Integrations** (Take ownership, Open with CMD). See [docs/tweaks.md](docs/tweaks.md). |
| **Cleanup** | Size of user/Windows temp files, Update cache, crash dumps and Recycle Bin. Applied with confirmation (the only **non-reversible** part) and reports MB freed. |
| **Hardware** | BIOS and board via SMBIOS, RAM modules (size, speed, mismatch) and disks with size, bus, media and NVMe SMART health. |

## Build

### MinGW-w64 (fastest)

```bat
build-mingw.bat
```

### CMake (MSVC or MinGW)

```bat
cmake -S . -B build
cmake --build build --config Release
```

Requires CMake 3.16+ and a C11 compiler. Nuklear is vendored in `vendor/`, with
no external dependencies.

## Usage

```bat
bootscope.exe                      :: graphical UI
bootscope.exe --scan               :: console summary
bootscope.exe --report out.json    :: JSON report (redacted by default)
bootscope.exe --report out.json --no-redact
bootscope.exe --apply-check priv.widgets --dry-run :: print plan without applying
bootscope.exe --list-backups          :: backup history
bootscope.exe --undo-backup <file>    :: restore a specific backup
bootscope.exe --version
```

The JSON report is meant to be attached to an issue: it hides IPs and machine
data unless you explicitly opt out.

## How it works

The app follows **measure → select → apply**.

The top bar shows the full flow:
**1 Analyze → 2 Choose → 3 Review → 4 Confirm**. The button for the next step
is highlighted.

1. **Scan machine**: analyzes the machine and builds the inventory.
2. **Mark safe (N)**: selects what the app recommends for the current profile.
   You can also select manually by clicking a **row name** or its checkbox. Rows
   with `-` cannot be changed (Windows-owned or informational), and the
   **"Action"** column says exactly what will happen.
3. **Review & apply (N)** opens the **change plan**: a list of selected items
   with the action, risk and before/after. Only after you confirm does it run
   **only what is selected**. It writes a backup first and then verifies every
   change by re-reading the real state.
4. **Undo change** reverts the latest backup from the session.
5. **Backups (N)** opens the history: pick an earlier backup and confirm to
   return to that state. Also available from the CLI with `--list-backups` and
   `--undo-backup`.
6. **Export JSON** saves the redacted report next to the executable.

In **Network & remote**, each DNS option affects only the listed interface. The
backup keeps the previous IPv4/IPv6 configuration, including profile servers
when present. **Automatic** removes static servers so Windows can use DHCP when
available. **Edit HOSTS** creates a byte-for-byte copy beside the executable and
opens Notepad; *Undo* restores that copy. A VPN, DNS-over-HTTPS or a Windows
policy may override an interface's DNS.

**Mark safe (N)** applies nothing: it only **selects** the items the app
considers safe, according to the sidebar profile.

| Profile | What it selects |
|---|---|
| Conservative | low risk only (set services to Manual) |
| Balanced | + remote-access services (Chrome Remote Desktop, etc.) |
| Aggressive | everything actionable |

After clicking it, review the selection and only then **Apply**.

| Risk | Example | Protection |
|------|---------|------------|
| Safe | service Auto → Manual, remove startup entry | goes into the plan |
| Moderate | disable a remote-access service | confirmation |
| High | block RDP, disable Chrome Remote Desktop | confirmation + restore point |

Defender, the firewall, RPC/DCOM and critical services are never offered.

## Safety

- The tool **only reads** until you press *Apply* with selected items.
- Every action must be undoable; checks without a revert path are shown as
  *info only* and are never applied automatically.
- Defender, the firewall, RPC/DCOM and critical services are never offered.

## Known limitations

- **SMART on SATA disks** is not available on every controller: if the driver
  rejects the IOCTL, the app reports *not available* instead of inventing
  values. NVMe SMART does work.
- Firmware time is what UEFI reports; it does not include the board logo before
  the handoff.
- Without administrator rights, SMART, the performance event 100 and some
  protected services are skipped.
- DNS changes use `SetInterfaceDnsSettings` and require Windows 10 build 19041
  (2004) or later.

## Tests

```bat
build\bootscope.exe --selftest
```

Simulates UI clicks and verifies tabs, checkbox, detail panel, the three
profiles, **Scan**, **Export** and **Select all**. It writes the result to
`%TEMP%\bootscope-selftest.log` and returns the number of failures as its exit
code (0 = all good).

CI builds with MSVC and MinGW on every push, runs `--selftest` and publishes
binaries when a `v*` tag is created.

Diagnostic variables:

- `BS_DEBUG=1` logs input messages and per-frame state to
  `%TEMP%\bootscope-input.log`.
- `BS_TAB=0..7` opens a specific tab.
- `BS_BUSCAR=text` preloads the table search filter.
- `BS_PLAN=1` opens the plan with recommended items selected (UI review).
- `BS_RESPALDOS=1` opens the backup history (UI review).

### Disposable lab

To test system changes (services, RDP, DNS and HOSTS) safely, use
`lab\sandbox.wsb`: a **Windows Sandbox** environment with no network that runs
the test suite and writes results to `lab\resultados\`.

See [docs/laboratorio.md](docs/laboratorio.md) (Spanish).

## Documentation

- [Check catalog](docs/checks.md): what each `check_id` detects, its risk and whether it is reversible.
- [Architecture](docs/arquitectura.md): modules and design decisions.
- [Release and signing](docs/release.md): how binaries are published and verified.
- [Contributing](CONTRIBUTING.md).
- [Security](SECURITY.md).

## License

MIT — see [LICENSE](LICENSE).

Made by [JonaDevnet](https://github.com/JonaDevnet).
