module;

#if defined(__MINGW32__)
#include <x86intrin.h>
#endif

#include <SDL3/SDL.h>

module graphics;

import :SDL_window;
import :SDL_common;
import std;

namespace {

void process_mouse_press(SDL_Event e, core::input::Mouse* mouse) {
    using namespace core;
    switch (e.button.button) {
        case SDL_BUTTON_LEFT: {
            mouse->PressMouseButton(input::MouseButton::Left);
            mouse->PressButton({.x = e.motion.x, .y = e.motion.y}, input::MouseButton::Left);
            break;
        }
        case SDL_BUTTON_RIGHT: {
            mouse->PressMouseButton(input::MouseButton::Right);
            mouse->PressButton({.x = e.motion.x, .y = e.motion.y}, input::MouseButton::Right);
            break;
        }
        case SDL_BUTTON_MIDDLE: {
            mouse->PressMouseButton(input::MouseButton::Middle);
            mouse->PressButton({.x = e.motion.x, .y = e.motion.y}, input::MouseButton::Middle);
            break;
        }
        case SDL_BUTTON_X1: {
            mouse->PressMouseButton(input::MouseButton::Forward);
            mouse->PressButton({.x = e.motion.x, .y = e.motion.y}, input::MouseButton::Forward);
            break;
        }
        case SDL_BUTTON_X2: {
            mouse->PressMouseButton(input::MouseButton::Backward);
            mouse->PressButton({.x = e.motion.x, .y = e.motion.y}, input::MouseButton::Backward);
            break;
        }
        default:
            break;
    }
}

void process_mouse_release(SDL_Event e, core::input::Mouse* mouse) {
    using namespace core;
    switch (e.button.button) {
        case SDL_BUTTON_LEFT: {
            mouse->ReleaseButton(input::MouseButton::Left);
            break;
        }
        case SDL_BUTTON_RIGHT: {
            mouse->ReleaseButton(input::MouseButton::Right);
            break;
        }
        case SDL_BUTTON_MIDDLE: {
            mouse->ReleaseButton(input::MouseButton::Middle);
            break;
        }
        case SDL_BUTTON_X1: {
            mouse->ReleaseButton(input::MouseButton::Forward);
            break;
        }
        case SDL_BUTTON_X2: {
            mouse->ReleaseButton(input::MouseButton::Backward);
            break;
        }
        default:
            break;
    }
}

}  // namespace

