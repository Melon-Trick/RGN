#include <exception>
#include <iostream>

#include "scene_edit_contracts.h"

int main() {
    try {
        editor_tests::sceneEditContracts();
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
    return 0;
}
