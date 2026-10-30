#include <rgn/motion/constraints/float_lattice.h>
#include <rgn/navigation/foundation/navigation_types.h>

#include <array>
#include <bit>
#include <cfenv>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <exception>
#include <iostream>
#include <limits>
#include <stdexcept>
#include <vector>
namespace {
struct MutableCertificate {
    bool operator()(rgn::Vec3);
};
struct WrongArgument {
    bool operator()(int);
};
static_assert(rgn::motion_detail::FloatLatticeCertificate<MutableCertificate>);
static_assert(!rgn::motion_detail::FloatLatticeCertificate<WrongArgument>);

// Frozen slow coordinate oracle: independent of the production row cache.
// Compare complete bit streams, then observe callback order at early exits.
template <class Certificate>
bool visitReferenceLattice(rgn::Vec3 origin, int extent, Certificate&& certificate) {
    const auto shift = [](float value, int count) {
        const auto direction = count < 0 ? -std::numeric_limits<float>::infinity()
                                         : std::numeric_limits<float>::infinity();
        for (int i = 0; i < std::abs(count); ++i)
            value = std::nextafter(value, direction);
        return value;
    };
    for (int x = -extent; x <= extent; ++x)
        for (int y = -extent; y <= extent; ++y)
            for (int z = -extent; z <= extent; ++z)
                if (certificate(
                        rgn::Vec3{shift(origin.x, x), shift(origin.y, y), shift(origin.z, z)}))
                    return true;
    return false;
}
using namespace rgn;
using namespace rgn::motion_detail;
using Bits = std::array<std::uint32_t, 3>;
struct CallbackFailure {};
Bits bits(Vec3 p) {
    return {std::bit_cast<std::uint32_t>(p.x),
            std::bit_cast<std::uint32_t>(p.y),
            std::bit_cast<std::uint32_t>(p.z)};
}
template <int E>
void check(Vec3 p) {
    std::vector<Bits> before, after;
    visitReferenceLattice(p, E, [&](Vec3 v) {
        before.push_back(bits(v));
        return false;
    });
    visitFloatLattice<E>(p, [&](Vec3 v) {
        after.push_back(bits(v));
        return false;
    });
    if (before != after)
        throw std::runtime_error("coordinate stream differs");
    for (auto stop : std::array<std::size_t, 3>{0, before.size() / 2, before.size() - 1}) {
        std::size_t calls = 0;
        const bool found = visitFloatLattice<E>(p, [&](Vec3 v) {
            if (bits(v) != before.at(calls))
                throw std::runtime_error("early stream");
            return calls++ == stop;
        });
        if (!found || calls != stop + 1)
            throw std::runtime_error("early stop count");
        calls = 0;
        bool caught = false;
        try {
            visitFloatLattice<E>(p, [&](Vec3 v) {
                if (bits(v) != before.at(calls))
                    throw std::logic_error("exception stream");
                if (calls++ == stop)
                    throw CallbackFailure{};
                return false;
            });
        } catch (const CallbackFailure&) {
            caught = true;
        }
        if (!caught || calls != stop + 1)
            throw std::logic_error("callback exception count");
    }
}
unsigned coordinateCorpus() {
    const auto f = [](std::uint32_t u) { return std::bit_cast<float>(u); };
    const std::array<std::uint32_t, 18> specials{0,
                                                 0x80000000,
                                                 1,
                                                 0x80000001,
                                                 0x007fffff,
                                                 0x00800000,
                                                 0x807fffff,
                                                 0x80800000,
                                                 0x3f800000,
                                                 0xbf800000,
                                                 0x7f7fffff,
                                                 0xff7fffff,
                                                 0x7f800000,
                                                 0xff800000,
                                                 0x7fc00001,
                                                 0xffc00002,
                                                 0x7f800001,
                                                 0xff800001};
    unsigned checked = 0;
    for (auto u : specials)
        for (auto v : specials) {
            Vec3 p{f(u), f(v), f(u ^ v)};
            check<0>(p);
            check<1>(p);
            check<4>(p);
            ++checked;
        }
    std::uint32_t seed = 0x98473612;
    auto next = [&]() {
        seed ^= seed << 13;
        seed ^= seed >> 17;
        seed ^= seed << 5;
        return f(seed);
    };
    for (unsigned i = 0; i < 512; ++i) {
        Vec3 p{next(), next(), next()};
        check<1>(p);
        check<4>(p);
        check<5>(p);
        ++checked;
    }
    return checked;
}

class RoundingScope {
public:
    RoundingScope() : original_(std::fegetround()) {
        if (original_ < 0)
            throw std::runtime_error("floating environment unavailable");
    }
    ~RoundingScope() {
        static_cast<void>(std::fesetround(original_));
    }
    RoundingScope(const RoundingScope&) = delete;
    RoundingScope& operator=(const RoundingScope&) = delete;
    RoundingScope(RoundingScope&&) = delete;
    RoundingScope& operator=(RoundingScope&&) = delete;

private:
    int original_;
};
} // namespace
int main() try {
    const RoundingScope restore;
    unsigned checked = 0;
    for (int mode : {FE_TONEAREST, FE_DOWNWARD, FE_UPWARD, FE_TOWARDZERO}) {
        if (std::fesetround(mode) != 0)
            throw std::runtime_error("rounding mode unavailable");
        checked += coordinateCorpus();
    }
    std::cout << "ordered_stream_cases=" << checked
              << " rounding_modes=4 early_stops_and_exceptions=passed\n";
    return 0;
} catch (const std::exception& error) {
    std::cerr << error.what() << '\n';
    return 1;
}
