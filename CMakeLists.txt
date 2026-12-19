cmake_minimum_required(VERSION 3.25)

list(APPEND CMAKE_MODULE_PATH "${CMAKE_CURRENT_SOURCE_DIR}/cmake")

if(CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR)
    include(WindowCheckTools)
    window_check_build_tools()
endif()

project(Window LANGUAGES C CXX)

# ---- Options -----------------------------------------------------------------

option(WINDOW_USE_VULKAN "Create Vulkan windows (ON) or OpenGL contexts (OFF)" OFF)
option(WINDOW_STRICT "Warnings as errors and clang-tidy in Debug" ${PROJECT_IS_TOP_LEVEL})
option(BUILD_TESTING "Build the unit tests" OFF)
set(WINDOW_TEST_VIDEO_DRIVER "offscreen" CACHE STRING
    "SDL video driver for the unit tests (offscreen needs no display; x11 or wayland use a real one)")
option(ENABLE_ASAN "Build with ASan and UBSan" OFF)
option(ENABLE_TSAN "Build with TSan" OFF)
option(ENABLE_COVERAGE "Build with coverage instrumentation" OFF)

if(WINDOW_USE_VULKAN)
    message(STATUS "Window graphics API: Vulkan")
else()
    message(STATUS "Window graphics API: OpenGL")
endif()

if(PROJECT_IS_TOP_LEVEL)
    window_check_compiler()
    if(NOT CMAKE_CONFIGURATION_TYPES AND NOT CMAKE_BUILD_TYPE)
        set(CMAKE_BUILD_TYPE Debug CACHE STRING "Build type" FORCE)
    endif()
endif()

# ---- Global settings ---------------------------------------------------------

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
set(CMAKE_WINDOWS_EXPORT_ALL_SYMBOLS ON)

if(PROJECT_IS_TOP_LEVEL)
    include(WindowOutputDirectories)
endif()

include(WindowProjectOptions)
include(WindowThirdParty)

# ---- Targets -----------------------------------------------------------------

file(GLOB_RECURSE WINDOW_SOURCES CONFIGURE_DEPENDS "src/*.cpp")
file(GLOB_RECURSE WINDOW_HEADERS CONFIGURE_DEPENDS
    "include/window/*.hpp" "include/window/*.inl" "src/*.hpp")

add_library(Window SHARED ${WINDOW_SOURCES} ${WINDOW_HEADERS})
add_library(Window::Window ALIAS Window)
target_compile_features(Window PUBLIC cxx_std_23)
target_include_directories(Window
    PUBLIC "$<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>"
    PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/src")
target_compile_definitions(Window PUBLIC
    $<IF:$<BOOL:${WINDOW_USE_VULKAN}>,WINDOW_USE_VULKAN,WINDOW_USE_OPENGL>)

window_link_thirdparty(Window)
window_set_project_options(Window)

source_group(TREE "${CMAKE_CURRENT_SOURCE_DIR}" FILES ${WINDOW_SOURCES} ${WINDOW_HEADERS})

# ---- Tests -------------------------------------------------------------------

if(BUILD_TESTING AND PROJECT_IS_TOP_LEVEL)
    enable_testing()
    add_subdirectory(tests)
endif()
