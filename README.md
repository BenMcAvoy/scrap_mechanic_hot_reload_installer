# Scrap Mechanic Hot Reload Installer

This project builds a standalone x64 installer. The installer embeds the
`version.dll` proxy, Scrap Mechanic SDK, and Lua Hot Reload DLL, then writes
them beside `ScrapMechanic.exe`.

The installer handles both standard layouts where `ScrapMechanic.exe` is in
the game root and installations where it is under the `Release` directory.

Clone the repository with its pinned build dependencies:

```powershell
git clone https://github.com/BenMcAvoy/scrap_mechanic_hot_reload_installer.git
cd scrap_mechanic_hot_reload_installer
git submodule update --init --recursive
```

Build with xmake from this directory:

```powershell
xmake f -y -p windows -a x64 -m release
xmake b -r -y version_proxy
xmake b -r -y scrap_mechanic_sdk
xmake b -r -y lua_hot_reload
xmake b -r -y installer
```

The final artifact is:

```text
build/windows/x64/release/Scrap Mechanic Hot Reload Installer.exe
```

The payload DLLs must be built before the installer target because the Windows
resource compiler embeds their finished binaries. The generated installer does
not require those DLLs to remain beside it.
