#include <beyond_the_stars/navigation/foundation/navigation_types.h>

#include <exception>
#include <iostream>

#include <bts_editor/actors/body.h>

#include "assertions.h"

int main() {
    using namespace bts_editor;
    using editor_tests::require;
    try {
        for (const auto body : {BodyKind::capsule, BodyKind::box})
            for (const float height : {.5F, 2.F, 4.F}) {
                const auto mesh = actorBodyGeometry(body, {1, 2, 3}, .4F, height);
                auto bounds = mesh.front().bounds();
                for (const auto& triangle : mesh) {
                    require(triangle.normal().finite() && triangle.normal().length() > .99F,
                            "degenerate body triangle");
                    bounds = bounds.merged(triangle.bounds());
                }
                const auto expected = actorBounds({1, 2, 3}, .4F, height);
                require((bounds.min - expected.min).length() < 1.e-5F
                            && (bounds.max - expected.max).length() < 1.e-5F,
                        "body differs from native agent dimensions");
            }
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
    return 0;
}
