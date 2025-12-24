cmake_minimum_required(VERSION 3.14)
project(raidriar VERSION 1.0.0 LANGUAGES CXX)

# C++17 required for structured bindings and filesystem
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Build type
if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Release)
endif()

# Compiler flags
if(MSVC)
    set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} /W3 /EHsc")
    set(CMAKE_CXX_FLAGS_DEBUG "/Zi /Od")
    set(CMAKE_CXX_FLAGS_RELEASE "/O2")
    add_definitions(-D_CRT_SECURE_NO_WARNINGS -DNOMINMAX)
else()
    set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -Wall -Wextra")
    set(CMAKE_CXX_FLAGS_DEBUG "-g -O0")
    set(CMAKE_CXX_FLAGS_RELEASE "-O3")
endif()

# Find required packages
find_package(Threads REQUIRED)

# Try to find nlohmann_json, if not found, use FetchContent
find_package(nlohmann_json QUIET)
if(NOT nlohmann_json_FOUND)
    message(STATUS "nlohmann_json not found, fetching from GitHub...")
    include(FetchContent)
    FetchContent_Declare(
        json
        URL https://github.com/nlohmann/json/releases/download/v3.11.3/json.tar.xz
    )
    FetchContent_MakeAvailable(json)
endif()

# Include directories
include_directories(${CMAKE_SOURCE_DIR}/src)

# Source files organized by module
set(UTILS_SOURCES
    src/utils/common.cpp
    src/utils/config.cpp
    src/utils/logger.cpp
    src/utils/thread_pool.cpp
    src/utils/signal_handler.cpp
)

set(CORE_SOURCES
    src/core/types.cpp
    src/core/store.cpp
)

set(PROTOCOL_SOURCES
    src/protocol/parser.cpp
)

set(COMMANDS_SOURCES
    src/commands/commands.cpp
)

set(SERVER_SOURCES
    src/server/server.cpp
    src/server/http.cpp
)

# Main executable
add_executable(raidriar
    src/main.cpp
    ${UTILS_SOURCES}
    ${CORE_SOURCES}
    ${PROTOCOL_SOURCES}
    ${COMMANDS_SOURCES}
    ${SERVER_SOURCES}
)

# Link libraries
target_link_libraries(raidriar PRIVATE Threads::Threads nlohmann_json::nlohmann_json)

# Platform-specific linking
if(WIN32)
    target_link_libraries(raidriar PRIVATE ws2_32)
elseif(UNIX AND NOT APPLE)
    target_link_libraries(raidriar PRIVATE stdc++fs)
endif()

# Output directory
set_target_properties(raidriar PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin
)

# Install rules
install(TARGETS raidriar DESTINATION bin)
install(DIRECTORY config/ DESTINATION etc/raidriar)
install(DIRECTORY frontend/ DESTINATION share/raidriar/frontend)

# Custom targets
add_custom_target(run
    COMMAND ${CMAKE_BINARY_DIR}/bin/raidriar
    DEPENDS raidriar
    WORKING_DIRECTORY ${CMAKE_SOURCE_DIR}
    COMMENT "Running Raidriar server..."
)

# Print configuration summary
message(STATUS "")
message(STATUS "Raidriar Configuration:")
message(STATUS "  Version: ${PROJECT_VERSION}")
message(STATUS "  Build type: ${CMAKE_BUILD_TYPE}")
message(STATUS "  C++ Standard: ${CMAKE_CXX_STANDARD}")
message(STATUS "")
