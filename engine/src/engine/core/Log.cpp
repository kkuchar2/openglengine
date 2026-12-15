#include "engine/core/Log.h"

#include <spdlog/sinks/stdout_color_sinks.h>

namespace engine::log {

void init() {
    if (spdlog::get("engine")) {
        return;
    }

    auto logger = spdlog::stdout_color_mt("engine");
    logger->set_pattern("%^[%T.%e] [%l]%$ %v");
#ifndef NDEBUG
    logger->set_level(spdlog::level::debug);
#endif
    spdlog::set_default_logger(std::move(logger));
}

} // namespace engine::log
