#include "Engine.hpp"

#include <iostream>
#include <cstdlib>

int main() {
    try {
        Engine engine;
        return engine.run();
    } catch (const std::exception& e) {
        std::cerr << "Fatal error: " << e.what() << std::endl;
        return EXIT_FAILURE;
    }
}
