# Window

[![CI](https://github.com/lazyGeeek/Window/actions/workflows/ci.yml/badge.svg?branch=SDL3)](https://github.com/lazyGeeek/Window/actions/workflows/ci.yml)

A C++23 shared library that wraps [SDL3](https://www.libsdl.org/) into a
type-safe, event-driven windowing layer: window lifetime, input, cursor and
displays, for an **OpenGL** or a **Vulkan** renderer, chosen at build time.

This is the `SDL3` branch. The `GLFW` branch has the same API on top of GLFW.

---

## Table of Contents

- [Overview](#overview)
- [Requirements](#requirements)
- [Getting Started](#getting-started)
  - [1. Build Third-Party Dependencies](#1-build-third-party-dependencies)
  - [2. Configure and Build](#2-configure-and-build)
  - [3. Choose the Graphics API: OpenGL or Vulkan](#3-choose-the-graphics-api-opengl-or-vulkan)
  - [4. Run Tests](#4-run-tests)
- [Usage](#usage)
- [Differences from the GLFW Branch](#differences-from-the-glfw-branch)
- [Configuration](#configuration)
- [Project Structure](#project-structure)
- [Continuous Integration](#continuous-integration)
- [Dependencies](#dependencies)

---

## Overview

The application creates an `SDL3` window. `PollEvents()` drains SDL's event
queue and turns each event into a typed event for the listeners of the window
it belongs to; `InputManager`, `Cursor` and `Monitor` query and change the
window's state.

```mermaid
flowchart LR
    App["Application"] -->|"creates, PollEvents()"| Window["SDL3"]
    App -->|"AddListener()"| Window
    Window -->|"IEvent"| Listeners["Listeners"]
    App --> Input["InputManager"]
    App --> Cursor["Cursor"]
    Window --> Monitor["Monitor"]
    Input --> Window
    Cursor --> Window
    Window --> Lib["SDL3 library"]
```

| Type | Header | Role |
| --- | --- | --- |
| `Window::SDL3` | `window/sdl3.hpp` | Creates the window and its OpenGL context or Vulkan-ready window; turns SDL events into typed events. |
| `Window::WindowInit` | `window/sdl3.hpp` | Title and size of a new window. |
| `Window::Monitor` | `window/monitor.hpp` | Display geometry, content scale and video modes. |
| `Window::Eventing::Dispatcher` | `window/eventing/event_dispatcher.hpp` | Thread-safe listener list; `SDL3` derives from it. |
| `Window::Eventing::IEvent` | `window/eventing/event.hpp` | Base of every event; `GetEventType()` tells them apart. |
| Window and input events | `window/eventing/window_events.hpp`, `input_events.hpp` | Resize, move, minimize, maximize, restore, focus, close, keys, mouse buttons, cursor, scroll. |
| `Window::Inputs::InputManager` | `window/inputs/input_manager.hpp` | Polls key and mouse button state. |
| `Window::Cursor::Cursor` | `window/cursor/cursor.hpp` | Cursor position, mode and shape. |
| `Window::Utils` types | `window/utils/` | `Size`, `Position`, `Offset`, `Scale`, comparators, `NonCopyable`. |

Design and internals are described in [docs/Architecture.md](docs/Architecture.md).

---

## Requirements

| Tool | Version |
| --- | --- |
| **CMake** | ≥ 3.25 |
| **C++ compiler** | Clang with C++23 support (CI: Clang 21), including sanitizer and coverage runtimes for those presets |
| **clang-tidy** | Any recent version; runs in Debug builds |
| **Build generator** | Ninja |
| **Python** | 3.x, for the dependency script |
| **Vulkan SDK / loader** | Only with `WINDOW_USE_VULKAN=ON` |
| **X11 and/or Wayland development headers** | Linux only, to build SDL3 (see [SDL's list](https://wiki.libsdl.org/SDL3/README-linux#build-dependencies)) |

GoogleTest is downloaded automatically when tests are enabled, unless it is
already installed.

---

## Getting Started

### 1. Build Third-Party Dependencies

From the project root:

```sh
python3 thirdparty/build_dependencies.py   # Windows: python thirdparty\build_dependencies.py
```

The script downloads the SDL 3.4.22 source release once into
`thirdparty/downloads/`, checks its SHA-256, builds it as a shared library and
stages it:

```
thirdparty/
├── include/    SDL3 headers
├── libs/       Import and static libraries (.lib, .a, .dylib)
└── bins/       Runtime libraries (.dll, .so, .pdb)
```

To build offline, put `SDL3-3.4.22.zip` next to the script. On Linux, SDL
refuses to configure when the development package of an optional feature
(an X11 extension, PipeWire, ...) is missing; the script turns such features
off one at a time and lists them at the end. X11 or Wayland themselves are
still required. The script exits with a non-zero code when a step fails.

#### SDL3

When configuring, Window takes the first of these and prints which one it
uses (`-- Window uses SDL3 ...`):

1. An `SDL3::SDL3` target that the parent project defines before adding Window.
2. The SDL3 built by the dependency script. Window then defines the
   `SDL3::SDL3` target itself and copies the runtime libraries next to its own.
3. An installed SDL 3.2+, through `find_package(SDL3)`: for example
   `sudo apt install libsdl3-dev`, or `-DSDL3_DIR=<dir>`.

Either way, `SDL3::SDL3` is a global target that other projects in the same
build can link to, so the whole program shares one SDL.

### 2. Configure and Build

Window uses [CMake presets](https://cmake.org/cmake/help/latest/manual/cmake-presets.7.html):

```sh
cmake --preset debug
cmake --build --preset debug
```

| Preset | Build type | Purpose |
| --- | --- | --- |
| `debug` | Debug | Everyday development (strict warnings, clang-tidy) |
| `release` | Release | Optimized build, without clang-tidy |
| `tests` | Debug | Unit tests |
| `asan` | Debug | Unit tests with ASan and UBSan |
| `tsan` | Debug | Unit tests with TSan |
| `coverage` | Debug | Unit tests with coverage data |

Binaries go to `bin/<arch>/<os>/<config>`, for example `bin/x86_64/linux/Debug`.
Test and instrumented builds add a suffix (`Debug-tests`, `Debug-asan`, ...), so
presets don't overwrite each other's files.

### 3. Choose the Graphics API: OpenGL or Vulkan

Window is built for **exactly one** graphics API, selected by the
`WINDOW_USE_VULKAN` option. The default is OpenGL. Every preset accepts the
option:

```sh
cmake --preset debug -DWINDOW_USE_VULKAN=ON
cmake --build --preset debug
```

| `WINDOW_USE_VULKAN` | Window | Compile definition |
| --- | --- | --- |
| `OFF` | `SDL_WINDOW_OPENGL` with a core profile context, the newest the driver offers from 4.6 down to 3.2 | `WINDOW_USE_OPENGL` |
| `ON` | `SDL_WINDOW_VULKAN`, no context; links the Vulkan loader | `WINDOW_USE_VULKAN` |

The compile definition is passed on to everything that links to `Window`.
With Vulkan, create the surface with `SDL_Vulkan_CreateSurface(GetWindow(), ...)`;
`SwapBuffers()` and `GetContext()` are for OpenGL only.

### 4. Run Tests

```sh
cmake --preset tests
cmake --build --preset tests
ctest --preset tests
```

The window, cursor, input and monitor tests create real windows and OpenGL
contexts. By default they use SDL's `offscreen` video driver, which renders
through EGL and needs no display, so no window appears on screen. To run them
against a real display server instead:

```sh
cmake --preset tests -DWINDOW_TEST_VIDEO_DRIVER=x11
xvfb-run -a ctest --preset tests        # or a desktop session
```

Tests that cannot create a window are skipped with the reason.

The `asan` preset loads LeakSanitizer suppressions for graphics drivers from
`tests/sanitizers/lsan.supp`.

---

## Usage

Link against the `Window` target (alias `Window::Window`) and include headers
from `include/`. SDL3's headers come with it.

### Creating a Window

```cpp
#include "window/sdl3.hpp"

int main()
{
    Window::WindowInit init {
        .Title = "My Application",
        .Size  = { .Width = 1280, .Height = 720 },
    };

    Window::SDL3 window { init };

    while (!window.ShouldClose())
    {
        window.PollEvents();

#ifndef WINDOW_USE_VULKAN
        // Render with OpenGL, then present
        window.SwapBuffers();
#endif
    }

    return 0;
}
```

### Handling Events

`SDL3` inherits from `Eventing::Dispatcher`. Register listeners to react to
window and input events:

```cpp
#include "window/sdl3.hpp"
#include "window/eventing/window_events.hpp"
#include "window/eventing/input_events.hpp"

Window::SDL3 window;

window.AddListener([](Window::Eventing::IEvent& event) {
    using namespace Window::Eventing;

    switch (event.GetEventType())
    {
    case EEventType::WindowResize: {
        auto& e = static_cast<WindowResizeEvent&>(event);
        // Handle resize: e.GetWidth(), e.GetHeight()
        break;
    }
    case EEventType::KeyPress: {
        auto& e = static_cast<KeyPressEvent&>(event);
        // Handle key: e.GetKey()
        break;
    }
    default:
        break;
    }
});
```

Listeners are identified by `ListenerID` and can be removed at any time:

```cpp
auto id = window.AddListener(myCallback);
window.RemoveListener(id);
```

### Raw SDL Events

Code that needs SDL's own events, such as an ImGui platform backend, registers
an SDL event watch (`SDL_AddEventWatch`). A watch sees every event as SDL
queues it, before `PollEvents()` dispatches it, so it does not depend on the
order in which the application polls.

### Polling Input State

```cpp
#include "window/inputs/input_manager.hpp"

Window::Inputs::InputManager input { window };

if (input.IsKeyPressed(Window::Inputs::EKey::Escape))
    window.SetShouldClose(true);
```

### Managing the Cursor

```cpp
#include "window/cursor/cursor.hpp"

Window::Cursor::Cursor cursor { window };

cursor.SetMode(Window::Cursor::ECursorMode::Disabled);  // relative mouse mode
cursor.SetShape(Window::Cursor::ECursorShape::CrossHair);
cursor.SetPosition({ .X = 400.0, .Y = 300.0 });
```

---

## Differences from the GLFW Branch

The public API matches the `GLFW` branch, except where SDL3 works differently:

| Area | GLFW branch | SDL3 branch |
| --- | --- | --- |
| Window class | `Window::GLFW`, `window/glfw.hpp` | `Window::SDL3`, `window/sdl3.hpp` |
| Native handle | `GLFWwindow*` | `SDL_Window*`, plus `GetWindowID()` and `GetContext()` |
| `PollEvents()` | `const` | non-`const`: it dispatches the events |
| Several windows | One per process | Any number; events are routed by window ID |
| `Monitor` | Wraps `GLFWmonitor*`; gamma ramps; physical size in mm | Wraps `SDL_DisplayID`; no gamma (SDL3 has none); `GetSize()` in screen coordinates |
| Restore | Reported as maximize | `WindowRestoreEvent` |
| Key values | GLFW key codes | The same `EKey` values, translated from SDL scancodes |
| Cursor enums | GLFW constants | Plain enumerators; `Cursor::GetMode()` added |
| Key repeat | Not reported | Not reported |

---

## Configuration

| CMake option | Default | Description |
| --- | --- | --- |
| `WINDOW_USE_VULKAN` | `OFF` | `ON`: Vulkan windows without a context. `OFF`: OpenGL contexts. |
| `WINDOW_STRICT` | `ON` when top-level | Warnings as errors; clang-tidy in Debug. |
| `BUILD_TESTING` | `OFF` | Build the GoogleTest suite (set by the test presets). |
| `WINDOW_TEST_VIDEO_DRIVER` | `offscreen` | `SDL_VIDEO_DRIVER` for the tests. |
| `ENABLE_ASAN` / `ENABLE_TSAN` / `ENABLE_COVERAGE` | `OFF` | Instrumentation (set by the presets). |

### As a Subproject

A parent project adds Window with `add_subdirectory(Window)`. As a
subproject, Window uses the parent's compiler, generator and output
directories, doesn't build its tests, and doesn't enforce `WINDOW_STRICT`
unless the parent sets it.

```cmake
add_subdirectory(Window)
target_link_libraries(MyApp PRIVATE Window::Window)
```

Projects added after Window can link the same SDL through the `SDL3::SDL3`
target.

---

## Project Structure

```
Window/
├── .github/workflows/ci.yml   CI: build, clang-tidy, tests (+ASan, coverage), formatting
├── cmake/
│   ├── WindowCheckTools.cmake          Checks for Ninja, Clang, clang-tidy, runtimes
│   ├── WindowOutputDirectories.cmake   bin/<arch>/<os>/<config>
│   ├── WindowProjectOptions.cmake      Warnings, clang-tidy, sanitizers, coverage
│   ├── WindowRemoveCoverageData.cmake  Deletes stale .gcda files before linking
│   └── WindowThirdParty.cmake          SDL3 (parent target, bundled, installed), Vulkan
├── docs/Architecture.md       Design and internals
├── include/window/            Public headers
│   ├── sdl3.hpp, monitor.hpp
│   ├── cursor/                Cursor, ECursorMode, ECursorShape
│   ├── eventing/              Dispatcher, IEvent, window and input events
│   ├── inputs/                InputManager, EKey, EMouseButton, states
│   └── utils/                 Geometry types, comparators, NonCopyable
├── src/                       Implementation; inputs/key_mapping.hpp translates SDL input
├── tests/                     GoogleTest suite (mirrors src)
│   ├── sanitizers/lsan.supp   LeakSanitizer suppressions for drivers
│   └── support/               SDL3 fixture, test dispatcher
├── thirdparty/                SDL3 build script
├── CMakeLists.txt
└── CMakePresets.json
```

New `.cpp` files in `src/` and `tests/` are picked up automatically.

---

## Continuous Integration

[`.github/workflows/ci.yml`](.github/workflows/ci.yml) runs on Ubuntu 24.04
with Clang 21:

| Job | What it does |
| --- | --- |
| `tests` | Debug build with clang-tidy and `-Werror`; all tests on Xvfb (X11, Mesa llvmpipe). |
| `asan` | The same, under ASan and UBSan. |
| `coverage` | The same, with coverage; the HTML report is uploaded as an artifact. |
| `release` | Optimized build. |
| `clang-format` | Checks formatting against `.clang-format`. |

The `tests`, `asan`, `coverage` and `release` jobs run twice, once per graphics
API (`WINDOW_USE_VULKAN=OFF` and `ON`). CI builds SDL3 with the dependency
script and caches the download.

---

## Dependencies

| Dependency | Version | Role |
| --- | --- | --- |
| [SDL](https://www.libsdl.org/) | 3.4.22 | Windows, contexts and input; built by the dependency script, see [SDL3](#sdl3) |
| [Vulkan SDK](https://vulkan.lunarg.com/) | 1.3+ | Vulkan loader (only with `WINDOW_USE_VULKAN=ON`) |
| [GoogleTest](https://github.com/google/googletest) | 1.17.0 | Unit tests (`FetchContent`) |
