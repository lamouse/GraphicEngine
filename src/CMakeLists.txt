include_directories(.)

# CMake seems to only define _DEBUG on Windows
set_property(DIRECTORY APPEND PROPERTY
    COMPILE_DEFINITIONS $<$<CONFIG:Debug>:_DEBUG> $<$<NOT:$<CONFIG:Debug>>:NDEBUG>)

if(WIN32)
    add_compile_definitions(NOMINMAX)
    add_compile_definitions(SPDLOG_WCHAR_TO_UTF8_SUPPORT)
endif()

set(CMAKE_CXX_SCAN_FOR_MODULES ON)

if (CMAKE_SYSTEM_NAME STREQUAL "Linux" OR MINGW)
    # GNU ar: Create thin archive files.
    # Requires binutils-2.19 or later.
    set(CMAKE_C_ARCHIVE_CREATE "<CMAKE_AR> qcTP <TARGET> <LINK_FLAGS> <OBJECTS>")
    set(CMAKE_C_ARCHIVE_APPEND "<CMAKE_AR> qTP  <TARGET> <LINK_FLAGS> <OBJECTS>")
    set(CMAKE_CXX_ARCHIVE_CREATE "<CMAKE_AR> qcTP <TARGET> <LINK_FLAGS> <OBJECTS>")
    set(CMAKE_CXX_ARCHIVE_APPEND "<CMAKE_AR> qTP  <TARGET> <LINK_FLAGS> <OBJECTS>")
    add_compile_options("-freflection")

endif ()

add_subdirectory(common)
add_subdirectory(core)
add_subdirectory(graphics)
add_subdirectory(render_core)
