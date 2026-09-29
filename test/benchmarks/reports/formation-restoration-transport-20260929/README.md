# Formation restoration diagnostic transport

ABI 1.118 adds an independent optional restoration diagnostic to moving formation
results in C++, C, Java and Studio JSON. No movement algorithm changes in this lot.
The C output preserves its 104-byte historical prefix; partial tails from 105 to
119 bytes are rejected without writes. Full output is 120 bytes, with unchanged
function identities and dispatch size.

Windows ARM64 Release: **16/16 targeted native contracts and Java `check` /
`nativeTest` pass**, in 35.40 seconds after the coherent incremental build.
Five changed C++ translation units pass clang-tidy. Tests cover tail canaries,
each partial output size, non-default diagnostic copy/move, default native/Java
transport, the legacy Java constructor, Engine consumers and Studio reports.
Non-default end-to-end restoration outcomes await the separate algorithm lot.

The initial run rebuilt all consumers in 164.60 seconds and passed 15/16 tests.
Its only refusal was the numeric default guard: four zero output fields were
added to the result initializer. That single baseline entry was classified and
updated; no policy default or validation threshold changed. Both runs and logs
remain in `validation.tar.xz`, with hashes in `manifest.json`.

Reproduce with the archived `restoration-transport-policy.json` through
`tools/test/development.py --scope restoration-transport --policy <policy>`.
This transport validation is not a closure of physical formations or PLAN-001.
