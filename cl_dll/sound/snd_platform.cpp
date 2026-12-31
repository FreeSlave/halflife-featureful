#include "snd_backend.h"

#if defined(_WIN32)
#include <windows.h>
#else
#include <dlfcn.h>
#endif

bool SoundApplicationHasFocus()
{
#if defined(_WIN32)
	const HWND window = GetForegroundWindow();
	DWORD process = 0;
	if (window)
		GetWindowThreadProcessId(window, &process);
	return process == GetCurrentProcessId();
#else
	typedef void* (*GetKeyboardFocus)();
	static GetKeyboardFocus getKeyboardFocus = nullptr;
	static bool tried = false;
	if (!tried)
	{
		tried = true;
#if defined(__APPLE__)
		void* library = dlopen("libSDL2-2.0.0.dylib", RTLD_NOW | RTLD_LOCAL);
#else
		void* library = dlopen("libSDL2-2.0.so.0", RTLD_NOW | RTLD_LOCAL);
#endif
		if (library)
			getKeyboardFocus = reinterpret_cast<GetKeyboardFocus>(dlsym(library, "SDL_GetKeyboardFocus"));
	}
	return !getKeyboardFocus || getKeyboardFocus() != nullptr;
#endif
}
