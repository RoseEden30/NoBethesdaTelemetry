#include "PluginSettings.h"

#include <cctype>
#include <fstream>
#include <ranges>

namespace
{
    // Kept in sync with package/NoBethesdaTelemetry.ini by hand - that file is
    // the one that ships with the mod, this is only the fallback for players
    // who wipe or never had it.
    constexpr std::string_view kDefaultIni =
        "[General]\n"
        "; turn off to stop blocking bethesda.net\n"
        "bBlockTelemetry = true\n"
        "\n"
        "; extra domains to block, comma separated (subdomains are covered too)\n"
        "; sExtraBlockedDomains = example.com, telemetry.example.org\n"
        "sExtraBlockedDomains =\n";

    void WriteDefaultIniIfMissing()
    {
        std::error_code ec;
        const auto path = Settings::GetPath();
        if (std::filesystem::exists(path, ec)) {
            return;
        }

        std::filesystem::create_directories(path.parent_path(), ec);

        std::ofstream file(path, std::ios::binary);
        if (!file) {
            logger::warn("Couldn't create a default settings file at {}", path.string());
            return;
        }
        file << kDefaultIni;
        logger::info("No settings file found, wrote defaults to {}", path.string());
    }

    std::string_view Trim(std::string_view s)
    {
        while (!s.empty() && std::isspace(static_cast<unsigned char>(s.front()))) {
            s.remove_prefix(1);
        }
        while (!s.empty() && std::isspace(static_cast<unsigned char>(s.back()))) {
            s.remove_suffix(1);
        }
        return s;
    }

    std::string ToLowerAscii(std::string_view s)
    {
        std::string out(s);
        std::ranges::transform(out, out.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
        return out;
    }
}

PluginSettings& PluginSettings::GetSingleton()
{
    static PluginSettings instance;
    return instance;
}

void PluginSettings::Load()
{
    WriteDefaultIniIfMissing();
    LoadFile();
}

void PluginSettings::ReadValues(const CSimpleIniA& ini)
{
    blockTelemetry = ini.GetBoolValue("General", "bBlockTelemetry", blockTelemetry);

    extraDomains.clear();
    const std::string_view list = ini.GetValue("General", "sExtraBlockedDomains", "");
    std::size_t start = 0;
    while (start <= list.size()) {
        const std::size_t comma = list.find(',', start);
        const std::size_t end = comma == std::string_view::npos ? list.size() : comma;
        const std::string_view token = Trim(list.substr(start, end - start));
        if (!token.empty()) {
            extraDomains.push_back(ToLowerAscii(token));
        }
        if (comma == std::string_view::npos) {
            break;
        }
        start = comma + 1;
    }
}
