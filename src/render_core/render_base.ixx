export module render_core:render_base;
import core.frontend;
import :graphic;
import :shader_notify;
import :framebuffer_config;
import std;
export namespace render {
    using ImGuiFun = std::function<void()>;
class RenderBase {
    public:
        virtual ~RenderBase() = default;
        explicit RenderBase(core::frontend::BaseWindow*);
        RenderBase(RenderBase&&) = default;
        auto operator=(RenderBase&&) -> RenderBase& = default;
        RenderBase(const RenderBase&) = delete;
        auto operator=(const RenderBase&) -> RenderBase& = delete;
        virtual auto getGraphics() -> Graphic* = 0;
        [[nodiscard]] auto getShaderNotify() const -> ShaderNotify& { return *m_shader_notify; };

                virtual void composite(std::span<FramebufferConfig> framebuffers,
                               const ImGuiFun& func = nullptr) = 0;

    protected:
        core::frontend::BaseWindow* m_window;
        std::unique_ptr<ShaderNotify> m_shader_notify;
};
}  // namespace render
