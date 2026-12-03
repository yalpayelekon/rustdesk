# Windows 11 x64 Fork Changelog

All changes are on branch `windows11-x64` relative to upstream `8522f17a7a624a203896bbbfda1cea5f05dde341`.

## Phase 0 & 1 — Architecture Audit & Upstream Baseline

- Documented architecture, dependency boundaries, Windows service/MSI lifecycle, hosted-service compatibility, and feature classification (`A`–`E`) in:
  - `docs/windows-fork/ARCHITECTURE.md`
  - `docs/windows-fork/FEATURE_INVENTORY.md`
  - `docs/windows-fork/BASELINE_AND_TEST_PLAN.md`
- Recorded pre-change Windows 11 x64 baseline builds, official 1.5.3 MSI service lifecycle, public rendezvous registration, interactive account sign-in, and offline startup/memory/size measurements.

## Phase 2 — Windows-Only Build & CI Scope

- Restricted Flutter build, CI, nightly, and tag workflows to Windows x64 (`e215aa4b7`).

## Phase 3 — UI Simplification & Service Health UI

- Simplified Windows General, Safety, Network, and Display settings (`2c08c2a5d`, `7563d3f68`):
  - **General**: retained Service status indicator (with authorized Start/Repair action only when not installed or stopped), Theme, and Language; removed hardware codec, audio, recording, Wayland, Other, and keyboard shortcut cards on Windows.
  - **Safety**: retained keyboard/mouse, clipboard, file transfer, remote restart, passwords, local approval, 2FA, and device ID; removed remote printer, audio, camera, terminal, TCP tunneling, session recording, block input, privacy mode, and remote config modification checkboxes.
  - **Network**: retained ID/Relay/API Server and Key at top level; moved Proxy and WebSocket under a collapsed `Advanced` section on Windows and hid insecure TLS fallback and Disable UDP.
  - **Display**: retained Original/Adaptive scale, image quality presets, and essential toggles (`View Mode`, `Show remote cursor`, `Show quality monitor`, `Enable file copy and paste`, `Disable clipboard`, `Lock after session end`).
  - **Session toolbar & shortcuts**: removed voice call, recording, privacy mode, block user input, view camera, terminal, TCP tunneling, note, mute, follow cursor/window, zoom cursor, reverse mouse wheel, swap mouse buttons, and trackpad speed controls/shortcuts on Windows.
  - Preserved Account, About, and Printer page structure.
- Added `flutter/test/windows_fork_ui_test.dart` and updated `flutter/test/shortcut_model_test.dart`.

## Phase 4 — Windows Service & MSI Hardening

- Hardened MSI `CreateStartService` custom action (`0d2665314`, `27374156f`):
  - Changed `CreateStartService` from `Return="ignore"` to `Return="check"` so failed service startup fails the installation rather than succeeding silently.
  - Added bounded `WaitForServiceRunningW` (30s) and `MyConfigureServiceRecoveryW` (SCM restart at 30s / 60s / 300s, 24h reset, non-crash failure flag enabled).
  - Removed `InstallPrinter` / `UninstallPrinter` MSI custom actions and installer UI checkbox.
  - Fixed missing `#include "Common.h"` in `res/msi/CustomActions/ServiceUtils.cpp` and verified x64 Release build of `CustomActions.dll` and `Package.msi`.
- Added matching `sc failure` and `sc failureflag` SCM recovery configuration to Windows EXE/in-app service creation in `src/platform/windows.rs` (`fe04abc91`).

## Phase 5 — Runtime Capability Enforcement & Update Blocking

- Added centralized Windows fork policy in `src/fork_policy.rs` (`6d8515ed2`, `9f4df4027`):
  - Denied out-of-scope capabilities at runtime across host services (`src/server.rs`, `src/server/connection.rs`, `src/server/video_service.rs`), controller event loop (`src/client/io_loop.rs`), FFI (`src/flutter_ffi.rs`), UI interface (`src/ui_interface.rs`), and local IPC (`src/ipc.rs`).
  - Denied stale config values for auto-recording (`allow-auto-record-incoming`, `allow-auto-record-outgoing`) and wallpaper removal (`allow-remove-wallpaper`).
  - Blocked official RustDesk self-replacement across automatic, manual, CLI (`--update`), FFI (`download-new-version`, `update-me`), and Windows platform (`update_me`, `update_me_msi`) update entry points while preserving signature verification infrastructure for a future fork release channel.
  - Fixed 3 Rust compile errors (`continue` inside `async fn handle_msg_from_peer`) and added unit tests in `src/fork_policy.rs`.

## Phase 7 — File Transfer Finalization Reliability

- Fixed non-download transfer finalization in `libs/base/src/fs.rs` (`f7c10643a`) so `modify_time()` renames `.download` to the target path before deleting `.digest`, logs rename failures instead of silently discarding them, and preserves `.download` and `.digest` when finalization fails.
- Added unit tests in `libs/base/src/fs/download_tests.rs`.
