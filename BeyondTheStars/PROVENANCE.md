# Integrated module provenance

These sources are compiled directly into the single BeyondTheStars library.
They are not exposed as separate products, package-manager dependencies,
submodules or nested Git repositories. Their upstream identity remains recorded
for licence compliance, auditing and controlled upgrades.

| Directory | Upstream | Commit | Licence |
|---|---|---|---|
| `Avoidance/RVO2` | https://github.com/snape/RVO2-3D | `4211e0255f45109b27656681e8075b28008c8e22` | Apache-2.0 |
| `Ground/Recast` | https://github.com/recastnavigation/recastnavigation | `9f4ce64458dfae86e1239c525ddc219c4e9e06f1` | zlib |
| `Spatial/Morton` | inherited from the Nav3D upstream tree | see Nav3D Git history | MIT |

The portable surface provider is a clean C++20 rewrite informed by the section,
edge-tile and oriented-normal model evaluated from
[`darbycostello/TileNav`](https://github.com/darbycostello/TileNav) commit
`e166d2fdc5c40ff654012d5d099d1b3c4c4e6420` (MIT). No Unreal source, generated
header, asset or module glue from TileNav is compiled or vendored.

Only the required library sources, public headers, licence and upstream README are
kept. Examples, demos, tests, CI files, package metadata and nested `.git`
directories are intentionally omitted.
