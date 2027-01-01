export module graphics.app;
import std;
import core.input;

import graphics;

export namespace graphics {
class App {
    public:
        explicit App();
        App(const App&) = delete;
        App(App&&) noexcept = delete;
        void run();
        auto operator=(const App&) -> App& = delete;
        auto operator=(App&&) noexcept -> App& = delete;
        ~App();

    private:
        std::shared_ptr<core::input::InputSystem> m_input_system;
        std::unique_ptr<SDLWindow> m_sdl_window;
};
}  // namespace graphics
