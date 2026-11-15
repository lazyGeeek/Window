set(WINDOW_THIRDPARTY_DIR "${PROJECT_SOURCE_DIR}/thirdparty")

if(WINDOW_USE_VULKAN)
    find_package(Vulkan REQUIRED)
endif()

# ---- GLFW: a parent's target, the bundled build, or an installed GLFW --------

set(WINDOW_GLFW_RUNTIME_FILES "")

if(TARGET glfw)
    message(STATUS "Window uses GLFW from the target 'glfw'")
else()
    find_library(WINDOW_GLFW_LIBRARY NAMES glfw glfw3dll glfw3
        PATHS "${WINDOW_THIRDPARTY_DIR}/libs" "${WINDOW_THIRDPARTY_DIR}/bins"
        NO_DEFAULT_PATH NO_CACHE)

    if(WINDOW_GLFW_LIBRARY AND EXISTS "${WINDOW_THIRDPARTY_DIR}/include/GLFW/glfw3.h")
        file(GLOB WINDOW_GLFW_RUNTIME_FILES "${WINDOW_THIRDPARTY_DIR}/bins/*")

        add_library(glfw SHARED IMPORTED GLOBAL)
        set_target_properties(glfw PROPERTIES
            INTERFACE_INCLUDE_DIRECTORIES "${WINDOW_THIRDPARTY_DIR}/include")
        if(WIN32)
            file(GLOB window_glfw_dll "${WINDOW_THIRDPARTY_DIR}/bins/glfw*.dll")
            set_target_properties(glfw PROPERTIES
                IMPORTED_IMPLIB "${WINDOW_GLFW_LIBRARY}"
                IMPORTED_LOCATION "${window_glfw_dll}")
        else()
            set_target_properties(glfw PROPERTIES
                IMPORTED_LOCATION "${WINDOW_GLFW_LIBRARY}")
        endif()
        message(STATUS "Window uses the bundled GLFW ${WINDOW_GLFW_LIBRARY}")
    else()
        find_package(glfw3 3.3 CONFIG QUIET)
        if(NOT TARGET glfw)
            message(FATAL_ERROR
                "Window needs GLFW 3.3+. Either:\n"
                "  - run 'python3 thirdparty/build_dependencies.py' from the "
                "Window folder, or\n"
                "  - install GLFW (e.g. libglfw3-dev) or set glfw3_DIR, or\n"
                "  - define a 'glfw' target before adding Window.")
        endif()
        message(STATUS "Window uses the installed GLFW ${glfw3_VERSION}")
    endif()
endif()

# ---- Linking -----------------------------------------------------------------

function(window_link_thirdparty target)
    target_compile_definitions(${target} PUBLIC GLFW_INCLUDE_NONE)
    target_link_libraries(${target} PUBLIC glfw)

    if(WINDOW_USE_VULKAN)
        target_link_libraries(${target} PUBLIC Vulkan::Vulkan)
    endif()

    if(WINDOW_GLFW_RUNTIME_FILES)
        add_custom_command(TARGET ${target} POST_BUILD
            COMMAND "${CMAKE_COMMAND}" -E copy_if_different
                ${WINDOW_GLFW_RUNTIME_FILES} "$<TARGET_FILE_DIR:${target}>"
            VERBATIM)
    endif()
endfunction()
