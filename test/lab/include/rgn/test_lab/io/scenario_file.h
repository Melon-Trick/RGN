#pragma once

#include <filesystem>
#include <system_error>

namespace rgn::test_lab {

/// Copy the input bytes to the caller-owned run destination, replacing an older
/// capture. Same-file copies are refused without truncating the input. Returns
/// the platform I/O error, with no deletion, retry or directory creation.
/// The caller serializes access; this is a copy, not an atomic publication or
/// a durability guarantee. A failed write can leave a partial destination.
[[nodiscard]] bool copyScenarioFile(const std::filesystem::path& source,
                                    const std::filesystem::path& destination,
                                    std::error_code& error);

} // namespace rgn::test_lab
