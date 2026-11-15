# Window

[![CI](https://github.com/lazyGeeek/Window/actions/workflows/ci.yml/badge.svg)](https://github.com/lazyGeeek/Window/actions/workflows/ci.yml)

A C++23 shared library that wraps [GLFW](https://www.glfw.org/) into a
type-safe, event-driven windowing layer: window lifetime, input, cursor and
monitors, for an **OpenGL** or a **Vulkan** renderer, chosen at build time.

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
  - [Creating a Window](#creating-a-window)
  - [Handling Events](#handling-events)
  - [Polling Input State](#polling-input-state)
  - [Managing the Cursor](#managing-the-cursor)
- [Configuration](#configuration)
- [Project Structure](#project-structure)
- [Continuous Integration](#continuous-integration)
- [Dependencies](#dependencies)

---

## Overview

The application creates one `GLFW` window. GLFW's callbacks become typed
events that listeners receive; `InputManager`, `Cursor` and `Monitor` query
and change the window's state.

```mermaid
flowchart LR
    App["Application"] -->|"creates, PollEvents()"| Window["GLFW"]
    App -->|"AddListener()"| Window
    Window -->|"IEvent"| Listeners["Listeners"]
    App --> Input["InputManager"]
    App --> Cursor["Cursor"]
    App --> Monitor["Monitor"]
    Input --> Window
    Cursor --> Window
    Window --> Lib["GLFW library"]
```

| Type | Header | Role |
| --- | --- | --- |
| `Window::GLFW` | `window/glfw.hpp` | Creates the window and its OpenGL context or Vulkan-ready surface; turns callbacks into events. |
| `Window::WindowInit` | `window/glfw.hpp` | Title and size of a new window. |
| `Window::Monitor` | `window/monitor.hpp` | Monitor geometry, video modes and gamma. |
| `Window::Eventing::Dispatcher` | `window/eventing/event_dispatcher.hpp` | Thread-safe listener list; `GLFW` derives from it. |
| `Window::Eventing::IEvent` | `window/eventing/event.hpp` | Base of every event; `GetEventType()` tells them apart. |
| Window and input events | `window/eventing/window_events.hpp`, `input_events.hpp` | Resize, move, focus, close, keys, mouse buttons, cursor, scroll. |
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
| **X11 development headers** | Linux only, to build GLFW (`libx11-dev libxrandr-dev libxinerama-dev libxcursor-dev libxi-dev`) |

GoogleTest is downloaded automatically when tests are enabled, unless it is
already installed.

---

## Getting Started

### 1. Build Third-Party Dependencies

From the project root:

```sh
python3 thirdparty/build_dependencies.py   # Windows: python thirdparty\build_dependencies.py
```

The script builds GLFW 3.3.8 from `thirdparty/glfw-3.3.8.zip` as a shared
library and stages it:

```
thirdparty/
├── include/    GLFW headers
├── libs/       Import and static libraries (.lib, .a, .dylib)
└── bins/       Runtime libraries (.dll, .so, .pdb)
```

The script exits with a non-zero code when a step fails.

#### GLFW

When configuring, Window takes the first of these and prints which one it
uses (`-- Window uses GLFW ...`):

1. A `glfw` target that the parent project defines before adding Window.
2. The GLFW built by the dependency script. Window then defines the `glfw`
   target itself and copies the runtime libraries next to its own.
3. An installed GLFW 3.3+, through `find_package(glfw3)`: for example
   `sudo apt install libglfw3-dev`, or `-Dglfw3_DIR=<dir>`.

Either way, `glfw` is a global target that other projects in the same build
can link to, so the whole program shares one GLFW.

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

The configure output shows the choice: `-- Window graphics API: Vulkan`. The
option is stored in the build folder's CMake cache, so it sticks until you
pass it again.

| `WINDOW_USE_VULKAN` | Window | Compile definition |
| --- | --- | --- |
| `OFF` | OpenGL core profile context, the newest the driver offers from 4.6 down to 3.2 | `WINDOW_USE_OPENGL` |
| `ON` | No context (`GLFW_NO_API`); links the Vulkan loader | `WINDOW_USE_VULKAN` |

The compile definition is passed on to everything that links to `Window`.
With Vulkan, create the surface and swap chain from `GetWindow()`;
`SwapBuffers()` is for OpenGL only.

### 4. Run Tests

```sh
cmake --preset tests
cmake --build --preset tests
ctest --preset tests
```

Window, cursor, input and monitor tests open real windows and need a display.
On a headless Linux machine, run them under Xvfb with Mesa's software drivers:

```sh
sudo apt install xvfb libgl1-mesa-dri mesa-vulkan-drivers
xvfb-run -a ctest --preset tests
```

`GlfwFixture.ListenerReceivesResizeOnSetSize` expects the resize event in the
same `PollEvents()` call. Window managers that resize asynchronously make it
fail; Xvfb resizes at once.

The `asan` preset loads LeakSanitizer suppressions for graphics drivers from
`tests/sanitizers/lsan.supp`.

---

## Usage

Link against the `Window` target (alias `Window::Window`) and include headers
from `include/`. GLFW's header comes with it, with `GLFW_INCLUDE_NONE` defined.

### Creating a Window

```cpp
#include "window/glfw.hpp"

int main()
{
    Window::WindowInit init {
        .Title = "My Application",
        .Size  = { .Width = 1280, .Height = 720 },
    };

    Window::GLFW window { init };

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

`GLFW` inherits from `Eventing::Dispatcher`. Register listeners to react to window and input events:

```cpp
#include "window/glfw.hpp"
#include "window/eventing/window_events.hpp"
#include "window/eventing/input_events.hpp"

Window::GLFW window;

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
    case EEventType::MouseScroll: {
        auto& e = static_cast<MouseScrollEvent&>(event);
        // Handle scroll: e.GetOffsetX(), e.GetOffsetY()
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

### Polling Input State

For frame-synchronous input checks, use `InputManager`:

```cpp
#include "window/inputs/input_manager.hpp"

Window::Inputs::InputManager input { window };

if (input.IsKeyPressed(Window::Inputs::EKey::Escape))
    window.SetShouldClose(true);

if (input.IsMouseButtonPressed(Window::Inputs::EMouseButton::Left))
{
    // Primary mouse button held
}
```

### Managing the Cursor

```cpp
#include "window/cursor/cursor.hpp"

Window::Cursor::Cursor cursor { window };

cursor.SetMode(Window::Cursor::ECursorMode::Disabled);  // FPS-style capture
cursor.SetShape(Window::Cursor::ECursorShape::CrossHair);
cursor.SetPosition({ .X = 400.0, .Y = 300.0 });
```

---

## Configuration

| CMake option | Default | Description |
| --- | --- | --- |
| `WINDOW_USE_VULKAN` | `OFF` | `ON`: Vulkan windows without a context. `OFF`: OpenGL contexts. |
| `WINDOW_STRICT` | `ON` when top-level | Warnings as errors; clang-tidy in Debug. |
| `BUILD_TESTING` | `OFF` | Build the GoogleTest suite (set by the test presets). |
| `ENABLE_ASAN` / `ENABLE_TSAN` / `ENABLE_COVERAGE` | `OFF` | Instrumentation (set by the presets). |

### As a Subproject

A parent project adds Window with `add_subdirectory(Window)`. As a
subproject, Window uses the parent's compiler, generator and output
directories, doesn't build its tests, and doesn't enforce `WINDOW_STRICT`
unless the parent sets it.

```cmake
set(WINDOW_USE_VULKAN ON CACHE BOOL "" FORCE)
add_subdirectory(Window)
target_link_libraries(MyApp PRIVATE Window::Window)
```

Projects added after Window can link the same GLFW through the `glfw` target.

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
│   └── WindowThirdParty.cmake          GLFW (parent target, bundled, installed), Vulkan
├── docs/Architecture.md       Design and internals
├── include/window/            Public headers
│   ├── glfw.hpp, monitor.hpp
│   ├── cursor/                Cursor, ECursorMode, ECursorShape
│   ├── eventing/              Dispatcher, IEvent, window and input events
│   ├── inputs/                InputManager, EKey, EMouseButton, states
│   └── utils/                 Geometry types, comparators, NonCopyable
├── src/                       Implementation (mirrors include/window)
├── tests/                     GoogleTest suite (mirrors src)
│   ├── sanitizers/lsan.supp   LeakSanitizer suppressions for drivers
│   └── support/               GLFW fixture, test dispatcher
├── thirdparty/                GLFW archive and build script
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
| `tests` | Debug build with clang-tidy and `-Werror`; all tests under Xvfb (Mesa llvmpipe). |
| `asan` | The same, under ASan and UBSan. |
| `coverage` | The same, with coverage; the HTML report is uploaded as an artifact. |
| `release` | Optimized build. |
| `clang-format` | Checks formatting against `.clang-format`. |

The `tests`, `asan`, `coverage` and `release` jobs run twice, once per graphics
API (`WINDOW_USE_VULKAN=OFF` and `ON`). CI builds GLFW with the dependency
script.

---

## Dependencies

| Dependency | Version | Role |
| --- | --- | --- |
| [GLFW](https://www.glfw.org/) | 3.3.8 | Windows, contexts and input; built by the dependency script, see [GLFW](#glfw) |
| [Vulkan SDK](https://vulkan.lunarg.com/) | 1.3+ | Vulkan loader (only with `WINDOW_USE_VULKAN=ON`) |
| [GoogleTest](https://github.com/google/googletest) | 1.17.0 | Unit tests (`FetchContent`) |
