# Integrated module provenance

These sources are compiled as internal Nav3D modules. They are not exposed as
separate products through the supported API, package-manager dependencies,
submodules or nested Git repositories. Their upstream identity remains recorded
for licence compliance, auditing and controlled upgrades.

| Directory | Upstream | Commit | Licence |
|---|---|---|---|
| `avoidance/rvo3d` | https://github.com/snape/RVO2-3D | `4211e0255f45109b27656681e8075b28008c8e22` | Apache-2.0 |
| `ground/recast` | https://github.com/recastnavigation/recastnavigation | `9f4ce64458dfae86e1239c525ddc219c4e9e06f1` | zlib |
| `spatial/morton` | inherited from the Nav3D upstream tree | see Nav3D Git history | MIT |

Only the required library sources, public headers, licence and upstream README are
kept. Examples, demos, tests, CI files, package metadata and nested `.git`
directories are intentionally omitted.
