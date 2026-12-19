#include "engine/core/Log.h"

#include <spdlog/sinks/base_sink.h>
#include <spdlog/sinks/stdout_color_sinks.h>

#include <deque>
#include <memory>
#include <mutex>

namespace engine::log {

namespace {

struct HistoryState {
    mutable std::mutex mutex;
    std::deque<Entry> entries;
    std::uint64_t version = 1;
};

HistoryState& state() {
    static HistoryState instance;
    return instance;
}

/// spdlog sink that appends formatted messages to the history.
class HistorySink final : public spdlog::sinks::base_sink<std::mutex> {
protected:
    void sink_it_(const spdlog::details::log_msg& message) override {
        spdlog::memory_buf_t formatted;
        formatter_->format(message, formatted);
        std::string text(formatted.data(), formatted.size());
        while (!text.empty() && (text.back() == '\n' || text.back() == '\r')) {
            text.pop_back();
        }

        HistoryState& history = state();
        const std::scoped_lock lock(history.mutex);
        history.entries.push_back({message.level, std::move(text)});
        if (history.entries.size() > History::kCapacity) {
            history.entries.pop_front();
        }
        ++history.version;
    }
    void flush_() override {}
};

} // namespace

std::uint64_t History::copyIfChanged(std::uint64_t version, std::vector<Entry>& out) const {
    const HistoryState& history = state();
    const std::scoped_lock lock(history.mutex);
    if (version != history.version) {
        out.assign(history.entries.begin(), history.entries.end());
    }
    return history.version;
}

void History::clear() {
    HistoryState& history = state();
    const std::scoped_lock lock(history.mutex);
    history.entries.clear();
    ++history.version;
}

History& history() {
    static History instance;
    return instance;
}

void init() {
    if (spdlog::get("engine")) {
        return;
    }

    auto console = std::make_shared<spdlog::sinks::stdout_color_sink_mt>();
    console->set_pattern("%^[%T.%e] [%l]%$ %v");
    auto memory = std::make_shared<HistorySink>();
    memory->set_pattern("[%T] %v");

    auto logger = std::make_shared<spdlog::logger>("engine", spdlog::sinks_init_list{console, memory});
#ifndef NDEBUG
    logger->set_level(spdlog::level::debug);
#endif
    spdlog::set_default_logger(std::move(logger));
}

} // namespace engine::log
