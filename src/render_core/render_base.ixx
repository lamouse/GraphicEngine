export module render:render_base;
import core.frontend;
import :graphic;
import :shader_notify;
import :framebuffer_config;
import std;
export namespace render {
    using ImGuiFun = std::function<void()>;
class RenderBase {
    public:
        explicit RenderBase(core::frontend::BaseWindow*);
        RenderBase(RenderBase&&) = delete;
        auto operator=(RenderBase&&) -> RenderBase& = delete;
        RenderBase(const RenderBase&) = delete;
        auto operator=(const RenderBase&) -> RenderBase& = delete;
        virtual auto getGraphics() -> Graphic* = 0;
        [[nodiscard]] auto getShaderNotify() const -> ShaderNotify& { return *m_shader_notify; };

                virtual void composite(std::span<FramebufferConfig> framebuffers,
                               const ImGuiFun& func = nullptr) = 0;
        /// Refreshes the settings common to all renderers
        void RefreshBaseSettings();

        virtual ~RenderBase() = default;

    protected:
        core::frontend::BaseWindow* m_window;
        std::unique_ptr<ShaderNotify> m_shader_notify;
            private:
        void UpdateCurrentFramebufferLayout();
};
}  // namespace render
