#include <windows.h>
#include <tlhelp32.h>
#include <shobjidl.h>
#include <shellapi.h>

#include <array>
#include <chrono>
#include <cwchar>
#include <filesystem>
#include <fstream>
#include <regex>
#include <sstream>
#include <string>
#include <vector>

namespace fs = std::filesystem;

namespace {
constexpr int IDR_VERSION_DLL = 101;
constexpr int IDR_SDK_DLL = 102;
constexpr int IDR_HOT_RELOAD_DLL = 103;

struct Payload {
    int resource;
    const wchar_t *name;
};

std::vector<fs::path> steam_roots() {
    std::vector<fs::path> result;
    for (const auto hive : {HKEY_CURRENT_USER, HKEY_LOCAL_MACHINE}) {
        for (const wchar_t *key : {L"Software\\Valve\\Steam", L"Software\\WOW6432Node\\Valve\\Steam"}) {
            HKEY handle{};
            if (RegOpenKeyExW(hive, key, 0, KEY_READ, &handle) != ERROR_SUCCESS)
                continue;
            std::array<wchar_t, 32768> buffer{};
            DWORD bytes = static_cast<DWORD>(buffer.size() * sizeof(wchar_t));
            DWORD type{};
            if (RegQueryValueExW(handle, L"InstallPath", nullptr, &type, reinterpret_cast<BYTE *>(buffer.data()), &bytes) == ERROR_SUCCESS && type == REG_SZ)
                result.emplace_back(buffer.data());
            RegCloseKey(handle);
        }
    }
    return result;
}

void add_vdf_libraries(const fs::path &steam, std::vector<fs::path> &result) {
    const fs::path file = steam / L"steamapps" / L"libraryfolders.vdf";
    std::ifstream input(file);
    if (!input)
        return;
    const std::regex path_pattern("\\\"path\\\"\\s+\\\"([^\\\"]+)\\\"");
    std::string line;
    while (std::getline(input, line)) {
        std::smatch match;
        if (std::regex_search(line, match, path_pattern)) {
            std::string value = match[1].str();
            for (char &c : value) if (c == '\\') c = '/';
            result.emplace_back(fs::u8path(value));
        }
    }
}

bool valid_game_directory(const fs::path &directory) {
    return fs::is_regular_file(directory / L"ScrapMechanic.exe") ||
           fs::is_regular_file(directory / L"Release" / L"ScrapMechanic.exe");
}

fs::path executable_directory(fs::path directory) {
    if (fs::is_regular_file(directory / L"Release" / L"ScrapMechanic.exe"))
        return directory / L"Release";
    if (fs::is_regular_file(directory / L"ScrapMechanic.exe"))
        return directory;
    return {};
}

std::vector<fs::path> find_game_directories() {
    std::vector<fs::path> libraries;
    for (const auto &steam : steam_roots()) {
        libraries.push_back(steam);
        add_vdf_libraries(steam, libraries);
    }
    std::vector<fs::path> games;
    for (const auto &library : libraries) {
        const fs::path candidate = library / L"steamapps" / L"common" / L"Scrap Mechanic";
        if (valid_game_directory(candidate))
            games.push_back(candidate);
    }
    return games;
}

fs::path choose_directory() {
    IFileDialog *dialog{};
    if (FAILED(CoCreateInstance(CLSID_FileOpenDialog, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&dialog))))
        return {};
    DWORD options{};
    dialog->GetOptions(&options);
    dialog->SetOptions(options | FOS_PICKFOLDERS | FOS_FORCEFILESYSTEM);
    dialog->SetTitle(L"Select the Scrap Mechanic game directory");
    fs::path result;
    if (SUCCEEDED(dialog->Show(nullptr))) {
        IShellItem *item{};
        if (SUCCEEDED(dialog->GetResult(&item))) {
            PWSTR path{};
            if (SUCCEEDED(item->GetDisplayName(SIGDN_FILESYSPATH, &path))) {
                result = path;
                CoTaskMemFree(path);
            }
            item->Release();
        }
    }
    dialog->Release();
    return valid_game_directory(result) ? result : fs::path{};
}

bool extract_payload(int resource, const fs::path &path) {
    HRSRC source = FindResourceW(nullptr, MAKEINTRESOURCEW(resource), RT_RCDATA);
    HGLOBAL loaded = source ? LoadResource(nullptr, source) : nullptr;
    void *data = loaded ? LockResource(loaded) : nullptr;
    const DWORD size = source ? SizeofResource(nullptr, source) : 0;
    if (!data || !size)
        return false;
    std::ofstream output(path, std::ios::binary | std::ios::trunc);
    if (!output)
        return false;
    output.write(static_cast<const char *>(data), size);
    return output.good();
}

std::wstring timestamp() {
    const auto now = std::chrono::system_clock::now().time_since_epoch();
    return std::to_wstring(std::chrono::duration_cast<std::chrono::seconds>(now).count());
}

