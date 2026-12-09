// Loads build\Potassium.dll and unloads it, in a process of its own.
// Not a code inspection: DllMain runs, the worker thread starts, and the
// module is released without a fault. That is the whole claim docs/verification.md
// makes about the DLL, and this is what makes it reproducible.
//
//   build_check.bat tools\selftest\load_test.cpp   <- compiles, does not link
//   cl /nologo /std:c++17 /EHsc tools\selftest\load_test.cpp
//   load_test.exe build\Potassium.dll
#include <windows.h>
#include <cstdio>

int wmain(int argc, wchar_t** argv) {
    if (argc < 2) { std::printf("usage: load_test <dll>\n"); return 2; }

    HMODULE module = ::LoadLibraryExW(argv[1], nullptr, LOAD_WITH_ALTERED_SEARCH_PATH);
    if (module == nullptr) {
        std::printf("LoadLibraryExW failed: %lu\n", ::GetLastError());
        return 1;
    }

    wchar_t path[MAX_PATH]{};
    ::GetModuleFileNameW(module, path, MAX_PATH);
    std::printf("loaded %ls at %p\n", path, static_cast<void*>(module));

    ::Sleep(1500);  // let the worker thread reach its wait

    if (!::FreeLibrary(module)) {
        std::printf("FreeLibrary failed: %lu\n", ::GetLastError());
        return 1;
    }
    std::printf("unloaded clean\n");
    return 0;
}