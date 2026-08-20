#include "Logging.h"
#include "PluginSettings.h"

#include <cctype>

#pragma comment(lib, "winhttp.lib")

namespace
{
    typedef HINTERNET(WINAPI* WinHttpConnect_t)(HINTERNET hSession, LPCWSTR pswzServerName, INTERNET_PORT nServerPort, DWORD dwReserved);
    WinHttpConnect_t Original_WinHttpConnect = nullptr;

    // non-ASCII chars become '?', so a weird hostname just won't match anything
    std::string ToAsciiLower(std::wstring_view wide)
    {
        std::string out;
        out.reserve(wide.size());
        for (wchar_t c : wide) {
            out.push_back(c <= 0x7F ? static_cast<char>(std::tolower(static_cast<int>(c))) : '?');
        }
        // "bethesda.net." (trailing dot) is a valid hostname too, strip it so it
        // doesn't slip past the comparison below
        if (out.ends_with('.')) {
            out.pop_back();
        }
        return out;
    }

    // host matches domain if it's the domain itself or a subdomain of it
    // (api.bethesda.net matches bethesda.net). domain must already be lowercase.
    bool MatchesDomain(std::string_view host, std::string_view domain)
    {
        if (host == domain) {
            return true;
        }
        return host.size() > domain.size() + 1 && host.ends_with(domain) &&
               host[host.size() - domain.size() - 1] == '.';
    }

    bool IsBlockedHost(std::wstring_view serverName)
    {
        const std::string host = ToAsciiLower(serverName);

        if (MatchesDomain(host, "bethesda.net")) {
            return true;
        }
        for (const auto& domain : PluginSettings::GetSingleton().ExtraDomains()) {
            if (MatchesDomain(host, domain)) {
                return true;
            }
        }
        return false;
    }

    HINTERNET WINAPI Hook_WinHttpConnect(HINTERNET hSession, LPCWSTR pswzServerName, INTERNET_PORT nServerPort, DWORD dwReserved)
    {
        // shouldn't happen (the hook isn't live without this being set), but
        // don't risk a crash if it somehow does
        if (!Original_WinHttpConnect) {
            SetLastError(ERROR_INVALID_FUNCTION);
            return nullptr;
        }

        // don't let an exception unwind into WinHTTP's own call stack, that's
        // undefined behavior, not just an error - fail open instead
        try {
            if (pswzServerName && IsBlockedHost(pswzServerName)) {
                logger::info("Blocked connection to {}", ToAsciiLower(pswzServerName));
                SetLastError(ERROR_WINHTTP_NAME_NOT_RESOLVED);
                return nullptr;
            }
        } catch (...) {
            logger::error("Exception while checking a connection, letting it through");
        }

        // Let other connections pass through normally
        return Original_WinHttpConnect(hSession, pswzServerName, nServerPort, dwReserved);
    }

    void InstallNetworkHook()
    {
        HMODULE winHttpLib = LoadLibraryA("winhttp.dll");
        if (!winHttpLib) {
            logger::error("Couldn't load winhttp.dll, telemetry blocking won't be active");
            return;
        }

        Original_WinHttpConnect = reinterpret_cast<WinHttpConnect_t>(GetProcAddress(winHttpLib, "WinHttpConnect"));
        if (!Original_WinHttpConnect) {
            logger::error("Couldn't find WinHttpConnect in winhttp.dll, telemetry blocking won't be active");
            return;
        }

        DetourTransactionBegin();
        DetourUpdateThread(GetCurrentThread());
        DetourAttach(reinterpret_cast<PVOID*>(&Original_WinHttpConnect), reinterpret_cast<PVOID>(Hook_WinHttpConnect));

        if (DetourTransactionCommit() == NO_ERROR) {
            logger::info("Hook installed, now blocking bethesda.net");
        } else {
            Original_WinHttpConnect = nullptr;
            logger::error("Couldn't install the network hook");
        }
    }
}

SKSEPluginLoad(const SKSE::LoadInterface* skse)
{
    SKSE::Init(skse);
    Logging::Init();

    const auto* plugin = SKSE::PluginDeclaration::GetSingleton();
    logger::info("{} {} loaded", plugin->GetName(), plugin->GetVersion());

    auto& settings = PluginSettings::GetSingleton();
    settings.Load();

    if (settings.BlockTelemetry()) {
        InstallNetworkHook();
    } else {
        logger::info("Telemetry blocking is disabled in the ini, skipping the hook");
    }

    return true;
}