#include "VisualizerApp.hpp"
#include <iostream>

int main() {
    try {
        VisualizerApp app;
        app.run();
    } catch (const std::exception& e) {
        std::cerr << "[FATAL ERROR] " << e.what() << '\n';
        return -1;
    }
    return 0;
}