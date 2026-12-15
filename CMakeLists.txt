cmake_minimum_required(VERSION 3.19)
project(ld-sample-app-cpp CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# ##############################################################################
# Web framework (cpp-httplib) and templates (inja); both are header-only and
# fetched at configure time, so there is nothing to install.

include(FetchContent)

# The app only serves plain HTTP, so skip httplib's optional dependencies
set(HTTPLIB_USE_OPENSSL_IF_AVAILABLE OFF CACHE BOOL "" FORCE)
set(HTTPLIB_USE_ZLIB_IF_AVAILABLE OFF CACHE BOOL "" FORCE)
set(HTTPLIB_USE_BROTLI_IF_AVAILABLE OFF CACHE BOOL "" FORCE)
set(HTTPLIB_USE_ZSTD_IF_AVAILABLE OFF CACHE BOOL "" FORCE)
FetchContent_Declare(httplib
    GIT_REPOSITORY https://github.com/yhirose/cpp-httplib.git
    GIT_TAG v0.70.0
    GIT_SHALLOW TRUE)

set(INJA_BUILD_TESTS OFF CACHE BOOL "" FORCE)
set(BUILD_BENCHMARK OFF CACHE BOOL "" FORCE)
set(INJA_INSTALL OFF CACHE BOOL "" FORCE)
FetchContent_Declare(inja
    GIT_REPOSITORY https://github.com/pantor/inja.git
    GIT_TAG v3.5.0
    GIT_SHALLOW TRUE)

FetchContent_MakeAvailable(httplib inja)

# ##############################################################################

# Build only the SDK libraries. Skipping the SDK's unit tests and examples
# shortens the build, and its tests compile everything with sanitizers enabled.
set(BUILD_TESTING OFF CACHE BOOL "" FORCE)
set(LD_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
add_subdirectory(cpp-sdks)

add_executable(${PROJECT_NAME} main.cc LDClient.cc)
target_include_directories(${PROJECT_NAME} PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(${PROJECT_NAME} PRIVATE
                      httplib::httplib pantor::inja launchdarkly::server)

# ##############################################################################

# Copy static files and views to the build directory so they are found when the
# app runs from build/. Runs on every build so template edits are picked up.
add_custom_target(assets ALL
    COMMAND ${CMAKE_COMMAND} -E copy_directory
        ${CMAKE_CURRENT_SOURCE_DIR}/static
        ${CMAKE_CURRENT_BINARY_DIR}/static
    COMMAND ${CMAKE_COMMAND} -E copy_directory
        ${CMAKE_CURRENT_SOURCE_DIR}/views
        ${CMAKE_CURRENT_BINARY_DIR}/views
)

configure_file(
    ${CMAKE_CURRENT_SOURCE_DIR}/.env.example
    ${CMAKE_CURRENT_BINARY_DIR}/.env.example
    COPYONLY
)
