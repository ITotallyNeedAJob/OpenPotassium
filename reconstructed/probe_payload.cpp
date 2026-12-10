// Verification payload for the dispatcher. Writes a marker carrying the pid it
// loaded into, so the probe can tell a real remote load from a thread that ran
// and returned nothing.
//
// The marker path is derived from the payload's own module handle rather than
// from an environment block: a hand-built environment replaces rather than
// extends the parent's, and the CRT refuses to initialise a DLL without
// SYSTEMROOT -- which made an earlier version of this probe look like a
// successful load with no side effect.
#include <Windows.h>
#include <cstdio>

namespace {
HMODULE g_self = nullptr;

DWORD WINAPI WriteMarker(void*) {
    // Under a manual map the module is not in the loader's list, so asking for its
    // file name can fail. Fall back to the working directory rather than giving up
    // silently, which is what made a successful manual map look like a dud.
    char path[MAX_PATH] = {};
    char module[MAX_PATH] = {};
    if (GetModuleFileNameA(g_self, module, MAX_PATH) != 0) {
        lstrcpynA(path, module, MAX_PATH);
        char* slash = path;
        for (char* p = path; *p != 0; ++p) {
            if (*p == '\\') slash = p;
        }
        slash[1] = 0;
    }
    lstrcatA(path, "probe_marker.txt");

    // Win32 file calls, not stdio. The CRT's stdio initialisation runs from the
    // same entry point this file is reached through, and when a manual map calls
    // it directly the stream table is the first thing to come back empty.
    const HANDLE file = CreateFileA(path, GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS,
                                    FILE_ATTRIBUTE_NORMAL, nullptr);
    if (file == INVALID_HANDLE_VALUE) return 2;

    char text[128] = {};
    const int length = wsprintfA(text, "pid=%lu base=%p",
                                 static_cast<unsigned long>(GetCurrentProcessId()),
                                 static_cast<void*>(g_self));
    DWORD written = 0;
    const BOOL ok = length > 0 &&
                    WriteFile(file, text, static_cast<DWORD>(length), &written, nullptr);
    CloseHandle(file);
    return (ok && written == static_cast<DWORD>(length)) ? 0 : 3;
}
}  // namespace

// The entry the manual map calls. A DLL built with /LD reaches the payload through
// _DllMainCRTStartup, which needs a CRT the loader has initialised; a manually
// mapped image never gets that, and the startup path returns before this file's
// DllMain is reached. Exporting the work lets the loader call it directly.
extern "C" __declspec(dllexport) DWORD WINAPI PotassiumInit(HMODULE instance) {
    g_self = instance;

    // Written inline, not from a worker thread: a thread spawned here races the
    // loader that mapped it and the image can be freed before the worker runs.
    return WriteMarker(nullptr);
}

BOOL WINAPI DllMain(HINSTANCE instance, DWORD, LPVOID) {
    g_self = instance;
    return TRUE;
}
