# C++ style

BeyondTheStars follows one compact convention across all first-party C++ code.
Consistency and discoverability take priority over imitating any single
external project.

## Naming

- Directories, source files, headers and include paths use `lower_snake_case`.
- Namespaces use `lower_snake_case`.
- Classes, structures, enumerations and aliases use `PascalCase`.
- Functions, methods and variables use `camelCase`.
- Compile-time constants use `camelCase` unless an external ABI requires a
  different spelling.
- Preprocessor macros use `UPPER_SNAKE_CASE` and must be limited to ABI,
  portability and include-guard concerns.

The convention applies to code owned by BeyondTheStars. Source snapshots under
integration or SDK directories retain their upstream names and formatting.

## Files and boundaries

- Installed headers live under `native/include/beyond_the_stars`.
- Private headers live under `native/internal/beyond_the_stars`.
- Implementations live under `native/src` and mirror their module hierarchy.
- A public header exposes contracts, not backend implementation details.
- New behavior enters through a focused interface, registry or policy rather
  than a central switch or god object.

The native CMake configuration rejects nonconforming first-party paths and
checks the declared module dependency boundaries.

## Automated formatting

All first-party C and C++ files are formatted by `clang-format` 22
using the repository's root `.clang-format`. CLion discovers this file
automatically; enable **ClangFormat** for the project and use **Reformat Code**.
External integration, SDK and imported algorithm snapshots are excluded.

Apply formatting from PowerShell (the runner discovers CLion's bundled LLVM):

```powershell
.\tools\format\run_clang_format.ps1
```

Verify formatting without modifying files:

```powershell
.\tools\format\run_clang_format.ps1 -Check
```

Linux and CI use the equivalent runner:

```sh
bash tools/format/run_clang_format.sh --check
```

CMake also exposes the IDE-friendly `format` and `format-check` targets. The
same check runs for every pull request.
