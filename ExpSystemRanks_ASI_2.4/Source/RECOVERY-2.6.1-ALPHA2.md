# ESR 2.6.1 Alpha 2 — failure isolation review
- Single game-thread dispatch point after worker recovery and XP. Source scan deferred to validated live pawn. Incomplete scans never publish new manager bindings; scan no longer counts as a second XP sample.
- Quarantined Tick restoration no longer freezes the worker. Immutable original target handles late callbacks; claim request before inspecting mutable job fields. Timeout of queued job uses wall clock; running job cannot safely be cancelled.
- Known executable with unavailable Tick signature can still resolve reference address if all other signatures and profile vector agree. Dispatch still rejects unverified entry; no general detour acceptance.
- MCM discovery independent of rank and UI. Cleaner cache includes object identity/serial and checks actor validity before cached reads. Settings generation must match XP for ready UI. Language failure scoped to function binding.
- Expensive diagnostic layout scans and tree dumps moved to manual F7. Removed recognition caps in reflection. F7 edge-triggered rather than blocking on held key.
- Existing balance, death policy, save handling, UI geometry and known profile checks preserved.
- Unresolved: actual user invalid source, patched Tick bytes, 2.4 Blueprint threshold issue, name resolver fault and true stuck executing game-thread callback. Candidate, not confirmation of fixes on Windows.

- Publish the Tick request only after successful installation, with actual helper injection test. MCM validates stable values before optional migration; a failed rollback quarantines the cleaner. Validate live XP source binding/context before final commit. Retry pacing measured from scan completion.
