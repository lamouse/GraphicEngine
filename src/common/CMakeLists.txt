set(LIB_NAME common)

add_library(${LIB_NAME} STATIC
    logger/logger.cpp
    log.hpp
    thread/thread.cpp
)

target_sources(${LIB_NAME} PUBLIC
    FILE_SET CXX_MODULES
    FILES
    common_module.ixx
    common_types.ixx
    unique_function.ixx
    math.ixx

    # logger
    logger/logger.ixx

    setting/setting_enums.ixx

    # utils
    utils/enum_util.ixx
    utils/utils_module.ixx

    # thread
    thread/thread.ixx
    thread/thread_worker.ixx
    thread/thread_module.ixx

    #container
    container/container_module.ixx
    container/slot_vector.ixx
)

target_link_libraries(${LIB_NAME} PUBLIC spdlog::spdlog)
