set(EXECUTE_NAME "graphics")

add_executable(${EXECUTE_NAME}
    main.cpp
    SDL_common.cpp
    SDL_window.cpp
    app.cpp
)

target_sources(${EXECUTE_NAME} PUBLIC
    FILE_SET CXX_MODULES
    FILES
    SDL_common.ixx
    SDL_window.ixx
    app.ixx
    module.ixx
)

if(MSVC)
    set_target_properties(${EXECUTE_NAME} PROPERTIES LINK_FLAGS_RELEASE "/SUBSYSTEM:WINDOWS")
elseif(MINGW)
    set_target_properties(${EXECUTE_NAME} PROPERTIES LINK_FLAGS_RELEASE "-Wl,--subsystem,windows")
    target_link_libraries(${EXECUTE_NAME} PRIVATE stdc++exp)

    if(CMAKE_CXX_COMPILER_ID STREQUAL "GNU")
        # mingw 的 winnt.h 在 extern "C" 里包含 x86intrin.h，会让 libstdc++ 头文件中的声明带上 C linkage，
        # 与 import std 导入的 C++ linkage 声明冲突；提前包含一次即可避免，需要等等gcc修复或者msvc支持静态反射
        set(NEED_FIX main.cpp)
        set_source_files_properties(${NEED_FIX} PROPERTIES COMPILE_OPTIONS "-include;x86intrin.h")
        target_link_options(${EXECUTE_NAME} PRIVATE "-Wl,--allow-multiple-definition")
    endif()
endif()

target_link_libraries(${EXECUTE_NAME} PRIVATE SDL3::SDL3)
target_link_libraries(${EXECUTE_NAME} PRIVATE common core render_core)
