# SkellCast v0.5 test plan

## Automated tests
- [x] Pure routing selector tests added: default output exclusion, active endpoint rejection, inspection failure, no-spare case and virtual preference.
- [ ] Windows GitHub Actions VST3 build + CTest success (check latest run).
- [ ] Manual Windows/WASAPI integration and FL Studio / OBS tests.

## Windows / FL Studio / OBS checks
- [ ] **One Windows speaker/headphone only**: DESKTOP reports No spare output device and makes no duplicate sound.
- [ ] Two Windows playback devices: DESKTOP chooses an idle *non-default* device and displays its name.
- [ ] Busy non-default device: excludes endpoint if Windows lists an active shared-mode audio session.
- [ ] Multiple eligible endpoints: prioritizes idle virtual output; otherwise picks first idle physical.
- [ ] OBS Audio Output Capture can capture the **shown** non-default endpoint, not the default output.
- [ ] Change Windows default device while sharing: formerly spare default is disconnected, then a new spare is scanned.
- [ ] Disconnect/reconnect selected hardware endpoint, retry after it becomes available.
- [ ] ASIO/exclusive-host caveat: verify spare endpoint is not actually an alternate route to same hardware; session manager alone cannot detect this.
- [ ] During continuous playback, switch CABLE ↔ SPARE and turn sharing off while output waits for a buffer. Check both endpoint recordings: no new audio block should be fed to the previous endpoint after the worker observes the change. Audio already queued by Windows may drain. Repeat while closing the plugin.
- [ ] CABLE mode: VB-CABLE present/absent, Discord input test, ON/OFF behavior.
- [ ] UI auto status updates, no clipping of label, button/switch works, project state persists.
- [ ] Stress: repeated toggles, 44.1/48/96 kHz, 64-2048 frame blocks, no host dropouts; validate no feedback.
- [ ] Confirm output remains bit-identical through FL Master and app closes without leaked threads.

## Portable core tests

```sh
cmake -S . -B build-core -DSKELLCAST_CORE_ONLY=ON
cmake --build build-core
ctest --test-dir build-core --output-on-failure
```

## v0.6 UI and global preference regression checks

- [ ] Verify Skell Key Bone colors and skull-key logo on actual Windows VST3 render, including ivory SKELL / green CAST.
- [ ] Verify 272x212 layout: no clipped text, click targets remain usable.
- [ ] Send ON in Project A, open Project B (new instance): it is ON without touching Project B.
- [ ] Send OFF in Project B, open Project C: it is OFF without touching Project C.
- [ ] Load previously saved Project A while global preference is OFF: old per-project ON must not turn sharing back on.
- [ ] Switch CABLE/SPARE and reopen FL Studio: last chosen destination is preserved.
- [ ] Confirm unrelated VST3 automation still uses existing parameter ID `desktop`.
- [ ] Close and reopen plugin UI without closing project: current state stays consistent.
- [ ] Run with several SkellCast instances in one process: same global UI state; no disk I/O in audio callback.
- [ ] Ensure no audible difference to pass-through audio, latency or WASAPI routing after UI/preferences update.

## v0.7 final release checklist

- [x] Maintains the existing CABLE/SPARE DSP and WASAPI implementation unchanged.
- [x] Preserves VST3 ID and parameters `send` / `desktop` for older projects.
- [x] CPU throughput non-gating FIFO smoke test added.
- [ ] GitHub Actions Windows Release + CTest must succeed on this exact commit.
- [ ] Render and inspect UI in FL Studio at 100% and high DPI: skull (no key), joined `Skelcast` title, white labels, black background and green accents.
- [ ] OBS record 1–2 minutes with CABLE mode: verify captured signal is normal volume, free of clipping/drops and plays back after the recording is saved.
- [ ] Repeat with SPARE output on a machine with a genuinely separate idle device; OBS must capture the shown endpoint.
- [ ] Verify existing FL Studio projects and global preference across FL Studio restarts, with ON then OFF.
- [ ] Compare FL Studio Master rendered output with Skelcast enabled vs disabled; it must remain unchanged.
- [ ] During a longer session, monitor CPU in FL Studio and Windows Task Manager; watch for dropouts, underruns and stuck shutdown.
- [ ] Confirm multiple windows/instances don't share the same audio route unintentionally.


