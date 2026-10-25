#include <rgn/test_lab/io/scenario_file.h>

#include <filesystem>
#include <system_error>

#ifdef _WIN32
    // Windows umbrella types must precede the declaration headers.
    // clang-format off
    #include <windows.h>
    #include <winbase.h>
    #include <errhandlingapi.h>
// clang-format on
#endif

namespace rgn::test_lab {

bool copyScenarioFile(const std::filesystem::path& source,
                      const std::filesystem::path& destination,
                      std::error_code& error) {
#ifdef _WIN32
    // Some MinGW versions falsely identify distinct existing files as equal in
    // copy_file's stat-based precheck. Use the platform's wide-path operation;
    // FALSE explicitly permits overwrite, while the OS rejects true self-copies.
    // Keep its failure intact: no remove/retry that could destroy the old input.
    error.clear();
    if (CopyFileW(source.c_str(), destination.c_str(), FALSE))
        return true;
    const auto failure = GetLastError();
    error = std::error_code(static_cast<int>(failure), std::system_category());
    return false;
#else
    return std::filesystem::copy_file(
        source, destination, std::filesystem::copy_options::overwrite_existing, error);
#endif
}

} // namespace rgn::test_lab
