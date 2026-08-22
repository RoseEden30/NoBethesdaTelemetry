#include "Logging.h"
#include "PluginSettings.h"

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
        for (wchar_t wc : wide) {
            if (wc >= L'A' && wc <= L'Z') {
                out.push_back(static_cast<char>(wc - L'A' + L'a'));
            } else if (wc <= 0x7F) {
                out.push_back(static_cast<char>(wc));
            } else {
                out.push_back('?');
            }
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
    bool MatchesDomain(std::wstring_view host, std::string_view domain)
    {
        if (!host.empty() && host.back() == L'.') {
            host.remove_suffix(1);
        }

        if (host.size() < domain.size()) {
            return false;
        }

        const size_t offset = host.size() - domain.size();
        for (size_t i = 0; i < domain.size(); ++i) {
            const wchar_t wc = host[offset + i];
            const char c = (wc >= L'A' && wc <= L'Z')
                ? static_cast<char>(wc - L'A' + L'a')
                : (wc <= 0x7F ? static_cast<char>(wc) : '?');

            if (c != domain[i]) {
                return false;
            }
        }

        if (host.size() == domain.size()) {
            return true;
        }

        return host[offset - 1] == L'.';
    }

    bool IsBlockedHost(std::wstring_view serverName)
    {
        if (MatchesDomain(serverName, "bethesda.net")) {
            return true;
        }
        for (const auto& domain : PluginSettings::GetSingleton().ExtraDomains()) {
            if (MatchesDomain(serverName, domain)) {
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

        LONG status = DetourTransactionBegin();
        if (status != NO_ERROR) {
            logger::error("Couldn't begin Detours transaction: {}", status);
            Original_WinHttpConnect = nullptr;
            return;
        }

        status = DetourUpdateThread(GetCurrentThread());
        if (status != NO_ERROR) {
            DetourTransactionAbort();
            logger::error("Couldn't update Detours thread: {}", status);
            Original_WinHttpConnect = nullptr;
            return;
        }

        status = DetourAttach(
            reinterpret_cast<PVOID*>(&Original_WinHttpConnect),
            reinterpret_cast<PVOID>(Hook_WinHttpConnect));

        if (status != NO_ERROR) {
            DetourTransactionAbort();
            logger::error("Couldn't attach WinHttpConnect hook: {}", status);
            Original_WinHttpConnect = nullptr;
            return;
        }

        status = DetourTransactionCommit();

        if (status == NO_ERROR) {
            logger::info("Hook installed, now blocking bethesda.net");
        } else {
            Original_WinHttpConnect = nullptr;
            logger::error("Couldn't install the network hook: {}", status);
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