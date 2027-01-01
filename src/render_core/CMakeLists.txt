set(LIB_NAME render_core)
add_library(${LIB_NAME} STATIC
    shader_notify.cpp
    framebuffer_config.cpp
    render_base.cpp
)

target_sources(${LIB_NAME} PUBLIC
    FILE_SET CXX_MODULES
    FILES
    graphic.ixx
    framebuffer_config.ixx
    shader_notify.ixx
    render_base.ixx
    module.ixx
)

target_link_libraries(${LIB_NAME} PUBLIC common core)
