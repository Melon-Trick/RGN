#include <iostream>

#include "cbs_conflict_rank_graph_fixture.h"
#include "cbs_conflict_rank_selector_fixture.h"
int main() {
    cbs_test::conflict_rank::selectorMasks();
    cbs_test::conflict_rank::cancellation();
    cbs_test::conflict_rank::composition();
    cbs_test::conflict_rank::graphs();
    std::cout << "conflict_masks=64 paid_pair_scans=6 cancellation=3 owned_compositions=6 "
                 "paired_graphs=768 searches=1536 independent_combinations=393216 "
                 "exact_factor1_identities=384\n";
}
