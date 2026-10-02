#pragma once
#include <chrono>
#include <ratio>
namespace rgn_editor {
inline double elapsedMilliseconds(std::chrono::steady_clock::time_point start) {
    return std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - start)
        .count();
}
} // namespace rgn_editor
