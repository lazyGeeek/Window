include(FetchContent)
include(GoogleTest)

set(INSTALL_GTEST OFF)
set(gtest_force_shared_crt ON)
FetchContent_Declare(googletest
    URL https://github.com/google/googletest/releases/download/v1.17.0/googletest-1.17.0.tar.gz
    URL_HASH SHA256=65fab701d9829d38cb77c14acdc431d2108bfdbf8979e40eb8ae567edf10b27c
    DOWNLOAD_EXTRACT_TIMESTAMP OFF
    SYSTEM
    FIND_PACKAGE_ARGS NAMES GTest)
FetchContent_MakeAvailable(googletest)

file(GLOB_RECURSE WINDOW_TEST_SOURCES CONFIGURE_DEPENDS "*.cpp")

add_executable(window_tests ${WINDOW_TEST_SOURCES})
target_link_libraries(window_tests PRIVATE Window GTest::gtest_main ${CMAKE_DL_LIBS})
target_include_directories(window_tests PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/support"
    "${PROJECT_SOURCE_DIR}/src")
window_set_project_options(window_tests)

source_group(TREE "${CMAKE_CURRENT_SOURCE_DIR}" FILES ${WINDOW_TEST_SOURCES})

set(WINDOW_TEST_ENVIRONMENT "SDL_VIDEO_DRIVER=${WINDOW_TEST_VIDEO_DRIVER}")
if(ENABLE_ASAN)
    list(APPEND WINDOW_TEST_ENVIRONMENT
        "LSAN_OPTIONS=suppressions=${CMAKE_CURRENT_SOURCE_DIR}/sanitizers/lsan.supp:print_suppressions=0")
endif()

gtest_discover_tests(window_tests
    WORKING_DIRECTORY "$<TARGET_FILE_DIR:window_tests>"
    PROPERTIES ENVIRONMENT "${WINDOW_TEST_ENVIRONMENT}"
    DISCOVERY_TIMEOUT 60)
