#include <array>
#include <cstddef>
#include <cstdlib>
#include <exception>
#include <iostream>

#include <rgn_test/ground_jump/fixture.h>

namespace {
using namespace rgn_test::ground_jump;
void exercise(Outcome outcome, const Scene& scene) {
    const char* stage = "prepare";
    try {
        Journey journey{scene};
        stage = "approach";
        const auto pending = journey.approach();
        stage = "flight/landing";
        if (journey.fly(pending, outcome)) {
            stage = "finish";
            journey.finish();
        }
    } catch (...) {
        std::cerr << "stage=" << stage << " outcome=" << static_cast<int>(outcome)
                  << " scale=" << scene.scale << " offset=" << scene.offset
                  << " rotated=" << scene.rotated << " reverse=" << scene.reverse << '\n';
        throw;
    }
}
} // namespace

int main() {
    try {
        std::cerr << std::hexfloat;
        std::array<std::size_t, 5> counts{};
        for (const auto outcome : {Outcome::arrival,
                                   Outcome::unsupportedLanding,
                                   Outcome::unknownLanding,
                                   Outcome::wrongLanding,
                                   Outcome::cancelled})
            for (float scale : {.5F, 1.F, 2.F})
                for (float offset : {-32.F, 32.F})
                    for (bool rotated : {false, true})
                        for (bool reverse : {false, true}) {
                            exercise(outcome, {scale, offset, rotated, reverse});
                            ++counts[static_cast<std::size_t>(outcome)];
                        }
        std::cout << "generated_ground_jump_arrivals=" << counts[0]
                  << " unsupported_landing=" << counts[1] << " unknown_landing=" << counts[2]
                  << " wrong_landing=" << counts[3] << " cancelled=" << counts[4] << '\n';
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return EXIT_FAILURE;
    }
}
