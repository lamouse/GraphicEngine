#if defined(_WIN32)
#include <windows.h>
#endif

#include "common/log.hpp"

import std;
import common.logger;
import graphics.app;
constexpr auto LOG_MODULE = common::logger::Module::Graphics;

auto main([[maybe_unused]] int argc, [[maybe_unused]] char* argv[]) -> int {
#if defined(_WIN32)
    SetConsoleOutputCP(65001);
#endif
    common::logger::init();
    LOG_INFO(LOG_MODULE, "Application start");
    try {
        graphics::App app;
        app.run();
    } catch (const std::exception& e) {
        LOG_ERROR(LOG_MODULE, "Exception: {}", e.what());
    }
    LOG_INFO(LOG_MODULE, "Application exited.");
    common::logger::destroy();
}

#if defined(_WIN32)
auto WINAPI WinMain([[maybe_unused]] HINSTANCE hInstance, [[maybe_unused]] HINSTANCE hPrevInstance,
                    [[maybe_unused]] LPSTR lpCmdLine, [[maybe_unused]] int nCmdShow) -> int {
    return main(__argc, __argv);
}
#endif
