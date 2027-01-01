module;

#include <spdlog/async.h>
#include <spdlog/spdlog.h>
#include <spdlog/async_logger.h>
#include <spdlog/sinks/base_sink.h>
#include <spdlog/sinks/stdout_color_sinks.h>
#include <spdlog/sinks/basic_file_sink.h>
module common.logger;
import std;
import common.setting;
namespace {

spdlog::level::level_enum get_log_level(common::setting::LogLevel level) {
    using Level = common::setting::LogLevel;
    switch (level) {
        case Level::debug:
            return spdlog::level::debug;
        case Level::info:
            return spdlog::level::info;
        case Level::warn:
            return spdlog::level::warn;
        case Level::trace:
            return spdlog::level::trace;
        case Level::error:
            return spdlog::level::err;
        case Level::critical:
            return spdlog::level::critical;
        case Level::off:
            return spdlog::level::off;
        default:
            throw std::invalid_argument("Invalid log level: ");
    }
}

template <typename Mutex>
class ImGuiLogSink : public spdlog::sinks::base_sink<Mutex> {
    public:
    protected:
        void sink_it_(const spdlog::details::log_msg& msg) override {
            std::lock_guard lock(mutex_);
            spdlog::memory_buf_t formatted;
            this->formatter_->format(msg, formatted);
            lines_.emplace_back(fmt::to_string(formatted));
            if (lines_.size() > 1000) {
                lines_.pop_front();  // 限制最大行数
            }
        }
        void flush_() override {}

    private:
        std::mutex mutex_;
        std::deque<std::string> lines_;
        bool auto_scroll_ = true;
};
using ImGuiLogSink_mt = ImGuiLogSink<std::mutex>;

class LoggerSystem {
    public:
        explicit LoggerSystem() : m_log_level(get_log_level(common::setting::LogLevel::info)) {
            constexpr auto* log_patten =
                "%^[%Y-%m-%d %H:%M:%S.%e] [%l] [thread %t] (%s:%# %!): %v%$";
            constexpr std::size_t queue_size = 1024;
            constexpr std::size_t thread_count = 2;
            spdlog::init_thread_pool(queue_size, thread_count);

            std::vector<spdlog::sink_ptr> sinks;
            if (1) {
                const auto console_sink = std::make_shared<spdlog::sinks::stdout_color_sink_mt>();
                console_sink->set_level(m_log_level);
                console_sink->set_pattern(log_patten);
                sinks.push_back(console_sink);
            }
            if (1) {
                constexpr auto* file_patten = "[%Y-%m-%d %H:%M:%S.%e] [%l] : %v";
                const auto log_path = std::filesystem::path("logs/graphics.log");
                const auto file_sink =
                    std::make_shared<spdlog::sinks::basic_file_sink_mt>(log_path.string(), true);
                file_sink->set_level(m_log_level);
                file_sink->set_pattern(file_patten);
                sinks.push_back(file_sink);
            }
            if (1) {
                m_message_sink = std::make_shared<ImGuiLogSink_mt>();
                sinks.push_back(m_message_sink);
            }

            m_logger = std::make_shared<spdlog::async_logger>("multi_sink", sinks.begin(),
                                                              sinks.end(), spdlog::thread_pool(),
                                                              spdlog::async_overflow_policy::block);
            spdlog::set_default_logger(m_logger);
            spdlog::set_pattern(log_patten);
            spdlog::set_level(m_log_level);
            spdlog::flush_on(m_log_level);
        }
        LoggerSystem(const LoggerSystem&) = default;
        LoggerSystem(LoggerSystem&&) noexcept = default;
        auto operator=(const LoggerSystem&) -> LoggerSystem& = default;
        auto operator=(LoggerSystem&&) noexcept -> LoggerSystem& = default;
        ~LoggerSystem() { spdlog::shutdown(); }

        void update_level() {
            if (const auto level = get_log_level(common::setting::LogLevel::info);
                m_log_level != level) {
                m_log_level = level;
                m_logger->set_level(m_log_level);
                spdlog::flush_on(m_log_level);
            }
        }

    private:
        spdlog::level::level_enum m_log_level = spdlog::level::info;
        std::shared_ptr<ImGuiLogSink_mt> m_message_sink;
        std::shared_ptr<spdlog::async_logger> m_logger;
};
std::unique_ptr<LoggerSystem> g_logger{nullptr};

}  // namespace
namespace common::logger {
void init() { g_logger = std::make_unique<LoggerSystem>(); }

void destroy() { g_logger.reset(); }

void update() {
    if (g_logger) {
        g_logger->update_level();
    }
}
}  // namespace common::logger
