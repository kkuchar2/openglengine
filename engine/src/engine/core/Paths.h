#pragma once

#include <filesystem>

namespace engine::paths {

/// Directory containing the running executable. Assets are resolved relative to it,
/// so the application works no matter what the current working directory is.
std::filesystem::path executableDir();

} // namespace engine::paths