## v0.8 final visual checks

- [x] Source uses one shaped string `Skellcast` (two L's, no inserted whitespace), and colours glyphs after the fifth letter.
- [x] Skull-only logo, midnight black, white and neon-green palette retained.
- [ ] Confirm exact v0.8 Windows VST3 compile and portable core tests in GitHub Actions.
- [ ] Open the plugin in FL Studio at 100% and high-DPI scaling; visually confirm no title gap, clipping or overlap with skull/subtitle.
- [ ] Confirm CABLE/SPARE and the global ON/OFF persistence still work unchanged.


## Windows release-package validation

- [x] Baseline Windows VST3 artifact inspected: Actions run #43776801697, artifact #14186867360, source commit `04ecc85099c17f3c1302d313015094a70bb99038`.
- [x] Baseline archive and binary SHA-256 values recorded in `docs/RELEASE_BASELINE_2026-11-16.md`; the original Actions artifact remains preserved.
- [ ] Run package verifier regression tests (Python 3.12+).
- [ ] Require exactly one Release `SkellCast.vst3` bundle and one AMD64 PE32+ module.
- [ ] Parse `moduleinfo.json` as strict JSON after string-aware normalization in the staged copy only.
- [ ] Verify product/vendor/version, processor/controller categories and unique class IDs.
- [ ] Generate build provenance, preview-only/readiness notices and SHA-256 manifest.
- [ ] Run pluginval strictness 5 before artifact upload.
- [ ] Confirm the artifact contains one flat VST3 bundle and no nested ZIP or Standalone executable.
- [ ] Confirm the single advertised VST3 program is named `Default` and global sharing remains OFF by default.
- [ ] Confirm the global sharing default and user-facing consent wording remain opt-in.
- [ ] Preserve an existing local package before replacing it.

### Release blockers not cleared by CI

- Vendor URL and support email require owner-approved values.
- JUCE and third-party license notices need review and packaging.
- FL Studio project recall, OBS/WASAPI routing and real pass-through A/B remain manual tests.
- The global per-user audio-sharing toggle must remain opt-in (OFF by default) and its ON behavior must be clearly explained; this packaging change does not alter it.
- Code signing and owner-side install/update/rollback acceptance, target-hardware CPU/latency and long-session tests remain open.


## Private-preview installer / rollback gate

- [ ] Run `scripts/Test-Install-SkellCast.ps1` against the staged Windows package before pluginval/artifact upload.
- [ ] Verify `Install-SkellCast.ps1` is included in the package and covered by SHA256SUMS.
- [ ] Confirm the default destination is per-user `%LOCALAPPDATA%\Programs\Common\VST3`, never machine-wide.
- [ ] Confirm `-WhatIf` performs no writes.
- [ ] Confirm fresh install and repeated idempotent install.
- [ ] Confirm update creates a verified backup before replacement.
- [ ] Confirm rollback restores the exact prior bundle and preserves a backup of the replaced version.
- [ ] Confirm malformed/duplicate JSON, non-finite numbers, path traversal, checksum tampering and invalid existing targets fail closed before writes.
- [ ] Confirm installer never changes global audio-sharing preferences, registry values, FL Studio projects, presets or host state.
- [ ] Owner-side Windows install, FL Studio scan/load, CABLE/SPARE routing, project recall and rollback remain manual acceptance gates.
- [ ] Code signing, license/attribution, vendor URL and support email remain owner approval gates.

## December 5 editor resize acceptance

- [ ] Windows host: verify 245 × 191 default and drag the corner grip at 100%, 125%, 150% and 200% host DPI. Check proportional limits, focus, both buttons and long output names.
- [ ] Confirm state recall and global preferences remain unchanged across resizing and editor reopen.
- [ ] Verify the actual production JUCE editor in the host; simulated endpoint labels are not WASAPI evidence.
