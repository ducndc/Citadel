cmake_minimum_required(VERSION 3.22)
project(citadels LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

if(NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE Release)
endif()

add_compile_options(-Wall -Wextra -Wpedantic)

include(FetchContent)

FetchContent_Declare(
  json
  URL https://github.com/nlohmann/json/releases/download/v3.11.3/json.tar.xz
)
FetchContent_MakeAvailable(json)

option(CITADELS_BUILD_TESTS "Build GoogleTest unit/integration tests" ON)

if(CITADELS_BUILD_TESTS)
  FetchContent_Declare(
    googletest
    URL https://github.com/google/googletest/archive/refs/tags/v1.14.0.tar.gz
  )
  set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
  FetchContent_MakeAvailable(googletest)
endif()

file(GLOB_RECURSE CITADELS_ENGINE_SOURCES CONFIGURE_DEPENDS
  "${CMAKE_SOURCE_DIR}/src/core/*.cpp"
  "${CMAKE_SOURCE_DIR}/src/models/*.cpp"
  "${CMAKE_SOURCE_DIR}/src/systems/*.cpp"
  "${CMAKE_SOURCE_DIR}/src/abilities/*.cpp"
  "${CMAKE_SOURCE_DIR}/src/ai/*.cpp"
)

add_library(citadels_engine STATIC ${CITADELS_ENGINE_SOURCES})
target_include_directories(citadels_engine PUBLIC
  "${CMAKE_SOURCE_DIR}/include"
)
target_link_libraries(citadels_engine PUBLIC nlohmann_json::nlohmann_json)
target_compile_definitions(citadels_engine PUBLIC
  CITADELS_CONFIG_DIR="${CMAKE_SOURCE_DIR}/config"
)

# The CLI (Stage 7) hasn't landed yet, so src/main.cpp doesn't exist on disk; without
# this guard CMake's generate step fails outright (an add_executable with a missing
# source is a hard error), which would also take down citadels_engine/citadels_tests
# since they're configured in the same run. Once Stage 7 adds src/main.cpp this starts
# building unconditionally.
if(EXISTS "${CMAKE_SOURCE_DIR}/src/main.cpp")
  file(GLOB CITADELS_CLI_SOURCES CONFIGURE_DEPENDS "${CMAKE_SOURCE_DIR}/src/cli/*.cpp")
  file(GLOB CITADELS_NET_SOURCES CONFIGURE_DEPENDS "${CMAKE_SOURCE_DIR}/src/net/*.cpp")
  file(GLOB CITADELS_I18N_SOURCES CONFIGURE_DEPENDS "${CMAKE_SOURCE_DIR}/src/i18n/*.cpp")
  add_executable(citadels src/main.cpp ${CITADELS_CLI_SOURCES} ${CITADELS_NET_SOURCES} ${CITADELS_I18N_SOURCES})
  target_link_libraries(citadels PRIVATE citadels_engine)
endif()

if(CITADELS_BUILD_TESTS)
  enable_testing()
  file(GLOB_RECURSE CITADELS_TEST_SOURCES CONFIGURE_DEPENDS
    "${CMAKE_SOURCE_DIR}/tests/unit/*.cpp"
    "${CMAKE_SOURCE_DIR}/tests/integration/*.cpp"
  )
  if(CITADELS_TEST_SOURCES)
    add_executable(citadels_tests ${CITADELS_TEST_SOURCES})
    target_link_libraries(citadels_tests PRIVATE citadels_engine GTest::gtest_main)
    include(GoogleTest)
    gtest_discover_tests(citadels_tests)
  endif()
endif()
