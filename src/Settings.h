#pragma once

#include <SimpleIni.h>

// Reads the plugin settings file, sitting next to the DLL in SKSE/Plugins.
// Derive from this in a project, declare the settings as members and read them
// in Load().
class Settings
{
public:
    // Path of the settings file, derived from the plugin name.
    static std::filesystem::path GetPath();

protected:
    // Opens the file and hands the parsed contents to ReadValues. Returns false
    // when the file is missing or malformed, in which case the defaults set by
    // the derived class are kept.
    bool LoadFile();

    virtual void ReadValues(const CSimpleIniA& ini) = 0;
};