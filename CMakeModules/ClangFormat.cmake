find_program(CLANG_FORMAT clang-format)

if(NOT CLANG_FORMAT)
        message(WARNING "Clang format not found! Disabling the clang format target")
else()
        file(GLOB_RECURSE CLANG_FORMAT_SRCS CONFIGURE_DEPENDS
                "${PROJECT_SOURCE_DIR}/src/*.c"
                "${PROJECT_SOURCE_DIR}/src/*.cc"
                "${PROJECT_SOURCE_DIR}/src/*.cpp"
                "${PROJECT_SOURCE_DIR}/src/*.cxx"
                "${PROJECT_SOURCE_DIR}/src/*.c++"
                "${PROJECT_SOURCE_DIR}/src/*.h"
                "${PROJECT_SOURCE_DIR}/src/*.hh"
                "${PROJECT_SOURCE_DIR}/src/*.hpp"
                "${PROJECT_SOURCE_DIR}/src/*.hxx"
                "${PROJECT_SOURCE_DIR}/src/*.ixx")

        if(CLANG_FORMAT_SRCS)
                add_custom_target(clang-format
                        COMMAND "${CLANG_FORMAT}" -i -style=file ${CLANG_FORMAT_SRCS}
                        WORKING_DIRECTORY "${PROJECT_SOURCE_DIR}"
                        COMMENT "Running clang-format against C/C++ files in src"
                        VERBATIM)
        else()
                message(WARNING "No C/C++ source files found for clang-format")
        endif()

        unset(CLANG_FORMAT_SRCS)
endif()
