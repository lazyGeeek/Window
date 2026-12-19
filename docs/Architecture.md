# Window Architecture

This document describes how the Window library is put together: its layers,
the lifetime of its objects, how events flow, and the build. For building and
using the library, see the [README](../README.md).

## Purpose and scope

Window wraps [SDL3](https://www.libsdl.org/) for C++23 applications and gives
them:

- **Windows**: `SDL3` creates a native window with an OpenGL context, or
  a Vulkan-ready window without one. Exactly one API is built, selected with
  `WINDOW_USE_VULKAN`.
- **Events**: SDL events become typed `IEvent` objects delivered to the
  listeners of the window they belong to.
- **Input and cursor**: `InputManager` polls keys and mouse buttons; `Cursor`
  sets position, mode and shape.
- **Displays**: `Monitor` reads geometry, content scale and video modes.

## Layers

```mermaid
flowchart TB
    App["Application"]

    subgraph WindowLib["Window library"]
        SDLWin["SDL3 (window)"]
        Registry["Window registry (by SDL_WindowID)"]
        subgraph Eventing
            Dispatcher["Dispatcher"]
            Events["IEvent: window and input events"]
        end
        Input["Inputs::InputManager"]
        Mapping["Inputs::Mapping (scancodes, buttons)"]
        Cursor["Cursor::Cursor"]
        Monitor["Monitor"]
        Types["Utils: Size, Position, Offset, Scale, NonCopyable"]
    end

    SdlLib["SDL3 library (SDL3::SDL3 target)"]
    VulkanSDK["Vulkan loader"]

    App -->|"creates, PollEvents()"| SDLWin
    App -->|"AddListener()"| Dispatcher
    App --> Input
    App --> Cursor
    SDLWin -.derives.-> Dispatcher
    SDLWin --> Registry
    SDLWin -->|"Invoke()"| Events
    SDLWin --> Mapping
    SDLWin --> Monitor
    Input --> Mapping
    Input --> SDLWin
    Cursor --> SDLWin
    SDLWin --> SdlLib
    Monitor --> SdlLib
    SDLWin -.Vulkan builds.-> VulkanSDK
```

| Layer | Namespace | Responsibility |
| --- | --- | --- |
| Window | `Window` | The SDL video subsystem, the native window, its context and state. |
| Monitor | `Window` | Display lookup, geometry, content scale, video modes. |
| Eventing | `Window::Eventing` | Event types and the thread-safe `Dispatcher`. |
| Inputs | `Window::Inputs` | `EKey`, `EMouseButton`, their states, `InputManager`, and the private SDL mapping. |
| Cursor | `Window::Cursor` | `ECursorMode`, `ECursorShape` and `Cursor`. |
| Utils | `Window::Utils` | Geometry types, epsilon comparators, `NonCopyable`. |

## Source layout

```
include/window/
├── sdl3.hpp                   SDL3, WindowInit
├── monitor.hpp                Monitor, VideoMode
├── cursor/                    Cursor, ECursorMode, ECursorShape
├── eventing/
│   ├── event.hpp              IEvent, EEventType
│   ├── event_dispatcher.hpp   Dispatcher, ListenerID
│   ├── window_events.hpp      Resize, move, focus, minimize, maximize, restore, close, framebuffer
│   └── input_events.hpp       Keys, mouse buttons, cursor move, scroll
├── inputs/                    InputManager, EKey, EKeyState, EMouseButton, EMouseButtonState
└── utils/                     types.hpp, comparators.hpp, non_copyable.hpp
src/                           One .cpp per non-template header, same tree
└── inputs/key_mapping.hpp     Private: SDL scancodes and buttons <-> EKey, EMouseButton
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
    class SDL3 {
        -SDL_Window* m_window
        -SDL_GLContext m_context
        +PollEvents()
        +SwapBuffers()
        +GetWindow() SDL_Window*
        +GetContext() SDL_GLContext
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

    NonCopyable <|-- SDL3
    Dispatcher <|-- SDL3
    NonCopyable <|-- InputManager
    NonCopyable <|-- Cursor
    NonCopyable <|-- Monitor
    SDL3 *-- Monitor
    InputManager --> SDL3 : borrows
    Cursor --> SDL3 : borrows
    SDL3 ..> IEvent : creates
```

- **`SDL3` owns the native window and its context.** Its constructor
  initializes SDL's video subsystem with `SDL_InitSubSystem`, which SDL
  reference-counts; its destructor destroys the context and the window and
  releases the subsystem. Several windows can exist at once.
- **`InputManager` and `Cursor` borrow the window.** They keep a reference to
  the `SDL3` object, which must outlive them. `Cursor` owns the system cursors
  it creates.
- **Nothing is copyable or movable.** Each class derives from `NonCopyable`;
  the window registry keeps a pointer to every `SDL3` object.

## Events

```mermaid
sequenceDiagram
    participant App
    participant W as SDL3 (any window)
    participant S as SDL library
    participant T as SDL3 (target window)
    participant L as Listeners

    App->>W: AddListener(callback)
    App->>W: PollEvents()
    loop each queued event
        W->>S: SDL_PollEvent()
        W->>W: find the window by its SDL_WindowID
        W->>T: handleEvent(event)
        T->>T: build the typed event
        T->>L: Invoke(event)
    end
```

- SDL has a single event queue per process. Every `SDL3` object registers
  itself under its `SDL_WindowID`; `PollEvents()` on any window drains the
  queue and hands each event to the window it names. `SDL_EVENT_QUIT` goes to
  every window.
- Key and button codes are translated by `Inputs::Mapping`. `EKey` keeps its
  GLFW-compatible values and follows physical keys (SDL scancodes).
- Key repeats are not reported, as in the GLFW branch.
- A close request sets `ShouldClose()` and sends `WindowCloseEvent`; the
  application decides when to destroy the window.
- `Dispatcher::Invoke` copies the callbacks under its mutex and calls them
  without it, so a listener may add or remove listeners.
- Code that needs raw SDL events (an ImGui backend) uses `SDL_AddEventWatch`,
  which sees each event as SDL queues it.
- SDL errors during construction become `std::runtime_error` with
  `SDL_GetError()`'s text.

## Graphics API

`WINDOW_USE_VULKAN` decides at build time:

| | OpenGL (`OFF`) | Vulkan (`ON`) |
| --- | --- | --- |
| Window flag | `SDL_WINDOW_OPENGL` | `SDL_WINDOW_VULKAN` |
| Context | Core profile, the newest from 4.6 down to 3.2 | None |
| Public definition | `WINDOW_USE_OPENGL` | `WINDOW_USE_VULKAN` |
| Extra link | none | `Vulkan::Vulkan` |
| Presenting | `SwapBuffers()` | The application's swap chain |

The pixel format is chosen when the window is created, so multisampling is
requested then; if the driver has no multisampled format, the window is
created without it. Context versions are tried from newest to oldest.

## Build structure

```mermaid
flowchart LR
    Release["SDL3 source release (download, SHA-256)"] -->|build_dependencies.py| Staged["thirdparty/include, libs, bins"]
    Staged --> Sdl["SDL3::SDL3: parent target, bundled build, or find_package"]
    Sdl --> LibWindow["libWindow (SHARED)"]
    Src["src/*.cpp"] --> LibWindow
    LibWindow --> Tests["window_tests"]
    GTest["GoogleTest (FetchContent)"] --> Tests
```

- **One SDL per process.** `cmake/WindowThirdParty.cmake` uses a parent's
  `SDL3::SDL3` target if there is one, else imports the bundled build as a
  global `SDL3::SDL3` target, else finds an installed SDL3. Window links it
  publicly, and projects added later can link the same target.
- **Runtime files next to the binaries.** With the bundled SDL3, its runtime
  libraries are copied next to `libWindow` after each build.
- **Strictness applies to Window's code only.** `WINDOW_STRICT` (on when
  Window is the top-level project) turns warnings into errors and runs
  clang-tidy in Debug builds on the `Window` and `window_tests` targets. SDL's
  headers are included as system headers.
- **Subproject friendly.** As a subdirectory of another project, Window skips
  the tool checks, the output directory setup and its tests, and uses the
  parent project's settings.

## Testing strategy

| Level | What | Needs |
| --- | --- | --- |
| Unit | Geometry types, comparators, enums, events, the dispatcher, the SDL input mapping. | Nothing |
| Integration | `SDL3`, `Monitor`, `InputManager` and `Cursor` with a real window and context; events injected with `SDL_PushEvent`. | A video driver: `offscreen` (EGL) by default, or X11/Wayland |

The integration tests run on SDL's `offscreen` driver by default
(`WINDOW_TEST_VIDEO_DRIVER`), so they need no display. CI runs them on Xvfb
with the X11 driver. The ASan preset loads LeakSanitizer suppressions for
graphics drivers and SDL from `tests/sanitizers/lsan.supp`.

## Known constraints

- **Main thread only.** Create windows and call `PollEvents()` on the main
  thread, as SDL requires.
- **Window-manager timing.** Size, position and fullscreen requests are
  synchronized with `SDL_SyncWindow`, but a window manager may still adjust
  the result.
- **No gamma control.** SDL3 removed gamma ramps.
