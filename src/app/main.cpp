#include "app/Application.h"

#include <exception>
#include <iostream>

int main() {
    try {
        Application app;
        app.run();
    } catch (const std::exception& error) {
        // Errors no screen could handle end up here (D3).
        std::cerr << "FASTagram stopped: " << error.what() << '\n';
        return 1;
    }
    return 0;
}
