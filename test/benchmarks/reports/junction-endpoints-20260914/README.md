# Exact composition endpoints — 14 September 2026

`PathComposer` previously merged positions less than 0.1 mm apart and replaced
the retained action landing with the next segment's origin. `appendConnector`
also discarded a distinct requested endpoint. Only exactly equal positions in
the same volume now share an index. This does not assign invented corridor
support to an explicit connector.

`path-composition` fails before and passes after for X/Y/Z offsets of 0.05 mm,
at the origin and translated by (100, -200, 10). Exact duplicates still merge.
`capture.cpp` linked against the two libraries produces `before.json` and
`after.json`; `endpoints.png` was rendered and inspected. Strict clang-tidy passes
for both changed translation units after adding the missing direct include;
the initial diagnostic is retained.

The full native regression gate passes (`validation.tar.gz/framework`):
functional contracts, all 21 benchmarks with eight alternating control triples,
29 identical streaming captures and the avoidance catalogs. Reference is
`cd3844e1`; candidate is `cdf47cf2` plus this patch. That reference also predates
the separately validated Ground estimate allocation optimization. This campaign
does not establish an accurate WSL wall clock or close REG-002.

The independent corpus comparison uses the exact pre-patch library, SHA-256
`73109fee15908f1f2c817e2ce0f8a4be302a4dac57386164797f90b3d7784ccb`.
Both versions retain 1,536 comparisons, zero lost/malformed routes, zero invalid
origins/query errors, six extra routes and 49 action differences. **Strict
support fails on both versions:** 1,330 / 280,973 points before, 2,110 / 281,877
after. Keeping distinct connector endpoints exposes additional unsupported
indices; no tolerance or support range was relaxed to conceal them. Endpoint
identity is fixed; continuous support of composed routes remains open in
STREAM-001. The archive retains all failures and native captures by phase.

Replay: run `tools/test/run_native_regression.py` with the two builds, and
`test/fixtures/recast-v1.6.0/support-audit-20260914/replay.py --build BUILD
--output OUTPUT` for the strict external audit. Generate the image with
`tools/visualization/render_endpoint_comparison.py before.json after.json endpoints.png`.
