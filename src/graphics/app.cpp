module;

module graphics.app;
import std;
import core.input;
import graphics;
import render;
namespace graphics {
App::App() {
    m_input_system = std::make_shared<core::input::InputSystem>();

    m_sdl_window = std::make_unique<SDLWindow>(m_input_system, 1920, 1080, "graphics");

    auto render = render::createRender(m_sdl_window.get());
}

void App::run() {
    while (!m_sdl_window->shouldClose()) {
        m_sdl_window->pullEvents();
    }
}

App::~App() = default;
}  // namespace graphics
