#include <rgn/framework/math/binary32_affine_rounding.h>

#include <cfenv>
#include <cmath>
#include <exception>
#include <iostream>
#include <limits>
#include <stdexcept>

namespace {
void require(bool value, const char* message) {
    if (!value)
        throw std::runtime_error(message);
}
class RoundingScope final {
public:
    RoundingScope() : original_(std::fegetround()) {}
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
int main() {
    try {
        RoundingScope restore;
        require(std::fesetround(FE_TONEAREST) == 0, "nearest available");
        const float origin = -0x1.0563b8p4F, factor = 0x1.da023ep0F, multiplier = 0x1.111112p-6F;
        const float product = factor * multiplier, sum = origin + product;
        constexpr double halfSpacing = 0x1p-20;
        const auto certify = [&](double bound) {
            return rgn::framework_detail::withinBinary32AffineRoundingBound(
                origin, factor, multiplier, product, sum, bound);
        };
        const double smaller = std::nextafter(halfSpacing, 0.);
        for (int mode : {FE_TONEAREST, FE_DOWNWARD, FE_UPWARD, FE_TOWARDZERO}) {
            require(std::fesetround(mode) == 0, "rounding mode available");
            require(certify(halfSpacing),
                    "exact midpoint belongs to unchanged closed rounding bound");
            require(!certify(smaller), "even one binary64 ULP less must refuse; no epsilon");
            require(std::fegetround() == mode, "predicate preserves caller rounding mode");
        }
        for (float invalid :
             {std::numeric_limits<float>::infinity(), std::numeric_limits<float>::quiet_NaN()})
            require(!rgn::framework_detail::withinBinary32AffineRoundingBound(
                        invalid, factor, multiplier, product, sum, halfSpacing),
                    "nonfinite primitives refuse");
        for (double invalid : {0.,
                               -1.,
                               std::numeric_limits<double>::infinity(),
                               std::numeric_limits<double>::quiet_NaN()})
            require(!certify(invalid), "unsupported addition bounds refuse");
        std::cout << "Binary32 affine rounding exact boundary and rounding-mode contracts passed\n";
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
