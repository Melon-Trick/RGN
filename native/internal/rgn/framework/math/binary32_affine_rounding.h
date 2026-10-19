#pragma once
namespace rgn::framework_detail {
/// Exact comparison of |sum-origin-factor*multiplier| against
/// |product-factor*multiplier|+additionBound. This value predicate does not
/// establish that product/sum were actually published: that is the caller's
/// separate integration-identity contract. Inputs are finite IEEE binary32;
/// additionBound is a finite binary64 absolute addition-error bound in [2^-150,2^103];
/// the position consumer supplies a float-neighbour half-spacing.
/// Invalid inputs decline. No allocation, callback, retained state or rounding
/// mode mutation; ambient binary32 subnormal flushing does not change decoding.
[[nodiscard]] bool withinBinary32AffineRoundingBound(float origin,
                                                     float factor,
                                                     float multiplier,
                                                     float product,
                                                     float sum,
                                                     double additionBound) noexcept;
} // namespace rgn::framework_detail
