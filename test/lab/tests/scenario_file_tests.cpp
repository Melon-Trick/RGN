#include <rgn/test_lab/io/scenario_file.h>

#include <exception>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <string>
#include <system_error>

#ifdef _WIN32
    // Windows umbrella types must precede the declaration headers.
    // clang-format off
    #include <windows.h>
    #include <fileapi.h>
    #include <handleapi.h>
// clang-format on
#endif

namespace {

void require(bool condition, const char* message) {
    if (!condition)
        throw std::runtime_error(message);
}

void write(const std::filesystem::path& path, const std::string& bytes) {
    std::ofstream stream(path, std::ios::binary | std::ios::trunc);
    stream.write(bytes.data(), static_cast<std::streamsize>(bytes.size()));
    stream.close();
    require(static_cast<bool>(stream), "fixture file write failed");
}

std::string read(const std::filesystem::path& path) {
    std::ifstream stream(path, std::ios::binary);
    require(static_cast<bool>(stream), "fixture file read failed");
    std::ostringstream bytes;
    bytes << stream.rdbuf();
    require(!stream.bad() && static_cast<bool>(bytes), "fixture bytes could not be read");
    return bytes.str();
}

} // namespace

int main(int argc, char** argv) {
    if (argc != 2)
        return 2;
    try {
        namespace fs = std::filesystem;
        using rgn::test_lab::copyScenarioFile;
        const fs::path directory(argv[1]);
        fs::create_directories(directory);
        const auto source = directory / "source.json";
        const auto destination = directory / "scenario.json";
        std::string original = "{\"binary\":\"";
        original.push_back('\0');
        original += "\"}\r\n";
        write(source, original);
        std::error_code error;
        require(copyScenarioFile(source, destination, error) && !error,
                "first capture or overwrite of a previous run failed");
        require(read(destination) == original && read(source) == original,
                "capture must retain exact bytes and preserve its source");

        write(destination, "older and longer destination bytes must disappear");
        error = std::make_error_code(std::errc::invalid_argument);
        require(copyScenarioFile(source, destination, error) && !error,
                "second capture must overwrite and clear a previous error");
        require(read(destination) == original, "overwrite retained stale trailing bytes");

        const auto unicode = directory / fs::path(u8"sc\u00e8ne-\u822a.json");
        write(source, "new scenario\n");
        require(copyScenarioFile(source, unicode, error) && !error, "Unicode capture failed");
        require(read(unicode) == "new scenario\n", "updated scenario bytes were lost");

        for (const auto& alias : {source, directory / "." / "source.json"}) {
            require(!copyScenarioFile(source, alias, error) && static_cast<bool>(error),
                    "same-file capture must be refused");
            require(read(source) == "new scenario\n", "same-file refusal truncated the input");
        }
        const auto hardLink = directory / "source-link.json";
        fs::remove(hardLink);
        fs::create_hard_link(source, hardLink);
        require(!copyScenarioFile(source, hardLink, error) && static_cast<bool>(error),
                "hard-link self-copy must be refused");
        require(read(source) == "new scenario\n", "hard-link refusal truncated the input");
        fs::remove(hardLink);

        for (const auto& missing : {directory / "absent.json", directory}) {
            require(!copyScenarioFile(missing, destination, error) && static_cast<bool>(error),
                    "invalid source must report an I/O error");
            require(read(destination) == original, "invalid source destroyed previous capture");
        }
        require(!copyScenarioFile(source, directory, error) && static_cast<bool>(error),
                "directory destination must be refused");
        require(!copyScenarioFile(source, directory / "missing-parent" / "scenario.json", error)
                    && static_cast<bool>(error),
                "copy must not silently create destination parents");
        require(read(source) == "new scenario\n", "failure modified the input");
#ifdef _WIN32
        require(SetFileAttributesW(destination.c_str(), FILE_ATTRIBUTE_READONLY) != 0,
                "fixture cannot make the destination read-only");
        const bool readOnlyRefused =
            !copyScenarioFile(source, destination, error) && error.value() == ERROR_ACCESS_DENIED;
        const bool attributesRestored =
            SetFileAttributesW(destination.c_str(), FILE_ATTRIBUTE_NORMAL) != 0;
        require(readOnlyRefused && attributesRestored && read(destination) == original,
                "read-only destination must be refused without deletion or retry");

        const auto handle = CreateFileW(destination.c_str(),
                                        GENERIC_READ,
                                        FILE_SHARE_READ,
                                        nullptr,
                                        OPEN_EXISTING,
                                        FILE_ATTRIBUTE_NORMAL,
                                        nullptr);
        require(handle != INVALID_HANDLE_VALUE, "fixture cannot hold a destination reader");
        const bool lockedRefused = !copyScenarioFile(source, destination, error)
                                   && error.value() == ERROR_SHARING_VIOLATION;
        const bool closed = CloseHandle(handle) != 0;
        require(lockedRefused && closed && read(destination) == original,
                "locked destination must report the platform error and preserve its bytes");
#endif
        std::cout << "Exact/repeated capture, Unicode, self-copy aliases and I/O refusals passed\n";
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
    return 0;
}
