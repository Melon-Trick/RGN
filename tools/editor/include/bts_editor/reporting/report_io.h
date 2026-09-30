#pragma once
#include <filesystem>

namespace bts_editor {
struct Document;
class Runner;
// One self-contained JSON: original scene, per-agent outcomes and first failures.
void saveRunReport(const Document& document,
                   const Runner& runner,
                   const std::filesystem::path& path,
                   bool includeGeometry = false);
} // namespace bts_editor
