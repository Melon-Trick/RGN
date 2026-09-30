#include <filesystem>
#include <fstream>
#include <stdexcept>
#include <system_error>

#include <bts_editor/framework/io/json_file.h>
#include <nlohmann/json.hpp>
#include <nlohmann/json_fwd.hpp>
#ifdef _WIN32
    // Windows umbrella types must precede the declaration header.
    // clang-format off
    #include <windows.h>
    #include <winbase.h>
    #include <errhandlingapi.h>
// clang-format on
#endif

namespace bts_editor {
void writeJson(const nlohmann::json& data, const std::filesystem::path& path) {
    auto temporary = path;
    temporary += ".tmp";
    {
        std::ofstream output(temporary);
        output << data.dump() << '\n';
        output.close();
        if (!output)
            throw std::runtime_error("Ecriture impossible");
    }
#ifdef _WIN32
    if (!MoveFileExW(
            temporary.c_str(), path.c_str(), MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH)) {
        const auto error = GetLastError();
        throw std::filesystem::filesystem_error(
            "Remplacement atomique du fichier refuse",
            temporary,
            path,
            std::error_code(static_cast<int>(error), std::system_category()));
    }
#else
    std::filesystem::rename(temporary, path);
#endif
}
} // namespace bts_editor
