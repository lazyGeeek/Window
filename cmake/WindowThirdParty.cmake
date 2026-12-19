set(WINDOW_THIRDPARTY_DIR "${PROJECT_SOURCE_DIR}/thirdparty")

if(WINDOW_USE_VULKAN)
    find_package(Vulkan REQUIRED)
endif()

# ---- SDL3: a parent's target, the bundled build, or an installed SDL3 --------

set(WINDOW_SDL3_RUNTIME_FILES "")

if(TARGET SDL3::SDL3)
    message(STATUS "Window uses SDL3 from the target 'SDL3::SDL3'")
else()
    find_library(WINDOW_SDL3_LIBRARY NAMES SDL3
        PATHS "${WINDOW_THIRDPARTY_DIR}/libs" "${WINDOW_THIRDPARTY_DIR}/bins"
        NO_DEFAULT_PATH NO_CACHE)

    if(WINDOW_SDL3_LIBRARY AND EXISTS "${WINDOW_THIRDPARTY_DIR}/include/SDL3/SDL.h")
        file(GLOB WINDOW_SDL3_RUNTIME_FILES "${WINDOW_THIRDPARTY_DIR}/bins/*")

        add_library(SDL3::SDL3 SHARED IMPORTED GLOBAL)
        set_target_properties(SDL3::SDL3 PROPERTIES
            INTERFACE_INCLUDE_DIRECTORIES "${WINDOW_THIRDPARTY_DIR}/include")
        if(WIN32)
            file(GLOB window_sdl3_dll "${WINDOW_THIRDPARTY_DIR}/bins/SDL3*.dll")
            set_target_properties(SDL3::SDL3 PROPERTIES
                IMPORTED_IMPLIB "${WINDOW_SDL3_LIBRARY}"
                IMPORTED_LOCATION "${window_sdl3_dll}")
        else()
            set_target_properties(SDL3::SDL3 PROPERTIES
                IMPORTED_LOCATION "${WINDOW_SDL3_LIBRARY}")
        endif()
        message(STATUS "Window uses the bundled SDL3 ${WINDOW_SDL3_LIBRARY}")
    else()
        find_package(SDL3 3.2 CONFIG QUIET COMPONENTS SDL3-shared)
        if(NOT TARGET SDL3::SDL3)
            message(FATAL_ERROR
                "Window needs SDL 3.2+. Either:\n"
                "  - run 'python3 thirdparty/build_dependencies.py' from the "
                "Window folder, or\n"
                "  - install SDL3 (e.g. libsdl3-dev) or set SDL3_DIR, or\n"
                "  - define an 'SDL3::SDL3' target before adding Window.")
        endif()
        message(STATUS "Window uses the installed SDL3 ${SDL3_VERSION}")
    endif()
endif()

# ---- Linking -----------------------------------------------------------------

function(window_link_thirdparty target)
    target_link_libraries(${target} PUBLIC SDL3::SDL3)

    if(WINDOW_USE_VULKAN)
        target_link_libraries(${target} PUBLIC Vulkan::Vulkan)
    endif()

    if(WINDOW_SDL3_RUNTIME_FILES)
        add_custom_command(TARGET ${target} POST_BUILD
            COMMAND "${CMAKE_COMMAND}" -E copy_if_different
                ${WINDOW_SDL3_RUNTIME_FILES} "$<TARGET_FILE_DIR:${target}>"
            VERBATIM)
    endif()
endfunction()
