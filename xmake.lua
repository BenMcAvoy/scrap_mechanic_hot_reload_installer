set_project("scrap_mechanic_hot_reload_installer")
set_version("0.1.4")
set_languages("c++20")
set_toolchains("clang-cl")

add_requires("minhook", "zydis 4.1.1")

local sdk_root = "deps/scrap_mechanic_sdk"
local hot_reload_root = "deps/lua_hot_reload"
local rivet_root = "deps/rivet"
local output_root = "build/windows/x64/release"
local function rc_path(file)
    return path.absolute(path.join(os.projectdir(), output_root, file)):gsub("\\", "/")
end

target("memorylib")
    set_kind("static")
    add_files(sdk_root .. "/memorylib/src/memorylib.cpp")
    add_packages("minhook", "zydis")
    add_includedirs(sdk_root .. "/memorylib/include", {public = true})
    add_defines("WIN32_LEAN_AND_MEAN", "NOMINMAX", "UNICODE", "_UNICODE")
    add_cxxflags("/EHsc", "/W4", "/permissive-")
    add_syslinks("kernel32")

target("scrap_mechanic_sdk")
    set_kind("shared")
    set_targetdir(output_root)
    add_files(sdk_root .. "/src/sdk.cpp", sdk_root .. "/src/lua_inspector.cpp", sdk_root .. "/src/events.cpp", sdk_root .. "/src/lua_hooks.cpp", sdk_root .. "/src/lua_reload_coordinator.cpp", sdk_root .. "/src/lua_diagnostics.cpp", sdk_root .. "/src/runtime.cpp")
    add_deps("memorylib")
    add_includedirs(sdk_root .. "/include")
    add_defines("WIN32_LEAN_AND_MEAN", "NOMINMAX", "UNICODE", "_UNICODE", "SCRAP_MECHANIC_SDK_BUILD")
    add_cxxflags("/EHsc", "/W4", "/permissive-")
    add_syslinks("kernel32")

target("lua_hot_reload")
    set_kind("shared")
    set_targetdir(output_root)
    add_files(hot_reload_root .. "/src/main.cpp", hot_reload_root .. "/src/shell_notifications.cpp", hot_reload_root .. "/src/notification_text.cpp", hot_reload_root .. "/src/source_service.cpp", hot_reload_root .. "/src/source_paths.cpp")
    add_deps("scrap_mechanic_sdk")
    add_linkdirs(output_root)
    add_links("scrap_mechanic_sdk")
    add_includedirs(sdk_root .. "/include", rivet_root .. "/src/Lib/include")
    add_defines("WIN32_LEAN_AND_MEAN", "NOMINMAX", "UNICODE", "_UNICODE")
    add_cxxflags("/EHsc", "/W4", "/permissive-")
    add_ldflags("/SUBSYSTEM:WINDOWS")
    add_syslinks("kernel32", "user32", "shell32", "ole32", "propsys", "windowsapp")

target("version_proxy")
    set_kind("shared")
    set_targetdir(output_root)
    add_files("src/version_proxy.cpp", "src/version_proxy.asm")
    add_defines("WIN32_LEAN_AND_MEAN", "NOMINMAX", "UNICODE", "_UNICODE")
    add_cxxflags("/EHsc", "/W4", "/permissive-")
    add_shflags("/SUBSYSTEM:WINDOWS", "/DEF:src/version_proxy.def")
    add_syslinks("kernel32")
    set_basename("version")

target("installer")
    set_kind("binary")
    set_targetdir(output_root)
    add_files("src/installer.cpp", "resources/installer.rc")
    add_defines("PAYLOAD_VERSION_DLL=\"" .. rc_path("version.dll") .. "\"", "PAYLOAD_SDK_DLL=\"" .. rc_path("scrap_mechanic_sdk.dll") .. "\"", "PAYLOAD_HOT_RELOAD_DLL=\"" .. rc_path("lua_hot_reload.dll") .. "\"")
    -- The resource compiler must see the finished DLLs before compiling the
    -- RCDATA payload. Build the three payload targets first, then installer.
    add_defines("UNICODE", "_UNICODE", "WIN32_LEAN_AND_MEAN", "NOMINMAX", "_SILENCE_CXX20_U8PATH_DEPRECATION_WARNING")
    add_cxxflags("/EHsc", "/W4", "/permissive-")
    add_ldflags("/SUBSYSTEM:WINDOWS")
    add_syslinks("advapi32", "comctl32", "ole32", "shell32", "user32", "version")
    set_basename("Scrap Mechanic Hot Reload Installer")
