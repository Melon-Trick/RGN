#include <iostream>

#include "cbs_conflict_rank_graph_fixture.h"
#include "cbs_conflict_rank_selector_fixture.h"
int main() {
    cbs_test::conflict_rank::selectorMasks();
    cbs_test::conflict_rank::rankVariations();
    cbs_test::conflict_rank::cancellation();
    cbs_test::conflict_rank::composition();
    cbs_test::conflict_rank::graphs();
    std::cout << "conflict_masks=64 ranked_variations=4608 full_assessment=6 "
                 "tie_order=passed cancellation=3 owned_compositions=6 "
                 "paired_graphs=768 searches=1536 independent_combinations=393216 "
                 "exact_factor1_identities=384\n";
}
