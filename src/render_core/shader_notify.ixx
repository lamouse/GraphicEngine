export module render:shader_notify;
import std;
export namespace render {
class ShaderNotify {
    public:
        ShaderNotify() = default;
        [[nodiscard]] auto ShadersBuilding() noexcept -> int;

        void MarkShaderComplete() noexcept { ++num_complete; }

        void MarkShaderBuilding() noexcept { ++num_building; }
        ShaderNotify(ShaderNotify&&) = delete;
        auto operator=(ShaderNotify&&) -> ShaderNotify& = delete;
        ShaderNotify(const ShaderNotify&) = delete;
        auto operator=(const ShaderNotify&) -> ShaderNotify& = delete;

    private:
        std::atomic_int num_building{};
        std::atomic_int num_complete{};
        int report_base{};

        bool completed{};
        int num_when_completed{};
        std::chrono::steady_clock::time_point complete_time;
};
}  // namespace render
