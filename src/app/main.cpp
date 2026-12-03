#include "app/Application.h"

#include <exception>
#include <iostream>
#include <string>

// Usage: OOP_Project [--data <folder>]
// --data picks another data folder, so a second copy can run beside the
// first on one computer (to try messages between two computers, B2).
int main(int argc, char** argv) {
    std::string data_dir = "data";
    for (int i = 1; i + 1 < argc; ++i) {
        if (std::string(argv[i]) == "--data") {
            data_dir = argv[i + 1];
        }
    }
    try {
        Application app(data_dir);
        app.run();
    } catch (const std::exception& error) {
        // Errors no screen could handle end up here (D3).
        std::cerr << "FASTagram stopped: " << error.what() << '\n';
        return 1;
    }
    return 0;
}
