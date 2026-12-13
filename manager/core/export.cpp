#include "export.hpp"
#include "project.hpp"

#include <cctype>
#include <fstream>
#include <sstream>
#include <stdexcept>

namespace proteus::host {
namespace {

std::string xml_escape(const std::string& value) {
    std::string out;
    for (const char c : value) {
        switch (c) {
        case '&': out += "&amp;"; break;
        case '<': out += "&lt;"; break;
        case '>': out += "&gt;"; break;
        case '"': out += "&quot;"; break;
        case '\'': out += "&apos;"; break;
        default: out += c; break;
        }
    }
    return out;
}

void write_launcher_metadata(const ProjectMetadata& metadata, const fs::path& path) {
    std::ofstream out(path);
    out << "<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n"
        << "<app><name>" << xml_escape(metadata.title) << "</name><coder>"
        << xml_escape(metadata.author) << "</coder><version>"
        << xml_escape(metadata.version) << "</version><short_description>"
        << xml_escape(metadata.description.substr(0, 64))
        << "</short_description><long_description>"
        << xml_escape(metadata.description)
        << "</long_description></app>\n";
    if (!out) throw std::runtime_error("Cannot write launcher metadata: " + path.string());
}

void make_icon(const fs::path& assets, const fs::path& target, int width, int height,
               const std::map<std::string, std::string>& environment, Log log) {
    auto source = assets / "icon.png";
    if (!fs::is_regular_file(source)) source = assets / "mascot.png";
    if (!fs::is_regular_file(source))
        throw std::runtime_error("Add assets/icon.png (or assets/mascot.png) before exporting launcher metadata");
    if (run({"convert", "-version"}, [](const std::string&){}))
        throw std::runtime_error("ImageMagick convert is required to resize the project icon for this launcher format");
    const auto size = std::to_string(width) + "x" + std::to_string(height);
    const int result = run({"convert", source.string(), "-resize", size,
        "-background", "transparent", "-gravity", "center", "-extent", size,
        target.string()}, std::move(log), environment);
    if (result) throw std::runtime_error("Could not generate launcher icon");
}

void copy_project_content(const fs::path& source, const fs::path& package) {
    for (const auto* name : {"assets", "scenes"}) {
        const auto from = source / name;
        if (fs::is_directory(from))
            fs::copy(from, package / name,
                fs::copy_options::recursive | fs::copy_options::overwrite_existing);
    }
}

fs::path find_executable(const fs::path& build) {
    for (const auto* name : {"proteus_app.rpx", "proteus_game_testbed.rpx",
                             "proteus_app.elf", "proteus_game_testbed.elf",
                             "proteus_app", "proteus_game_testbed"}) {
        const auto candidate = build / name;
        if (!fs::is_regular_file(candidate)) continue;
        std::ifstream file(candidate, std::ios::binary);
        unsigned char magic[4]{};
        file.read(reinterpret_cast<char*>(magic), 4);
        if (file.gcount() == 4 && magic[0] == 0x7f && magic[1] == 'E' &&
            magic[2] == 'L' && magic[3] == 'F') return candidate;
    }
    throw std::runtime_error("No recognized Proteus ELF was produced. Export currently expects the proteus_app or proteus_game_testbed CMake target.");
}

std::map<std::string, std::string> environment_overrides(const Profile& profile) {
    std::map<std::string, std::string> environment;
    std::istringstream lines(profile.environment);
    std::string line;
    while (std::getline(lines, line)) {
        const auto equals = line.find('=');
        if (equals == std::string::npos || equals == 0)
            throw std::runtime_error("SDK environment overrides must use NAME=value");
        environment[line.substr(0, equals)] = line.substr(equals + 1);
    }
    return environment;
}

struct BuildInputs {
    fs::path source;
    fs::path executable;
    ProjectMetadata metadata;
    fs::path output;
    std::map<std::string, std::string> environment;
};

BuildInputs prepare_export(const Workspace& workspace, const Profile& profile,
                           const Project& project, Log log) {
    if (project.source.empty()) throw std::runtime_error("Select a project before exporting");
    if (profile.platform != "wii" && profile.platform != "gamecube" &&
        profile.platform != "wiiu" && profile.platform != "ps3")
        throw std::runtime_error("Console homebrew export currently supports Wii, GameCube, Wii U, and PS3 profiles");
    const auto source = project_source(project.source);
    if (!fs::is_regular_file(profile.toolchain))
        throw std::runtime_error("No usable SDK CMake toolchain detected for " + profile.platform);
    int result = workspace.execute("configure", profile, project, log);
    if (result) throw std::runtime_error("Target configure failed; export was not created");
    result = workspace.execute("build", profile, project, log);
    if (result) throw std::runtime_error("Target build failed; export was not created");

    BuildInputs inputs;
    inputs.source = source;
    inputs.executable = find_executable(workspace.build(profile, project));
    inputs.metadata = load_project_metadata(source);
    auto slug = project.name;
    for (char& c : slug)
        if (!std::isalnum(static_cast<unsigned char>(c)) && c != '-' && c != '_') c = '-';
    if (slug.empty()) slug = "proteus-app";
    inputs.output = workspace.root / "exports" / slug / profile.platform;
    inputs.environment = environment_overrides(profile);
    return inputs;
}

void copy_ps3_content(const fs::path& source, const fs::path& package) {
    const auto usrdir = package / "USRDIR";
    fs::create_directories(usrdir);
    for (const auto* name : {"assets", "scenes"}) {
        const auto from = source / name;
        if (fs::is_directory(from))
            fs::copy(from, usrdir / name,
                fs::copy_options::recursive | fs::copy_options::overwrite_existing);
    }
}

} // namespace

int export_homebrew(const Workspace& workspace, const Profile& profile,
                    const Project& project, Log log) {
    if (project.export_format != "homebrew")
        throw std::runtime_error("Select Homebrew / launcher folder export");
    if (project.source.empty()) throw std::runtime_error("Select a project before exporting");
    if (profile.platform != "wii" && profile.platform != "gamecube" &&
        profile.platform != "wiiu" && profile.platform != "ps3")
        throw std::runtime_error("Homebrew folder export is currently supported for Wii, GameCube, Wii U, and PS3 profiles");
    const auto source = project_source(project.source);
    if (profile.platform != "linux" && !fs::is_regular_file(profile.toolchain))
        throw std::runtime_error("No usable SDK CMake toolchain detected for " + profile.platform);

    int result = workspace.execute("configure", profile, project, log);
    if (result) return result;
    result = workspace.execute("build", profile, project, log);
    if (result) return result;

    const auto executable = find_executable(workspace.build(profile, project));
    const auto metadata = load_project_metadata(source);
    auto slug = project.name;
    for (char& c : slug)
        if (!std::isalnum(static_cast<unsigned char>(c)) && c != '-' && c != '_') c = '-';
    if (slug.empty()) slug = "proteus-app";

    const auto output = workspace.root / "exports" / slug / profile.platform;
    const auto assets = source / "assets";
    const auto environment = [&] {
        std::map<std::string, std::string> env;
        std::istringstream lines(profile.environment);
        std::string line;
        while (std::getline(lines, line)) {
            const auto equals = line.find('=');
            if (equals == std::string::npos || equals == 0)
                throw std::runtime_error("SDK environment overrides must use NAME=value");
            env[line.substr(0, equals)] = line.substr(equals + 1);
        }
        return env;
    }();
    const auto call = [&](Args args) { return run(args, log, environment); };
    fs::create_directories(output);

    if (profile.platform == "wii" || profile.platform == "gamecube") {
        const auto package = output / "apps" / slug;
        fs::create_directories(package);
        result = call({"elf2dol", executable.string(), (package / "boot.dol").string()});
        if (result) return result;
        write_launcher_metadata(metadata, package / "meta.xml");
        make_icon(assets, package / "icon.png", 128, 48, environment, log);
        copy_project_content(source, package);
        log("Exported Homebrew Launcher folder: " + package.string() + " (boot.dol, metadata, icon, assets)\n");
    } else if (profile.platform == "wiiu") {
        const auto package = output / "wiiu" / "apps" / slug;
        fs::create_directories(package);
        const auto launcherBinary = executable.extension() == ".rpx" ? "app.rpx" : "app.elf";
        fs::copy_file(executable, package / launcherBinary, fs::copy_options::overwrite_existing);
        write_launcher_metadata(metadata, package / "meta.xml");
        make_icon(assets, package / "icon.png", 128, 128, environment, log);
        copy_project_content(source, package);
        log("Exported Wii U Homebrew Launcher folder: " + package.string() + " (" + launcherBinary + ", metadata, icon, assets).\n");
        if (executable.extension() == ".rpx") {
            auto wuhbtool = expand_path(profile.sdk) / "tools" / "bin" / "wuhbtool";
            if (!fs::is_regular_file(wuhbtool)) wuhbtool = "wuhbtool";
            const auto content = output / (slug + ".wuhb-content");
            if (fs::exists(content))
                throw std::runtime_error("WUHB staging directory exists; inspect it before retrying: " + content.string());
            const auto icon = content / "icon.png";
            fs::create_directories(content);
            make_icon(assets, icon, 128, 128, environment, log);
            copy_project_content(source, content);
            const auto wuhb = output / (slug + ".wuhb");
            if (fs::exists(wuhb))
                throw std::runtime_error("WUHB export already exists; move or remove it before rebuilding: " + wuhb.string());
            const auto shortName = metadata.title.substr(0, 20);
            result = run({wuhbtool.string(), executable.string(), wuhb.string(),
                "--content=" + content.string(), "--name=" + metadata.title,
                "--short-name=" + shortName, "--author=" + metadata.author,
                "--icon=" + icon.string()}, log, environment);
            if (result) return result;
            fs::remove_all(content);
            log("Exported Aroma WUHB homebrew bundle with icon and content: " + wuhb.string() + "\n");
        } else {
            log("WUHB not emitted: this build did not produce an RPX. Enable the Wii U WUT CMake integration or provide an RPX target.\n");
        }
    } else {
        auto tool = expand_path(profile.sdk) / "bin" / "make_self";
        if (!fs::is_regular_file(tool)) tool = "make_self";
        const auto package = output / "homebrew";
        fs::create_directories(package);
        result = run({tool.string(), executable.string(), (package / (slug + ".self")).string()}, log, environment);
        if (result) return result;
        std::ofstream readme(package / "README.txt");
        readme << metadata.title << "\nPS3 homebrew SELF export. This is not an installable PKG.\n";
        if (!readme) throw std::runtime_error("Cannot write PS3 export information");
        make_icon(assets, package / "ICON0.PNG", 320, 176, environment, log);
        copy_project_content(source, package);
        log("Exported PS3 homebrew SELF folder: " + package.string() + ". PKG/XMB installation is not produced.\n");
    }

    log("Export complete: " + output.string() + "\n");
    return 0;
}

int export_ps3_package(const Workspace& workspace, const Profile& profile,
                       const Project& project, Log log) {
    if (profile.platform != "ps3")
        throw std::runtime_error("Installable package export is currently implemented for PS3 only");
    const auto sdk = expand_path(profile.sdk);
    const auto bin = sdk / "bin";
    const auto makeSelf = bin / "make_self_npdrm";
    const auto packageFinalize = bin / "package_finalize";
    const auto pkgScript = bin / "pkg.py";
    const auto sfoScript = bin / "sfo.py";
    const auto sfoTemplate = bin / "sfo.xml";
    for (const auto& tool : {makeSelf, packageFinalize, pkgScript, sfoScript, sfoTemplate})
        if (!fs::is_regular_file(tool))
            throw std::runtime_error("PS3 homebrew PKG export requires SDK tool: " + tool.string());
    if (run({"python2", "--version"}, [](const std::string&){}))
        throw std::runtime_error("PS3 PKG tools require Python 2; install or configure python2 first");

    auto inputs = prepare_export(workspace, profile, project, log);
    if (fs::exists(inputs.output / (project.name + ".pkg")))
        throw std::runtime_error("Export already exists; move or remove it before rebuilding: " +
                                 (inputs.output / (project.name + ".pkg")).string());
    const auto contentId = "UP0001-" + inputs.metadata.application_id + "_00-0000000000000000";
    const auto staging = inputs.output / (project.name + ".pkg-staging");
    if (fs::exists(staging))
        throw std::runtime_error("Incomplete PS3 package staging directory exists; inspect it before retrying: " + staging.string());
    fs::create_directories(staging / "USRDIR");
    const auto eboot = staging / "USRDIR" / "EBOOT.BIN";
    int result = run({makeSelf.string(), inputs.executable.string(), eboot.string(), contentId},
                     log, inputs.environment);
    if (result) return result;
    make_icon(inputs.source / "assets", staging / "ICON0.PNG", 320, 176,
              inputs.environment, log);
    const auto sfo = staging / "PARAM.SFO";
    result = run({"python2", sfoScript.string(), "--fromxml", "--title",
        inputs.metadata.title, "--appid", inputs.metadata.application_id,
        sfoTemplate.string(), sfo.string()}, log, inputs.environment);
    if (result) return result;
    copy_ps3_content(inputs.source, staging);

    const auto packagePartial = inputs.output / (project.name + ".pkg.partial.gnpdrm.pkg");
    const auto packageFinal = inputs.output / (project.name + ".pkg");
    if (fs::exists(packagePartial))
        throw std::runtime_error("Incomplete PS3 package file exists; inspect it before retrying: " + packagePartial.string());
    result = run({"python2", pkgScript.string(), "--contentid", contentId,
        staging.string() + "/", packagePartial.string()}, log, inputs.environment);
    if (result) return result;
    result = run({packageFinalize.string(), packagePartial.string()}, log, inputs.environment);
    if (result) return result;
    if (!fs::is_regular_file(packagePartial))
        throw std::runtime_error("PS3 package tools returned success without producing a PKG");
    fs::rename(packagePartial, packageFinal);
    fs::remove_all(staging);
    log("Exported PS3 homebrew installation package: " + packageFinal.string() +
        " (content ID " + contentId + "). Device installation was not tested.\n");
    return 0;
}

} // namespace proteus::host
