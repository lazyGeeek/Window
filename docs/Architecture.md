# Window Architecture

This document describes how the Window library is put together: its layers,
the lifetime of its objects, how events flow, and the build. For building and
using the library, see the [README](../README.md).

## Purpose and scope

Window wraps [GLFW](https://www.glfw.org/) for C++23 applications and gives
them:

- **A window**: `GLFW` creates the native window with an OpenGL context, or
  without one for Vulkan. Exactly one API is built, selected with
  `WINDOW_USE_VULKAN`.
- **Events**: GLFW callbacks become typed `IEvent` objects delivered to
  listeners.
- **Input and cursor**: `InputManager` polls keys and mouse buttons; `Cursor`
  sets position, mode and shape.
- **Monitors**: `Monitor` reads geometry, video modes and gamma.

## Layers

```mermaid
flowchart TB
    App["Application"]

    subgraph WindowLib["Window library"]
        GLFWWin["GLFW (window)"]
        subgraph Eventing
            Dispatcher["Dispatcher"]
            Events["IEvent: window and input events"]
        end
        Input["Inputs::InputManager"]
        Cursor["Cursor::Cursor"]
        Monitor["Monitor"]
        Types["Utils: Size, Position, Offset, Scale, NonCopyable"]
    end

    GlfwLib["GLFW library (glfw target)"]
    VulkanSDK["Vulkan loader"]

    App -->|"creates, PollEvents()"| GLFWWin
    App -->|"AddListener()"| Dispatcher
    App --> Input
    App --> Cursor
    App --> Monitor
    GLFWWin -.derives.-> Dispatcher
    GLFWWin -->|"Invoke()"| Events
    GLFWWin --> Monitor
    Input --> GLFWWin
    Cursor --> GLFWWin
    GLFWWin --> GlfwLib
    Monitor --> GlfwLib
    GLFWWin -.Vulkan builds.-> VulkanSDK
```

| Layer | Namespace | Responsibility |
| --- | --- | --- |
| Window | `Window` | GLFW initialization, the native window, its context and state. |
| Monitor | `Window` | Monitor lookup, geometry, video modes, gamma. |
| Eventing | `Window::Eventing` | Event types and the thread-safe `Dispatcher`. |
| Inputs | `Window::Inputs` | `EKey`, `EMouseButton`, their states and `InputManager`. |
| Cursor | `Window::Cursor` | `ECursorMode`, `ECursorShape` and `Cursor`. |
| Utils | `Window::Utils` | Geometry types, epsilon comparators, `NonCopyable`. |

## Source layout

```
include/window/
├── glfw.hpp                   GLFW, WindowInit
├── monitor.hpp                Monitor, VideoMode, GammaRamp
├── cursor/                    Cursor, ECursorMode, ECursorShape
├── eventing/
│   ├── event.hpp              IEvent, EEventType
│   ├── event_dispatcher.hpp   Dispatcher, ListenerID
│   ├── window_events.hpp      Resize, move, focus, minimize, close, framebuffer
│   └── input_events.hpp       Keys, mouse buttons, cursor move, scroll
├── inputs/                    InputManager, EKey, EKeyState, EMouseButton, EMouseButtonState
└── utils/                     types.hpp, comparators.hpp, non_copyable.hpp
src/                           One .cpp per non-template header, same tree
tests/                         GoogleTest suite, same tree, plus support/
```

Every public header lives under `include/window/` and is included as
`"window/<path>.hpp"`. A source file has the same path under `src/`, and its
tests the same path under `tests/` with a `_tests.cpp` suffix.

## Object model and ownership

```mermaid
classDiagram
    class NonCopyable {
        <<no copy, no move>>
    }
    class Dispatcher {
        +AddListener(callback) ListenerID
        +RemoveListener(id) bool
        #Invoke(IEvent&)
    }
    class GLFW {
        -GLFWwindow* m_window
        +PollEvents()
        +SwapBuffers()
        +GetWindow() GLFWwindow*
    }
    class IEvent {
        <<abstract>>
        +GetEventType()* EEventType
        +ToString()* string
    }
    class InputManager {
        +IsKeyPressed(EKey) bool
        +IsMouseButtonPressed(EMouseButton) bool
    }
    class Cursor {
        +SetMode(ECursorMode)
        +SetShape(ECursorShape)
        +SetPosition(PositionDouble)
    }
    class Monitor {
        +GetVideoModes() vector~VideoMode~
        +GetContentScale() ScaleFloat
    }

    NonCopyable <|-- GLFW
    Dispatcher <|-- GLFW
    NonCopyable <|-- InputManager
    NonCopyable <|-- Cursor
    NonCopyable <|-- Monitor
    InputManager --> GLFW : borrows
    Cursor --> GLFW : borrows
    GLFW ..> IEvent : creates
```

- **`GLFW` owns the native window** and GLFW's global state: its constructor
  calls `glfwInit()`, its destructor destroys the window and calls
  `glfwTerminate()`.
- **`InputManager` and `Cursor` borrow the window.** They keep a reference to
  the `GLFW` object, which must outlive them. `Cursor` owns the standard
  cursors it creates.
- **Nothing is copyable or movable.** Each class derives from `NonCopyable`;
  GLFW keeps a pointer to the `GLFW` object as the window's user pointer.

## Events

```mermaid
sequenceDiagram
    participant App
    participant W as GLFW
    participant G as GLFW library
    participant L as Listeners

    App->>W: AddListener(callback)
    App->>W: PollEvents()
    W->>G: glfwPollEvents()
    G->>W: key / mouse / window callback
    W->>W: build the typed event
    W->>L: Invoke(event)
```

- `GLFW` registers its callbacks when the window is created. Each one reads
  the `GLFW` object from the window's user pointer and invokes the listeners
  with a typed event.
- `Dispatcher::Invoke` copies the callbacks under its mutex and calls them
  without it, so a listener may add or remove listeners.
- Listeners tell events apart with `GetEventType()` and cast to the concrete
  type.
- GLFW errors become `std::runtime_error`, thrown from the error callback.

## Graphics API

`WINDOW_USE_VULKAN` decides at build time:

| | OpenGL (`OFF`) | Vulkan (`ON`) |
| --- | --- | --- |
| Context | Core profile, the newest from 4.6 down to 3.2 | None (`GLFW_NO_API`) |
| Public definition | `WINDOW_USE_OPENGL` | `WINDOW_USE_VULKAN` |
| Extra link | none | `Vulkan::Vulkan` |
| Presenting | `SwapBuffers()` | The application's swap chain |

While trying OpenGL versions, the throwing error callback is off, so a
version the driver lacks is not an error.

## Build structure

```mermaid
flowchart LR
    Zip["thirdparty/glfw-*.zip"] -->|build_dependencies.py| Staged["thirdparty/include, libs, bins"]
    Staged --> Glfw["glfw: parent target, bundled build, or find_package"]
    Glfw --> LibWindow["libWindow (SHARED)"]
    Src["src/*.cpp"] --> LibWindow
    LibWindow --> Tests["window_tests"]
    GTest["GoogleTest (FetchContent)"] --> Tests
```

- **One GLFW per process.** `cmake/WindowThirdParty.cmake` uses a parent's
  `glfw` target if there is one, else imports the bundled build as a global
  `glfw` target, else finds an installed GLFW. Window links it publicly, and
  projects added later can link the same target.
- **Runtime files next to the binaries.** With the bundled GLFW, its runtime
  libraries are copied next to `libWindow` after each build.
- **Strictness applies to Window's code only.** `WINDOW_STRICT` (on when
  Window is the top-level project) turns warnings into errors and runs
  clang-tidy in Debug builds on the `Window` and `window_tests` targets. GLFW's
  headers are included as system headers.
- **Subproject friendly.** As a subdirectory of another project, Window skips
  the tool checks, the output directory setup and its tests, and uses the
  parent project's settings.

## Testing strategy

| Level | What | Needs |
| --- | --- | --- |
| Unit | Geometry types, comparators, enums, events and the dispatcher. | Nothing |
| Integration | `GLFW`, `Monitor`, `InputManager` and `Cursor` with a real window. | Display, OpenGL or Vulkan driver |

CI runs the suite under Xvfb with Mesa's software drivers. The ASan preset
loads LeakSanitizer suppressions for graphics drivers and GLFW from
`tests/sanitizers/lsan.supp`.

## Known constraints

- **One window at a time.** Each `GLFW` object initializes and terminates the
  GLFW library.
- **Main thread only.** GLFW requires window creation and event polling on
  the main thread.
- **Resize events depend on the window manager.** Some deliver them only
  after a later `PollEvents()`.
