cmake_minimum_required(VERSION 3.19)
project(ld-sample-app-cpp CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

include(FetchContent)

# ##############################################################################
# Web server: cpp-httplib. It is one header file, downloaded here, so there
# is nothing to install.

# The app only serves plain HTTP, so skip httplib's optional dependencies.
set(HTTPLIB_USE_OPENSSL_IF_AVAILABLE OFF CACHE BOOL "" FORCE)
set(HTTPLIB_USE_ZLIB_IF_AVAILABLE OFF CACHE BOOL "" FORCE)
set(HTTPLIB_USE_BROTLI_IF_AVAILABLE OFF CACHE BOOL "" FORCE)
set(HTTPLIB_USE_ZSTD_IF_AVAILABLE OFF CACHE BOOL "" FORCE)
FetchContent_Declare(httplib
    GIT_REPOSITORY https://github.com/yhirose/cpp-httplib.git
    GIT_TAG v0.70.0
    GIT_SHALLOW TRUE)

# ##############################################################################
# LaunchDarkly C++ server SDK. It is downloaded here and built as part of
# the app. It needs Boost and OpenSSL to be installed (see the README).

# Build only the SDK libraries, not its tests and examples.
set(BUILD_TESTING OFF CACHE BOOL "" FORCE)
set(LD_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
FetchContent_Declare(launchdarkly
    GIT_REPOSITORY https://github.com/launchdarkly/cpp-sdks.git
    GIT_TAG launchdarkly-cpp-server-v3.15.3
    GIT_SHALLOW TRUE)

FetchContent_MakeAvailable(httplib launchdarkly)

# ##############################################################################
# The app. Boost.JSON, which the SDK already needs, writes the JSON.

find_package(Boost 1.81 CONFIG REQUIRED COMPONENTS json)

add_executable(${PROJECT_NAME} main.cc)
target_link_libraries(${PROJECT_NAME} PRIVATE
                      httplib::httplib launchdarkly::server Boost::json)

# ##############################################################################
# `cmake --build build --target run` builds the app if needed, then starts it
# from the project folder, where it finds the .env file and the static folder.

add_custom_target(run
    COMMAND ${PROJECT_NAME}
    WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}
    USES_TERMINAL
    COMMENT "Starting ToggleWear Mini")
