#if defined(_WIN32)
#include <windows.h>
#endif

import std;

auto main([[maybe_unused]] int argc, [[maybe_unused]] char* argv[]) -> int {
    std::println("hello world");
}

#if defined(_WIN32)
auto WINAPI WinMain([[maybe_unused]] HINSTANCE hInstance, [[maybe_unused]] HINSTANCE hPrevInstance,
                    [[maybe_unused]] LPSTR lpCmdLine, [[maybe_unused]] int nCmdShow) -> int {
    return main(__argc, __argv);
}
#endif
