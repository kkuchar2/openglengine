#pragma once

#include <spdlog/spdlog.h>

namespace engine::log {

/// Installs the engine's default logger. Safe to call more than once.
void init();

} // namespace engine::log
