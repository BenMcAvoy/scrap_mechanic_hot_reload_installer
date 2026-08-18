#include <windows.h>

#include <array>
#include <cstdarg>
#include <cstdio>
#include <string>

extern "C" {
FARPROC PGetFileVersionInfoW{};
FARPROC PGetFileVersionInfoA{};
FARPROC PGetFileVersionInfoSizeW{};
FARPROC PVerQueryValueA{};
FARPROC PVerQueryValueW{};
FARPROC PGetFileVersionInfoByHandle{};
FARPROC PGetFileVersionInfoExA{};
FARPROC PGetFileVersionInfoExW{};
FARPROC PGetFileVersionInfoSizeA{};
FARPROC PGetFileVersionInfoSizeExA{};
FARPROC PGetFileVersionInfoSizeExW{};
FARPROC PVerFindFileA{};
FARPROC PVerFindFileW{};
FARPROC PVerInstallFileA{};
FARPROC PVerInstallFileW{};
}

namespace {
HMODULE g_module{};
FILE *g_log{};

std::wstring module_directory() {
    std::array<wchar_t, 32768> buffer{};
    const DWORD length = GetModuleFileNameW(g_module, buffer.data(), static_cast<DWORD>(buffer.size()));
    if (!length || length >= buffer.size())
        return {};
    std::wstring result(buffer.data(), length);
    const auto slash = result.find_last_of(L"\\/");
    if (slash == std::wstring::npos)
        return {};
    result.resize(slash);
    return result;
}

void log_line(const char *format, ...) {
    if (!g_log)
        return;
    va_list args;
    va_start(args, format);
    vfprintf(g_log, format, args);
    va_end(args);
    fputc('\n', g_log);
    fflush(g_log);
}

bool load_real_version() {
    std::array<wchar_t, 32768> buffer{};
    const UINT length = GetSystemDirectoryW(buffer.data(), static_cast<UINT>(buffer.size()));
    if (!length || length >= buffer.size())
        return false;
    std::wstring path(buffer.data(), length);
    path += L"\\version.dll";
    const HMODULE real = LoadLibraryW(path.c_str());
    if (!real)
        return false;

#define LOAD_VERSION_EXPORT(name) P##name = GetProcAddress(real, #name)
    LOAD_VERSION_EXPORT(GetFileVersionInfoW);
    LOAD_VERSION_EXPORT(GetFileVersionInfoA);
    LOAD_VERSION_EXPORT(GetFileVersionInfoSizeW);
    LOAD_VERSION_EXPORT(VerQueryValueA);
    LOAD_VERSION_EXPORT(VerQueryValueW);
    LOAD_VERSION_EXPORT(GetFileVersionInfoByHandle);
    LOAD_VERSION_EXPORT(GetFileVersionInfoExA);
    LOAD_VERSION_EXPORT(GetFileVersionInfoExW);
    LOAD_VERSION_EXPORT(GetFileVersionInfoSizeA);
    LOAD_VERSION_EXPORT(GetFileVersionInfoSizeExA);
    LOAD_VERSION_EXPORT(GetFileVersionInfoSizeExW);
    LOAD_VERSION_EXPORT(VerFindFileA);
    LOAD_VERSION_EXPORT(VerFindFileW);
    LOAD_VERSION_EXPORT(VerInstallFileA);
    LOAD_VERSION_EXPORT(VerInstallFileW);
#undef LOAD_VERSION_EXPORT

    return PGetFileVersionInfoW && PGetFileVersionInfoA && PGetFileVersionInfoSizeW && PVerQueryValueA &&
           PVerQueryValueW && PGetFileVersionInfoByHandle && PGetFileVersionInfoExA && PGetFileVersionInfoExW &&
           PGetFileVersionInfoSizeA && PGetFileVersionInfoSizeExA && PGetFileVersionInfoSizeExW && PVerFindFileA &&
           PVerFindFileW && PVerInstallFileA && PVerInstallFileW;
}

DWORD WINAPI load_mods(void *) {
    const auto directory = module_directory();
    if (directory.empty()) {
        log_line("could not determine game directory");
        return 0;
    }

    const auto load = [&](const wchar_t *name) {
        const std::wstring path = directory + L"\\" + name;
        const HMODULE module = LoadLibraryW(path.c_str());
        if (!module)
            log_line("failed to load %ls: %lu", name, GetLastError());
        else
            log_line("loaded %ls", name);
    };

    load(L"scrap_mechanic_sdk.dll");
    load(L"lua_hot_reload.dll");
    if (g_log) {
        fclose(g_log);
        g_log = nullptr;
    }
    return 0;
}
}

BOOL WINAPI DllMain(HINSTANCE instance, DWORD reason, LPVOID) {
    if (reason != DLL_PROCESS_ATTACH)
        return TRUE;

    g_module = instance;
    DisableThreadLibraryCalls(instance);
    const auto directory = module_directory();
    if (!directory.empty()) {
        const auto log_path = directory + L"\\ScrapMechanicHotReload.log";
        _wfopen_s(&g_log, log_path.c_str(), L"a");
    }

    if (!load_real_version()) {
        log_line("failed to load the system version.dll: %lu", GetLastError());
        return FALSE;
    }

    const HANDLE thread = CreateThread(nullptr, 0, load_mods, nullptr, 0, nullptr);
    if (!thread) {
        log_line("failed to start mod loader thread: %lu", GetLastError());
        return FALSE;
    }
    CloseHandle(thread);
    return TRUE;
}
