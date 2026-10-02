#pragma once
#include <nlohmann/json_fwd.hpp>

namespace rgn_editor {
struct Document;
// Mutates the unpublished document owned by loadDocument; exceptions discard that document.
void decodeEditorScene(const nlohmann::json& data, Document& result);
} // namespace rgn_editor
