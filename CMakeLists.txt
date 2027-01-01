cmake_minimum_required(VERSION 4.5)
include(${CMAKE_CURRENT_LIST_DIR}/CMakeModules/VcpkgConfig.cmake)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
project(GraphicEngine)

# PATH 里有工具链的 bin 目录（例如 MSYS2 的 D:/Program/msys2/ucrt64/bin）时，CMake 会把它的父目录
# 也当作 find_package/find_library/find_program 的搜索前缀，从而命中工具链自带的库（与 vcpkg/CPM 的包混用）。
# 这里从编译器路径推导出工具链前缀并全局排除；普通变量会被子目录、CPM/FetchContent 的子项目继承。
if (MINGW)
    get_filename_component(_toolchain_prefix "${CMAKE_CXX_COMPILER}" DIRECTORY)
    get_filename_component(_toolchain_prefix "${_toolchain_prefix}" DIRECTORY)
    list(APPEND CMAKE_IGNORE_PREFIX_PATH "${_toolchain_prefix}")
    message(STATUS "Ignoring toolchain prefix for find_*: ${_toolchain_prefix}")
    unset(_toolchain_prefix)
endif ()

set(CMAKE_CXX_STANDARD 26)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

include(CMakeDependentOption)
CMAKE_DEPENDENT_OPTION(USE_FASTER_LD "Check if a faster linker is available" ON "NOT WIN32" OFF)

if (NOT CMAKE_GENERATOR STREQUAL "Ninja")
    message(FATAL_ERROR "This project requires the Ninja generator. Refers to https://cmake.org/cmake/help/latest/manual/cmake-cxxmodules.7.html#generator-support")
endif ()

# 设置可执行文件输出目录
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin CACHE PATH "Executable output path")
set(CMAKE_LIBRARY_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin CACHE PATH "Library output path")
set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin/lib CACHE PATH "Single Directory for all static libraries.")

# mingw 的 winnt.h 在 extern "C" 里包含 x86intrin.h，会把 libstdc++ 声明的链接属性污染成 C linkage，
# 与 import std 的 C++ linkage 声明冲突。提前按文件包含一次即可，必须逐个源文件设置：
# 用 target/directory 级选项会污染 CMake 合成的 std 模块（bits/std.cc）导致其编译失败。
#e.g. add_library(foo STATIC foo.cpp bar.cpp baz.cpp)
#    target_fix_mingw_extern_c_intrin(foo)
function(target_fix_mingw_extern_c_intrin target)
    if (MINGW AND CMAKE_CXX_COMPILER_ID STREQUAL "GNU")
        get_target_property(_srcs ${target} SOURCES)
        set_source_files_properties(${_srcs} PROPERTIES COMPILE_OPTIONS "-include;x86intrin.h")
    endif ()
endfunction()


if (USE_FASTER_LD AND CMAKE_CXX_COMPILER_ID STREQUAL "GNU")
    # We will assume that if the compiler is GCC, it will attempt to use ld.bfd by default.
    # Try to pick a faster linker.
    find_program(LLD lld)
    find_program(MOLD mold)

    if (MOLD AND CMAKE_CXX_COMPILER_VERSION VERSION_GREATER_EQUAL "12.1")
        message(NOTICE "Selecting mold as linker")
        add_link_options("-fuse-ld=mold")
    elseif (LLD)
        message(NOTICE "Selecting lld as linker")
        add_link_options("-fuse-ld=lld")
    endif ()
endif ()

list(APPEND CMAKE_MODULE_PATH "${CMAKE_CURRENT_LIST_DIR}/CMakeModules")
include(ClangFormat)
include(ClangdStdModule)
enable_clangd_std_module()

#vcpkg find_package
find_package(spdlog CONFIG REQUIRED)
find_package(SDL3 CONFIG REQUIRED)
#vcpkg find_package end


#CPM.cmake config
if (WIN32)
    set(CPM_COMPILER_PATH "")
    if (MINGW)
        set(CPM_COMPILER_PATH "/mingw")
    endif ()
    #can set yourself CPM.cmake cache path
    set(CPM_SOURCE_CACHE "D:/libs/cmake/cache/cpm${CPM_COMPILER_PATH}" CACHE STRING "" FORCE)
elseif (LINUX OR APPLE)
    set(CPM_SOURCE_CACHE "$ENV{HOME}/.cmake/cache/cpm" CACHE STRING "" FORCE)
endif ()
include(CPM)
#CPM start
CPMAddPackage(
        URI "gh:KhronosGroup/Vulkan-Headers@1.4.372"
        OPTIONS
            "VULKAN_HEADERS_ENABLE_MODULE ON"
)
CPMAddPackage(
        URI "gh:GPUOpen-LibrariesAndSDKs/VulkanMemoryAllocator@3.5.0"
)
#CPM end
enable_testing()
add_subdirectory(CMakeModules/doc)
add_subdirectory(src)

