set(LIB_NAME core)

add_library(${LIB_NAME} STATIC
    frontend/framebuffer_layout.cpp
    frontend/base_window.cpp
    input/mouse.cpp
    input/input.cpp
)

target_sources(${LIB_NAME} PUBLIC
    FILE_SET CXX_MODULES
    FILES
    #frontend
    frontend/framebuffer_layout.ixx
    frontend/frontend_module.ixx
    frontend/base_window.ixx

    # input
    input/input_engine.ixx
    input/mouse.ixx
    input/keys.ixx
    input/keyboard.ixx
    input/input.ixx
    input/file_drop.ixx
    input/input_module.ixx
)

target_link_libraries(${LIB_NAME} common)
