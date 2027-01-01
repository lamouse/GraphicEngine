# clangd 无法读取 GCC 生成的 CMI（GCC 16 的 .bmi 是 ELF 目标文件格式），
# 但 clang 可以从 libstdc++ 的 bits/std.cc 预编译出 clang 自己的 std 模块（.pcm）。
# 这里在配置后自动生成 ${CMAKE_BINARY_DIR}/clangd/std.pcm，配合 .clangd 里的
# -fmodule-file=std=clangd/std.pcm 与 clangd 的 --experimental-modules-support，
# 让 clangd 能解析 `import std;`。仅影响 clangd，不参与 GCC 编译。

option(ENABLE_CLANGD_STD_MODULE "Generate clangd std module (.pcm) for libstdc++ toolchains" ON)

function(enable_clangd_std_module)
    if (NOT ENABLE_CLANGD_STD_MODULE)
        return()
    endif ()
    # 所有用 libstdc++ 的平台（Windows/mingw、Linux、...）的 GCC 都一样：CMI 是 ELF 格式，clangd 读不了
    if (NOT CMAKE_CXX_COMPILER_ID STREQUAL "GNU")
        return()
    endif ()
    find_program(CLANGXX_EXECUTABLE NAMES clang++)
    if (NOT CLANGXX_EXECUTABLE)
        message(STATUS "clangd std module: clang++ not found, skipped")
        return()
    endif ()

    set(_stdlib_root "")
    foreach (_dir IN LISTS CMAKE_CXX_IMPLICIT_INCLUDE_DIRECTORIES)
        if (EXISTS "${_dir}/bits/std.cc")
            set(_stdlib_root "${_dir}")
            break()
        endif ()
    endforeach ()
    if (NOT _stdlib_root)
        message(STATUS "clangd std module: bits/std.cc not found, skipped")
        return()
    endif ()

    execute_process(COMMAND "${CMAKE_CXX_COMPILER}" -dumpmachine
            OUTPUT_VARIABLE _target_triple OUTPUT_STRIP_TRAILING_WHITESPACE ERROR_QUIET)
    if (NOT _target_triple)
        message(STATUS "clangd std module: cannot determine target triple, skipped")
        return()
    endif ()

    set(_isystem_args "")
    foreach (_dir IN LISTS CMAKE_CXX_IMPLICIT_INCLUDE_DIRECTORIES)
        list(APPEND _isystem_args -isystem "${_dir}")
    endforeach ()

    set(_out_dir "${CMAKE_BINARY_DIR}/clangd")
    file(MAKE_DIRECTORY "${_out_dir}")
    set(_std_pcm "${_out_dir}/std.pcm")
    set(_std_compat_pcm "${_out_dir}/std.compat.pcm")

    add_custom_command(
            OUTPUT "${_std_pcm}" "${_std_compat_pcm}"
            COMMAND "${CLANGXX_EXECUTABLE}" "--target=${_target_triple}" -std=c++26
                    --precompile -x c++-module -Wno-reserved-module-identifier
                    ${_isystem_args}
                    "${_stdlib_root}/bits/std.cc" -o "${_std_pcm}"
            COMMAND "${CLANGXX_EXECUTABLE}" "--target=${_target_triple}" -std=c++26
                    --precompile -x c++-module -Wno-reserved-module-identifier
                    "-fmodule-file=std=${_std_pcm}"
                    ${_isystem_args}
                    "${_stdlib_root}/bits/std.compat.cc" -o "${_std_compat_pcm}"
            DEPENDS "${_stdlib_root}/bits/std.cc" "${_stdlib_root}/bits/std.compat.cc"
            COMMENT "Precompiling libstdc++ std modules for clangd"
            VERBATIM
    )
    add_custom_target(clangd-std-module ALL DEPENDS "${_std_pcm}" "${_std_compat_pcm}")
    message(STATUS "clangd std module: ${_std_pcm}")
endfunction()