namespace graphics {
struct SDLWindow::SDLWindowImpl {
        SDL_Window* window;
};

SDLWindow::SDLWindow(std::shared_ptr<core::input::InputSystem> input_system, int width, int height,
                     std::string_view title)
    : m_input_system(std::move(input_system)) {
    m_input_system->Init();
    m_impl = std::make_unique<SDLWindowImpl>();
    core::frontend::BaseWindow::WindowConfig conf;
    conf.extent.width = width;
    conf.extent.height = height;
    conf.fullscreen = false;
    setWindowConfig(conf);

    if (!SDL_Init(SDL_INIT_VIDEO | SDL_INIT_GAMEPAD)) {
        throw std::runtime_error("SDL could not initialize! SDL_Error: " +
                                 std::string(SDL_GetError()));
    }
    // Create window with Vulkan graphics context
    constexpr auto window_flags = SDL_WINDOW_VULKAN | SDL_WINDOW_RESIZABLE | SDL_WINDOW_HIDDEN;
    m_impl->window = SDL_CreateWindow(title.data(), width, height, window_flags);
    if (m_impl->window == nullptr) {
        throw std::runtime_error("SDL could not initialize! SDL_Error: " +
                                 std::string(SDL_GetError()));
    }
    window_info = get_window_info(m_impl->window);
    // 添加事件监视器
    SDL_AddEventWatch(
        [](void* userdata, SDL_Event* event) -> bool {
            if (event->type == SDL_EVENT_WINDOW_RESIZED) {
                auto* base_window = reinterpret_cast<SDLWindow*>(userdata);
                if (event->window.windowID == SDL_GetWindowID(base_window->m_impl->window)) {
                    base_window->setWindowConfig(
                        WindowConfig{.extent = {.width = static_cast<int>(event->window.data1),
                                                .height = static_cast<int>(event->window.data2)}});
                    // base_window->UpdateCurrentFramebufferLayout(
                    //     static_cast<uint32_t>(event->window.data1),
                    //     static_cast<uint32_t>(event->window.data2));
                }
            }
            return false;
        },
        this);
    // 设置窗口的最小和最大尺寸
    SDL_SetWindowMinimumSize(m_impl->window, 160, 90);  // 最小尺寸
    SDL_SetWindowPosition(m_impl->window, SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED);
    SDL_ShowWindow(m_impl->window);
}

auto SDLWindow::IsMinimized() const -> bool {  // 获取窗口的标志
    SDL_WindowFlags flags = SDL_GetWindowFlags(m_impl->window);
    // 检查是否包含 SDL_WINDOW_MINIMIZED 标志
    return (flags & SDL_WINDOW_MINIMIZED) != 0;
}

auto SDLWindow::IsShown() const -> bool {  // 获取窗口的标志
    auto flags = SDL_GetWindowFlags(m_impl->window);
    // 检查是否包含 ->SDL_WINDOW_HIDDEN 标志
    return (flags & SDL_WINDOW_HIDDEN) == 0;
}

void SDLWindow::setWindowTitle(std::string_view title) {
    SDL_SetWindowTitle(m_impl->window, title.data());
}

void SDLWindow::configGUI() {
    // ImGui_ImplSDL3_InitForVulkan(m_impl->window);
}
void SDLWindow::destroyGUI() {
    // ImGui_ImplSDL3_Shutdown();
}
void SDLWindow::newFrame() {
    // ImGui_ImplSDL3_NewFrame();
}

void SDLWindow::pullEvents() {
    SDL_Event e;

    while (SDL_PollEvent(&e)) {
        auto imgui_event = [event = e]() -> void {
            // ImGui_ImplSDL3_ProcessEvent(&event);
        };

        switch (e.type) {
            case SDL_EVENT_WINDOW_CLOSE_REQUESTED: {
                if (e.window.windowID == SDL_GetWindowID(m_impl->window)) {
                    m_should_close = true;
                }
                break;
            }
            case SDL_EVENT_KEY_UP: {
                auto* key_board = m_input_system->GetKeyboard();
                key_board->SetKeyboardModifiers(FromSDLKeyModifier(e.key.mod));
                key_board->ReleaseKey(FromSDLKeycode(e.key.key));
                break;
            }
            case SDL_EVENT_KEY_DOWN: {
                auto* key_board = m_input_system->GetKeyboard();
                key_board->SetKeyboardModifiers(FromSDLKeyModifier(e.key.mod));
                key_board->PressKey(FromSDLKeycode(e.key.key));
                break;
            }
            case SDL_EVENT_MOUSE_MOTION: {
                auto* mouse = m_input_system->GetMouse();
                mouse->MouseMove({e.motion.x, e.motion.y});
                int w{}, h{};
                SDL_GetWindowSize(m_impl->window, &w, &h);

                mouse->Move(static_cast<int>(e.motion.x), static_cast<int>(e.motion.y), w / 2,
                            h / 2);
                break;
            }
            case SDL_EVENT_MOUSE_BUTTON_UP: {
                if (e.button.button >= SDL_BUTTON_LEFT && e.button.button <= SDL_BUTTON_X2) {
                    auto* mouse = m_input_system->GetMouse();
                    process_mouse_release(e, mouse);
                }
                break;
            }
            case SDL_EVENT_MOUSE_BUTTON_DOWN: {
                if (e.button.button >= SDL_BUTTON_LEFT && e.button.button <= SDL_BUTTON_X2) {
                    auto* mouse = m_input_system->GetMouse();
                    process_mouse_press(e, mouse);
                }
                break;
            }
            case SDL_EVENT_MOUSE_WHEEL: {
                auto* mouse = m_input_system->GetMouse();
                mouse->Scroll({e.wheel.x, e.wheel.y});
                break;
            }
            case SDL_EVENT_DROP_FILE: {
                const char* fileName = e.drop.data;
                auto* file_drop = m_input_system->GetFileDrop();
                file_drop->push(fileName);
                break;
            }
        }
    }
}

SDLWindow::~SDLWindow() {
    if (m_impl->window) {
        SDL_DestroyWindow(m_impl->window);
        SDL_Quit();
    }
}

}  // namespace graphics
