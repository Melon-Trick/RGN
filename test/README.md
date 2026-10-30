# Validation laboratory

`test` contains product-level validation infrastructure, not installed library
code. Unit and focused integration tests remain in `modules/rgn-engine/tests`.

```text
test/
├── lab/             closed-loop navigation and physics runner
└── integrations/    pinned, source-integrated test infrastructure
```

The laboratory runs the production `RGN::Native` target against a
deterministically generated 3D terrain. Jolt supplies an independent physical
world; JSON/NDJSON records the geometry, paths, physical states and metrics.
Navigation Studio under `modules/rgn-studio` is the visual workbench.
Nothing in this directory is linked into the installed native package.

See [lab/README.md](lab/README.md) for execution and pass/fail semantics.
