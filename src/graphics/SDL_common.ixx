module;

#if defined(__MINGW32__)
#include <x86intrin.h>
#endif

#include <SDL3/SDL.h>
export module graphics:SDL_common;
import core.frontend;
import core.input;
export namespace graphics {
auto get_window_info(SDL_Window* window) -> core::frontend::BaseWindow::WindowSystemInfo;

auto FromSDLKeyModifier(SDL_Keymod sdlMod) -> core::input::NativeKeyboard::Modifiers;

auto FromSDLKeycode(SDL_Keycode code) -> core::input::NativeKeyboard::Keys;
}  // namespace graphics
