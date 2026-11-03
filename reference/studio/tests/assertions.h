#pragma once
#include <stdexcept>

namespace editor_tests {
inline void require(bool value, const char* message) {
    if (!value)
        throw std::runtime_error(message);
}
} // namespace editor_tests
