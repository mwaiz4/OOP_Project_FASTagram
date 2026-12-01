#include "app/Application.h"

#include <cstring>
#include <exception>
#include <iostream>
#include <string>

// Usage: FASTagram [--data <folder>] [--screenshots <folder>]
int main(int argc, char** argv) {
    std::string data_dir = "data";
    std::string screenshot_dir;
    for (int i = 1; i + 1 < argc; ++i) {
        if (std::strcmp(argv[i], "--data") == 0) {
            data_dir = argv[++i];
        } else if (std::strcmp(argv[i], "--screenshots") == 0) {
            screenshot_dir = argv[++i];
        }
    }
    try {
        Application app(data_dir, screenshot_dir);
        app.run();
    } catch (const std::exception& error) {
        // Errors no screen could handle end up here (D3).
        std::cerr << "FASTagram stopped: " << error.what() << '\n';
        return 1;
    }
    return 0;
}
