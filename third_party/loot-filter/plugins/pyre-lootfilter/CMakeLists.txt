cmake_minimum_required(VERSION 3.29)
project(loot-filter VERSION 1.4.0 LANGUAGES CXX RC)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

set(PLUGIN_SDK "${CMAKE_CURRENT_SOURCE_DIR}/../../third_party/D2RLoader-PluginSDK"
    CACHE PATH "D2RLoader PluginSDK")
if(NOT EXISTS "${PLUGIN_SDK}/CMakeLists.txt")
    message(FATAL_ERROR "D2RLoader PluginSDK not found at: ${PLUGIN_SDK}")
endif()

set(CHAT_VENDOR "${CMAKE_CURRENT_SOURCE_DIR}/../always-show-sockets/vendor")
set(SETTINGS_VENDOR "${CMAKE_CURRENT_SOURCE_DIR}/vendor/D2RLSettings")

add_library(loot-filter SHARED
    src/plugin.cpp
    src/version.rc
    "${CHAT_VENDOR}/src/native_commands.cpp"
    "${CHAT_VENDOR}/src/image_scan.cpp"
    "${SETTINGS_VENDOR}/src/settings.cpp"
)

include("${PLUGIN_SDK}/cmake/D2RLPluginEmbedConfig.cmake")
d2rlplugin_embed_config(
    TARGET loot-filter
    FILE "${CMAKE_CURRENT_SOURCE_DIR}/loot-filter.toml"
)

target_include_directories(loot-filter PRIVATE
    "${PLUGIN_SDK}/include"
    "${CHAT_VENDOR}/include"
    "${SETTINGS_VENDOR}/include"
    "${CMAKE_CURRENT_SOURCE_DIR}/src"
)

target_compile_definitions(loot-filter PRIVATE
    WIN32_LEAN_AND_MEAN
    NOMINMAX
)

target_compile_options(loot-filter PRIVATE
    "$<$<COMPILE_LANGUAGE:CXX>:/W4;/WX;/guard:cf>"
)
target_link_options(loot-filter PRIVATE /guard:cf)

set_target_properties(loot-filter PROPERTIES
    OUTPUT_NAME "loot-filter"
    PREFIX ""
    SUFFIX ".dll"
)

target_link_libraries(loot-filter PRIVATE Xinput9_1_0)

enable_testing()

add_executable(loot-filter-artifact-tests tests/artifact_tests.cpp)
target_include_directories(loot-filter-artifact-tests PRIVATE "${PLUGIN_SDK}/include")
target_compile_definitions(loot-filter-artifact-tests PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX UNICODE)
target_compile_options(loot-filter-artifact-tests PRIVATE /W4 /WX)
add_dependencies(loot-filter-artifact-tests loot-filter)
add_test(NAME loot-filter-artifact COMMAND loot-filter-artifact-tests "$<TARGET_FILE:loot-filter>")

add_executable(loot-filter-schema-tests tests/schema_and_tables_tests.cpp)
target_include_directories(loot-filter-schema-tests PRIVATE "${PLUGIN_SDK}/include" "${CMAKE_CURRENT_SOURCE_DIR}/src")
target_compile_definitions(loot-filter-schema-tests PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)
target_compile_options(loot-filter-schema-tests PRIVATE /W4 /WX)
add_test(NAME loot-filter-schema COMMAND loot-filter-schema-tests)

add_executable(loot-filter-runtime-tests tests/unit_cache_and_reader_tests.cpp)
target_include_directories(loot-filter-runtime-tests PRIVATE "${PLUGIN_SDK}/include" "${CMAKE_CURRENT_SOURCE_DIR}/src")
target_compile_definitions(loot-filter-runtime-tests PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)
target_compile_options(loot-filter-runtime-tests PRIVATE /W4 /WX)
add_test(NAME loot-filter-runtime COMMAND loot-filter-runtime-tests)
