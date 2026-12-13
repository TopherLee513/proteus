#pragma once

#include "host.hpp"

namespace proteus::host {

/** Build a supported console target and stage its homebrew launcher folder. */
int export_homebrew(const Workspace& workspace, const Profile& profile,
                    const Project& project, Log log);
int export_ps3_package(const Workspace& workspace, const Profile& profile,
                       const Project& project, Log log);

}
