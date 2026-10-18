#include <cstdlib>
#include <exception>
#include <iostream>

#include "trajectory_position_fixture.h"

int main() {
    try {
        trajectory_position_test::verify();
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return EXIT_FAILURE;
    }
    return EXIT_SUCCESS;
}
