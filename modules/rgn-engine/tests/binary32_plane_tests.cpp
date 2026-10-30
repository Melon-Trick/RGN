#include <rgn/framework/math/binary32_plane_intersection.h>

#include <array>
#include <bit>
#include <cfenv>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <limits>
#include <sstream>
#include <string>

namespace {
bool environment() {
    const int original = std::fegetround();
    bool ok = true;
    for (int mode : {FE_UPWARD, FE_DOWNWARD, FE_TOWARDZERO}) {
        if (std::fesetround(mode) != 0)
            ok = false;
        else
            ok &= !rgn::framework_detail::Binary32PlaneIntersection::admit()
                  && std::fegetround() == mode;
    }
    ok &= std::fesetround(original) == 0;
    return ok;
}
} // namespace

int main() {
    using rgn::framework_detail::Binary32PlaneIntersection;
    const auto construction = Binary32PlaneIntersection::admit();
    if (!construction)
        return 1;
    const auto path =
        std::filesystem::path(__FILE__).parent_path() / "data/binary32_plane_intersection.csv";
    std::ifstream input(path);
    if (!input)
        return 2;
    std::string line;
    int cases{}, failures{};
    while (std::getline(input, line)) {
        for (auto& character : line)
            if (character == ',')
                character = ' ';
        std::istringstream row(line);
        std::array<std::uint32_t, 6> bits{};
        for (auto& value : bits)
            if (!(row >> value))
                return 3;
        const auto result = construction->coordinate(std::bit_cast<float>(bits[0]),
                                                     std::bit_cast<float>(bits[1]),
                                                     std::bit_cast<float>(bits[2]),
                                                     std::bit_cast<float>(bits[3]),
                                                     std::bit_cast<float>(bits[4]));
        if (!result || std::bit_cast<std::uint32_t>(*result) != bits[5]) {
            ++failures;
            std::cerr << "rational plane construction mismatch at case " << cases << '\n';
        }
        ++cases;
    }
    const float infinity = std::numeric_limits<float>::infinity();
    const float nan = std::numeric_limits<float>::quiet_NaN();
    const bool invalid = !construction->coordinate(1, 1, 0, 1, 1)
                         && !construction->coordinate(0, 1, 0, 1, 2)
                         && !construction->coordinate(0, infinity, 0, 1, 1)
                         && !construction->coordinate(0, 1, nan, 1, .5F);
    std::cout << "Rational oracle cases=" << cases << " failures=" << failures << '\n';
    // Fixed version of the independent Fraction/RNE fixture, including ties,
    // subnormal signed zero and catastrophic cancellation; not a runtime budget.
    return cases == 12053 && failures == 0 && invalid && environment() ? 0 : 4;
}
