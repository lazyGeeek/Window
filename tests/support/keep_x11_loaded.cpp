// SDL loads libX11 itself and unloads it in SDL_Quit. libX11 keeps a few
// allocations (input method, resource database) for the life of the process;
// once it is unloaded nothing points to them any more and LeakSanitizer
// reports them as leaks. In the OpenGL build libGL keeps libX11 loaded; here
// the tests do the same for every build.
#if defined(__linux__)
#include <dlfcn.h>

namespace
{
    [[maybe_unused]] const bool KeepX11Loaded =
        dlopen("libX11.so.6", RTLD_NOW | RTLD_NODELETE) != nullptr;
} // namespace
#endif
