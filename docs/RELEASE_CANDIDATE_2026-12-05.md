# Consolidated release candidate — 2026-12-05

Base: b8a514e48e988bf25db277483edc06238e3736c9 (draft PR #9; Windows VST3 Only run 47172764115 passed; preview artifact not uploaded). All 11 branch names inspected, including main and the base branch.

- PRs #4, #6, #7, #8 and #9: inherited as the base ancestry. Keep newer packaging, realtime-safe persistence, installer junction checks and stale WASAPI route checks.
- PR #5: both malformed metadata guards and corresponding tests already exist in the base. No duplicate implementation.
- PR #2: restore missing denormal-safe FIFO and its three assertions from the historical branch. Existing FIFO implementation and stress/throughput tests otherwise unchanged.
- PR #1: recover five state/UI source-contract tests under packaging/tests so the existing Windows CI discovery runs them. Preserve global preference behavior and IDs.
- Quick4 rollout: recover pinned preflight configuration and repository instructions. CMake blob matches the inspected original; adapter remains needed, not a native screenshot pass.
- Original manifest branch / closed PR #3: superseded by the later verifier, baseline documentation and installer. Do not reintroduce duplicate tools/ packaging paths or older workflow.

Preserve all historical refs until this exact candidate has passed CI and owner acceptance. Main untouched. No UI redesign, parameter changes, VST3 identity changes or commercial publication. Real Windows/FL Studio/OBS/Discord output switching, sustained streaming, pass-through audio, native Quick4 screenshots, target CPU and release owner gates remain outstanding.
