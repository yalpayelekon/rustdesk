# Windows 11 x64 Fork Regression Report

Date: 2026-12-03
Branch: `windows11-x64`
Upstream baseline: `8522f17a7a624a203896bbbfda1cea5f05dde341` (stable reference: `1.5.3` / `95cca3f661f635b3cc85c04935fe8d96d8f432ef`)

## Executed Automated Verification

### 1. Rust Core (`cargo test`)

Toolchain: Rust `1.75.0-x86_64-pc-windows-msvc`, `x64-windows-static` vcpkg, LLVM `15.0.6`.

| Suite | Command | Result | Notes |
| --- | --- | --- | --- |
| `fork_policy` unit tests | `cargo test --locked --lib --features hwcodec,vram,flutter fork_policy` | **4 passed, 0 failed** | Verifies disabled capability keys, disabled permissions, IPC option sanitization/stripping, and official update blocking on Windows. |
| Root library suite | `cargo test --locked --lib --features hwcodec,vram,flutter` | **278 passed, 1 failed (known upstream)** | The single failure is `platform::windows::installer_handoff::directory::tests::protected_directory_enforces_creator_permissions` (non-elevated temp-dir cleanup `ERROR_ACCESS_DENIED`), already recorded in the unmodified upstream baseline (`BASELINE_AND_TEST_PLAN.md`). |
| `base` crate | `cargo test --locked -p base` | **22 passed, 0 failed, 3 ignored** | Includes 2 new regression tests verifying non-download transfer finalization preserves `.download` and `.digest` on rename failure and cleans `.digest` on success. Ignored tests require Windows symlink privilege. |
| `clipboard` crate | `cargo test --locked -p clipboard` | **2 passed, 0 failed** | Windows file descriptor validation tests pass. |

### 2. Flutter Desktop (`flutter test`)

Toolchain: Flutter `3.24.5` (CI-pinned SDK with dropdown patch) and CI-generated bridge artifacts (`master-bridge.zip`).

| Suite | Command | Result | Notes |
| --- | --- | --- | --- |
| Full Flutter suite | `flutter test` | **196 passed, 2 skipped, 0 failed** | Includes updated `shortcut_model_test.dart` expectations for Windows-hidden toolbar items (`View camera`, `Terminal (beta)`, `TCP tunneling`) and new `windows_fork_ui_test.dart` verifying simplified Display defaults and omission of privacy mode, mute, reverse wheel, and swap mouse on Windows. |

### 3. Windows x64 Release Build & Packaging

| Artifact | Path (gitignored build output) | Size (bytes) | Comparison vs Pre-Change `8522f17a7` |
| --- | --- | --- | --- |
| Rust runtime DLL (`hwcodec,vram,flutter`) | `target/release/librustdesk.dll` | 41,555,968 | 41,984,000 (-428,032 bytes) |
| Virtual display sidecar DLL | `target/release/dylib_virtual_display.dll` | 310,272 | Present |
| Flutter Windows runner EXE | `flutter/build/windows/vs18-release/runner/Release/rustdesk.exe` | 383,488 | 383,488 |
| Flutter engine DLL | `flutter/build/windows/vs18-release/runner/Release/flutter_windows.dll` | 18,049,536 | Present |
| Expanded release bundle (91 files) | `flutter/build/windows/vs18-release/runner/Release/` | 82,131,725 | 82,690,829 (-559,104 bytes) |
| MSI CustomActions C++ DLL (x64 Release) | `res/msi/CustomActions/x64/Release/CustomActions.dll` | 332,800 | Built cleanly with VS 18 (`v145`) after fixing missing `Common.h` include |
| Windows x64 MSI installer (WiX 4.0.5) | `target/msi-stage/msi/Package/bin/x64/Release/en-us/Package.msi` | 26,046,395 | Official 1.5.3 signed MSI: 26,734,592 bytes |

## Pending Interactive / Multi-Machine Verification

The following acceptance items require interactive credentials, elevation UI, or a second Windows 11 x64 machine and have **not** been executed in this automated run:

1. **Interoperability matrix (4 combinations)**:
   - Official 1.5.3 -> Official 1.5.3 (baseline)
   - Fork -> Official 1.5.3 (initial interactive render/mouse/shortcut verified on pre-change snapshot; full post-change verification of clipboard, file/folder transfer, and reconnect pending)
   - Official 1.5.3 -> Fork (pending)
   - Fork -> Fork (pending)
2. **MSI lifecycle on clean disposable Windows 11 x64**:
   - Interactive UAC approval and denial, transactional `CreateStartService` failure rollback, SCM failure recovery after forced service termination, intentional administrator stop persistence, reboot auto-start, lock-screen / pre-login access, upgrade, and clean uninstall without affecting an official RustDesk installation.
3. **Code signing & distinct coexistence identity**:
   - The staged MSI built with `preprocess.py` is unsigned (requires an Authenticode certificate for production distribution).
   - Installing side-by-side with official RustDesk requires choosing a distinct `--app-name` and matching executable name so UpgradeCode, SCM service name, registry keys, and profile directories do not collide.
4. **Large file transfers (>100 GB) & restrictive-network fallback**:
   - Bidirectional >100 GB transfer throughput, peak working set, SHA-256 verification, and corporate proxy / WebSocket fallback require two-endpoint testing.
