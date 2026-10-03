#include "cbs_optimality_fixture.h"
int main() {
    if (const auto result = cbs_test::verifyOptimality<3>(); result != 0)
        return result;
    return cbs_test::verifyOptimality<4>();
}
