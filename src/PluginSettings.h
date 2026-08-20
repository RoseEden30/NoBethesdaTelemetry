#pragma once

#include "Settings.h"

// This plugin's settings, read from Data/SKSE/Plugins/NoBethesdaTelemetry.ini.
class PluginSettings : public Settings
{
public:
    static PluginSettings& GetSingleton();

    // reads the ini if it's there, otherwise keeps the defaults below
    void Load();

    bool BlockTelemetry() const { return blockTelemetry; }
    const std::vector<std::string>& ExtraDomains() const { return extraDomains; }

protected:
    void ReadValues(const CSimpleIniA& ini) override;

private:
    bool blockTelemetry = true;
    std::vector<std::string> extraDomains;
};
