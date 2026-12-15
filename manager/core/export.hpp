#pragma once

#include "host.hpp"

namespace proteus::host {

/** Build a supported console target and stage its homebrew launcher folder. */
int export_homebrew(const Workspace& workspace, const Profile& profile,
                    const Project& project, Log log);
int export_ps3_package(const Workspace& workspace, const Profile& profile,
                       const Project& project, Log log);
/** Build the bundled sample and package a development APK through Gradle. */
int export_android_apk(const Workspace& workspace, const Profile& profile,
                       const Project& project, Log log);
/** Build and stage a runnable Linux sample folder with its resources. */
int export_desktop_folder(const Workspace& workspace, const Profile& profile,
                          const Project& project, Log log);

}