bool game_process_running(const fs::path &game) {
    const fs::path expected = fs::weakly_canonical(game / L"ScrapMechanic.exe");
    const HANDLE snapshot = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
    if (snapshot == INVALID_HANDLE_VALUE)
        return false;

    PROCESSENTRY32W entry{};
    entry.dwSize = sizeof(entry);
    bool found = false;
    if (Process32FirstW(snapshot, &entry)) {
        do {
            if (_wcsicmp(entry.szExeFile, L"ScrapMechanic.exe") != 0)
                continue;
            const HANDLE process = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, entry.th32ProcessID);
            if (!process)
                continue;
            std::array<wchar_t, 32768> buffer{};
            DWORD length = static_cast<DWORD>(buffer.size());
            if (QueryFullProcessImageNameW(process, 0, buffer.data(), &length)) {
                const fs::path actual = fs::weakly_canonical(fs::path(std::wstring(buffer.data(), length)));
                found = _wcsicmp(actual.c_str(), expected.c_str()) == 0;
            }
            CloseHandle(process);
            if (found)
                break;
        } while (Process32NextW(snapshot, &entry));
    }
    CloseHandle(snapshot);
    return found;
}

bool install(fs::path game) {
    game = executable_directory(game);
    if (game.empty()) {
        MessageBoxW(nullptr, L"That folder does not contain ScrapMechanic.exe.", L"Scrap Mechanic Hot Reload", MB_ICONERROR);
        return false;
    }
    if (game_process_running(game)) {
        MessageBoxW(nullptr, L"Close Scrap Mechanic before installing the hot-reload proxy.", L"Scrap Mechanic Hot Reload", MB_ICONWARNING);
        return false;
    }

    const fs::path existing_proxy = game / L"version.dll";
    if (fs::exists(existing_proxy)) {
        const int answer = MessageBoxW(nullptr,
            L"This game directory already contains version.dll, possibly Rivet's proxy.\n\nIt will be backed up and replaced. Rivet may stop loading until its proxy is restored. Continue?",
            L"Existing version.dll detected", MB_ICONWARNING | MB_YESNO | MB_DEFBUTTON2);
        if (answer != IDYES)
            return false;
    }

    const std::wstring stamp = timestamp();
    const fs::path temp = game / (L".scrap_hot_reload_install_" + std::to_wstring(GetCurrentProcessId()));
    std::error_code error;
    fs::remove_all(temp, error);
    fs::create_directories(temp, error);
    if (error) return false;

    const std::array<Payload, 3> payloads{{
        {IDR_VERSION_DLL, L"version.dll"},
        {IDR_SDK_DLL, L"scrap_mechanic_sdk.dll"},
        {IDR_HOT_RELOAD_DLL, L"lua_hot_reload.dll"},
    }};
    for (const auto &payload : payloads) {
        if (!extract_payload(payload.resource, temp / payload.name)) {
            fs::remove_all(temp, error);
            MessageBoxW(nullptr, L"The installer payload is incomplete or corrupt.", L"Scrap Mechanic Hot Reload", MB_ICONERROR);
            return false;
        }
    }

    std::vector<fs::path> backups;
    for (const auto &payload : payloads) {
        const fs::path destination = game / payload.name;
        if (fs::exists(destination)) {
            const fs::path backup = game / (std::wstring(payload.name) + L".scrap_hot_reload_backup." + stamp);
            if (!MoveFileExW(destination.c_str(), backup.c_str(), MOVEFILE_WRITE_THROUGH)) {
                fs::remove_all(temp, error);
                MessageBoxW(nullptr, L"Could not back up an existing file. No files were changed.", L"Scrap Mechanic Hot Reload", MB_ICONERROR);
                return false;
            }
            backups.push_back(backup);
        }
    }

    for (const auto &payload : payloads) {
        const fs::path destination = game / payload.name;
        if (!MoveFileExW((temp / payload.name).c_str(), destination.c_str(), MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH)) {
            fs::remove_all(temp, error);
            MessageBoxW(nullptr, L"Could not write the installed files. Existing backups were preserved.", L"Scrap Mechanic Hot Reload", MB_ICONERROR);
            return false;
        }
    }
    fs::remove_all(temp, error);

    std::wofstream manifest(game / L"scrap_hot_reload_install.json", std::ios::trunc);
    manifest << L"{\n  \"version\": \"0.1.4\",\n  \"installed_at\": \"" << stamp << L"\",\n  \"files\": [\"version.dll\", \"scrap_mechanic_sdk.dll\", \"lua_hot_reload.dll\"]\n}\n";
    MessageBoxW(nullptr, L"Scrap Mechanic Hot Reload was installed successfully. Launch the game normally.", L"Scrap Mechanic Hot Reload", MB_ICONINFORMATION);
    return true;
}
}

int WINAPI wWinMain(HINSTANCE, HINSTANCE, PWSTR command_line, int) {
    HRESULT com = CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);
    if (FAILED(com)) return 1;

    fs::path game;
    if (command_line && *command_line) {
        std::wstring command(command_line);
        if (command.rfind(L"--install ", 0) == 0) {
            std::wstring selected = command.substr(10);
            if (selected.size() >= 2 && selected.front() == L'"' && selected.back() == L'"')
                selected = selected.substr(1, selected.size() - 2);
            game = selected;
        }
    }
    if (game.empty()) {
        const auto candidates = find_game_directories();
        if (candidates.size() == 1)
            game = candidates.front();
        else if (!candidates.empty()) {
            game = candidates.front();
            MessageBoxW(nullptr, (L"Steam found multiple Scrap Mechanic installations. The first one will be used:\n\n" + game.wstring()).c_str(), L"Scrap Mechanic Hot Reload", MB_ICONINFORMATION);
        } else {
            game = choose_directory();
        }
    }
    const bool result = !game.empty() && install(game);
    CoUninitialize();
    return result ? 0 : 1;
}
