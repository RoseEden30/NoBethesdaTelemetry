# NoBethesdaTelemetry

SKSE plugin that blocks Skyrim's connections to bethesda.net - Creation
Club catalog, main menu news, sign-in prompts. Nothing else touched.

## How it works

Hooks `WinHttpConnect`, fails any connection to bethesda.net or a
subdomain of it, as if DNS didn't resolve.

## Settings

`Data/SKSE/Plugins/NoBethesdaTelemetry.ini`, written on first launch if
missing:

```ini
[General]
bBlockTelemetry = true
sExtraBlockedDomains = 
```

- `bBlockTelemetry` - `false` disables blocking.
- `sExtraBlockedDomains` - comma-separated extra domains, subdomains included.

## What breaks

Creation Club catalog and main menu news stop loading. Installed content
keeps working.

## Requirements

- SKSE64
- [Address Library for SKSE Plugins](https://www.nexusmods.com/skyrimspecialedition/mods/32444)
  (SE/AE), or the VR release for VR

## Building

Needs Visual Studio 2022, CMake 3.21+ and vcpkg (`VCPKG_ROOT` set).

CommonLibSSE-NG is a git submodule under `extern/`. Clone with
`--recursive`, or run `git submodule update --init` after a plain clone.

From an **x64 Native Tools Command Prompt for VS 2022**:

    cmake --preset release
    cmake --build build/release

Set `SKYRIM_FOLDER` or `SKYRIM_MODS_FOLDER` to have the DLL copied there
after each build.

## Layout

    src/plugin.cpp          entry point, the WinHTTP hook
    src/Logging.*           log file setup
    src/Settings.*          generic INI-reading base class
    src/PluginSettings.*    this plugin's settings
    package/                default ini shipped with the mod

## License

[GPL-3.0-or-later](LICENSE) WITH [Modding Exception AND GPL-3.0 Linking Exception (with Corresponding Source)](EXCEPTIONS.md).