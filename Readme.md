# A sample Vulkan graphic engine

## about c++

```text
use c++26
use module
use reflectio
```

## Windows mingw64问题

```text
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

mingw直接加到环境变量会导致cmake也会去找mingw环境中的库导致项目构建成功编译失败可以执行
New-Item -ItemType Junction -Path D:\libs\msys2-ucrt64\bin -Target D:\Program\msys2\ucrt64\bin
然后将D:\libs\msys2-ucrt64\bin配置到系统环境变量避免或者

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

```

## Vulkan device features and extensions

Device extension and feature policy is configured in
[`src/render_core/vulkan_common/vk_device.ixx`](src/render_core/vulkan_common/vk_device.ixx):

- Add an extension to `REQUIRED_EXTENSIONS` if the renderer cannot use a device without it. A
  missing required extension makes the device unsuitable.
- Add an extension to `RECOMMENDED_EXTENSIONS` if it should be enabled when available. If it has
  a matching feature2 struct registered in `DeviceFeatures`, all feature flags reported as
  supported for that struct are enabled automatically.
- Register a feature2 struct in `DeviceFeatures` in
  [`src/render_core/vulkan_common/vk_features.ixx`](src/render_core/vulkan_common/vk_features.ixx).
  The provider extension is matched by name; for example,
  `vk::PhysicalDeviceExtendedDynamicState2FeaturesEXT` matches
  `vk::EXTExtendedDynamicState2ExtensionName`.
- Put required feature flags in `m_features`; an unsupported required flag makes the device
  unsuitable. Put opt-in flags in `m_optional_features`; they are enabled only when both the
  provider and the feature are supported.

For example, adding `vk::EXTExtendedDynamicState2ExtensionName` to `RECOMMENDED_EXTENSIONS`
automatically enables the supported flags in the registered
`extended_dynamic_state2` feature struct. No feature-by-feature setup is needed for that extension.
