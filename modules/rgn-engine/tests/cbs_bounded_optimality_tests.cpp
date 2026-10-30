#include <rgn/motion/control/navigation_reservation_cbs_search.h>
#include <rgn/motion/control/navigation_reservation_cbs_settings.h>

#include <string>

#include "cbs_optimality_fixture.h"
int main(int argc, char** argv) {
    if (argc != 2)
        return 1;
    const double factor = std::stod(argv[1]);
    const auto settings = rgn::NavigationReservationCbsSettings{}
                              .search(rgn::NavigationReservationCbsSearchAlgorithm::boundedArrival)
                              .factor(factor);
    if (cbs_test::verifyOptimality<1>(settings) || cbs_test::verifyOptimality<2>(settings)
        || cbs_test::verifyOptimality<4>(settings))
        return 1;
    return 0;
}
