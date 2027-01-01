export module graphics:SDL_window;
import std;
import core.frontend;
import core.input;
export namespace graphics {
class SDLWindow : public core::frontend::BaseWindow {
    public:
        SDLWindow(std::shared_ptr<core::input::InputSystem> input_system, int width, int height,
                  ::std::string_view title);
        SDLWindow(const SDLWindow&) = delete;
        SDLWindow(SDLWindow&&) noexcept = delete;
        auto operator=(const SDLWindow&) -> SDLWindow& = delete;
        auto operator=(SDLWindow&&) noexcept -> SDLWindow& = delete;
        ~SDLWindow() override;
        [[nodiscard]] auto IsShown() const -> bool override;
        [[nodiscard]] auto IsMinimized() const -> bool override;
        [[nodiscard]] auto shouldClose() const -> bool override { return m_should_close; };
        void OnFrameDisplayed() override {};
        [[nodiscard]] auto getActiveConfig() const -> WindowConfig override {
            return getWindowConfig();
        }
        void setWindowTitle(std::string_view title) override;
        void configGUI() override;
        void destroyGUI() override;
        void newFrame() override;
        void pullEvents() override;
        void setShouldClose() override { m_should_close = true; };

    private:
        struct SDLWindowImpl;
        std::unique_ptr<SDLWindowImpl> m_impl;
        bool m_should_close = false;
        std::shared_ptr<core::input::InputSystem> m_input_system;
};
}  // namespace graphics
