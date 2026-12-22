#include "project_manager_app.hpp"

#include <exception>
#include <iostream>
#include <string>
#include <utility>

int main(int argc, char** argv) {
    try {
        int frame_limit = 0;
        std::filesystem::path editor_project;
        std::filesystem::path project_to_open;
        for (int index = 1; index < argc; ++index) {
            const std::string argument = argv[index];
            if (argument == "--help") {
                std::cout << "Usage: proteus-project-manager [--frames COUNT] [--editor PROJECT_ROOT | --open PROJECT_ROOT]\n";
                return 0;
            }
            if (argument == "--editor" && index + 1 < argc) {
                editor_project = argv[++index];
                if (editor_project.empty()) throw std::runtime_error("--editor requires a project root");
                continue;
            }
            if (argument == "--open" && index + 1 < argc) {
                project_to_open = argv[++index];
                if (project_to_open.empty()) throw std::runtime_error("--open requires a project root");
                continue;
            }
            if (argument == "--frames" && index + 1 < argc) {
                frame_limit = std::stoi(argv[++index]);
                if (frame_limit < 1) throw std::runtime_error("--frames must be positive");
                continue;
            }
            throw std::runtime_error("Unknown argument: " + argument);
        }
        if (!editor_project.empty() && !project_to_open.empty())
            throw std::runtime_error("Use either --editor or --open, not both");
        ProjectManagerApp app;
        return app.run(frame_limit, std::move(editor_project), std::move(project_to_open));
    } catch (const std::exception& error) {
        std::cerr << "Proteus Project Manager: " << error.what() << '\n';
        return 1;
    }
}
