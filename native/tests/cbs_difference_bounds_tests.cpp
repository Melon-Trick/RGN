#include <beyond_the_stars/motion/control/reservation_delay_bands.h>

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <exception>
#include <iostream>
#include <memory_resource>
#include <span>
#include <stdexcept>
#include <utility>
#include <vector>

using namespace beyond_the_stars::coordination_detail;
namespace {
using Bound = ReservationDelayBands::Bound;
constexpr Bound maximum = 100;
// Independent full max-plus closure is the reference for the incremental update.
bool close(std::span<Bound> matrix, std::size_t count) {
    for (std::size_t via = 0; via < count; ++via)
        for (std::size_t from = 0; from < count; ++from)
            for (std::size_t to = 0; to < count; ++to) {
                auto& value = matrix[from * count + to];
                value = std::max(value, matrix[from * count + via] + matrix[via * count + to]);
                if (value > maximum || (from == to && value > 0))
                    return false;
            }
    return true;
}
void differential(std::size_t count, std::uint32_t seed) {
    if (count < 2)
        throw std::invalid_argument("differential constraints need two vertices");
    auto* memory = std::pmr::get_default_resource();
    ReservationDelayBands domain(count, static_cast<std::size_t>(maximum), memory);
    std::pmr::vector<Bound> actual(memory);
    domain.initialize(actual);
    std::vector<Bound> expected(actual.begin(), actual.end());
    const auto sample = [&] {
        seed = seed * 1664525U + 1013904223U;
        return seed >> 8U;
    };
    for (std::size_t step = 0; step < 96; ++step) {
        const auto from = sample() % count;
        const auto to = (from + 1 + sample() % (count - 1)) % count;
        const auto gap = static_cast<Bound>(sample() % 202U) - maximum;
        const bool lower = (sample() & 1U) != 0;
        const ReservationDelayBands::Band band =
            lower ? ReservationDelayBands::Band{from, to, 1 - gap, 1 - gap}
                  : ReservationDelayBands::Band{to, from, gap - 1, gap - 1};
        auto candidate = actual;
        auto reference = expected;
        reference[from * count + to] = std::max(reference[from * count + to], gap);
        std::size_t work{};
        const bool accepted = domain.constrain(candidate, band, lower, [&] { ++work; });
        if (accepted != close(reference, count)
            || (accepted && !std::ranges::equal(candidate, reference)))
            throw std::runtime_error("incremental constraint closure differs from full closure");
        if (work == 0 || work > 1 + count * count)
            throw std::runtime_error("one constraint exceeded its quadratic work bound");
        if (accepted) {
            actual = std::move(candidate);
            expected = std::move(reference);
        }
    }
}
void quadraticWork() {
    auto* memory = std::pmr::get_default_resource();
    ReservationDelayBands domain(64, static_cast<std::size_t>(maximum), memory);
    std::pmr::vector<Bound> matrix(memory);
    domain.initialize(matrix);
    std::size_t work{};
    if (!domain.constrain(matrix, {0, 63, -1, 2}, true, [&] { ++work; }) || work != 4097)
        throw std::runtime_error("large constraint update did not use bounded incremental closure");
    std::cout << "64-agent matrix update=" << work << " charged operations; full closure=262144\n";
}
} // namespace
int main() {
    try {
        for (std::size_t count : {2U, 3U, 8U, 12U, 24U, 28U, 64U})
            for (std::uint32_t seed : {17U, 81U, 2209U, 9191U})
                differential(count, seed);
        quadraticWork();
        std::cout << "2688 constraint insertions match full closure, including refusals\n";
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
