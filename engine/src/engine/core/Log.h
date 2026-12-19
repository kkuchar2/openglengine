#pragma once

#include <spdlog/spdlog.h>

#include <cstdint>
#include <string>
#include <vector>

namespace engine::log {

/// Installs the engine's default logger (console + in-memory history). Safe to call more than once.
void init();

struct Entry {
    spdlog::level::level_enum level = spdlog::level::info;
    std::string text; ///< Formatted, without the trailing newline.
};

/// The most recent log messages (bounded), for the editor console. Thread-safe.
class History {
public:
    static constexpr std::size_t kCapacity = 5000;

    /// Copies the entries into `out` if anything changed since `version`; returns the current version.
    std::uint64_t copyIfChanged(std::uint64_t version, std::vector<Entry>& out) const;
    void clear();
};

/// History of the default logger (empty until init() runs).
History& history();

} // namespace engine::log
