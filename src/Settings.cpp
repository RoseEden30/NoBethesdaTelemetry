#include "Settings.h"

std::filesystem::path Settings::GetPath()
{
    const auto* plugin = SKSE::PluginDeclaration::GetSingleton();
    return std::filesystem::path("Data/SKSE/Plugins") /
           std::format("{}.ini", plugin->GetName());
}

bool Settings::LoadFile()
{
    const auto path = GetPath();

    CSimpleIniA ini;
    ini.SetUnicode();

    if (ini.LoadFile(path.string().c_str()) < 0) {
        logger::warn("No settings file at {}, using defaults", path.string());
        return false;
    }

    ReadValues(ini);
    logger::info("Settings loaded from {}", path.string());
    return true;
}