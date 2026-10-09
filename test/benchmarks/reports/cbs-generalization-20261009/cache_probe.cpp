#include "cbs_compact_pair_cache_fixture.h"
#include <exception>
int main() {
    try {
        cbs_test::compact_pair_cache::verify();
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
