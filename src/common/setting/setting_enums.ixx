export module common.setting;
export import std;
export namespace common::setting{
    enum class LogLevel : std::uint8_t { debug, info, warn, trace, error, critical, off };
}
