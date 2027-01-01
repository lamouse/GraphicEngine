export module common.setting;
export import std;
export namespace common::setting {
enum class LogLevel : std::uint8_t { debug, info, warn, trace, error, critical, off };
enum class AspectRatio : std::uint8_t { R16_9, R4_3, R21_9, R16_10, R32_9, Stretch };
}  // namespace common::setting
