#include "project_manager_app.hpp"

#include <exception>
#include <iostream>
#include <string>

int main(int argc, char** argv) {
    try {
        int frame_limit = 0;
        for (int index = 1; index < argc; ++index) {
            const std::string argument = argv[index];
            if (argument == "--help") {
                std::cout << "Usage: proteus-project-manager [--frames COUNT]\n";
                return 0;
            }
            if (argument == "--frames" && index + 1 < argc) {
                frame_limit = std::stoi(argv[++index]);
                if (frame_limit < 1) throw std::runtime_error("--frames must be positive");
                continue;
            }
            throw std::runtime_error("Unknown argument: " + argument);
        }
        ProjectManagerApp app;
        return app.run(frame_limit);
    } catch (const std::exception& error) {
        std::cerr << "Proteus Project Manager: " << error.what() << '\n';
        return 1;
    }
}
