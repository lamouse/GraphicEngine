set(LIB_NAME core)

add_library(${LIB_NAME} STATIC)

target_sources(${LIB_NAME} PUBLIC
    FILE_SET CXX_MODULES
    FILES
    frontend/framebuffer_layout.ixx
    frontend/frontend_module.ixx
)

target_link_libraries(${LIB_NAME} common)
