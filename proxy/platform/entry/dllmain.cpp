#include "platform/hooks/hooks.h"

#include <windows.h>

#include <string>

#include "platform/entry/bootstrap.h"
#include "platform/version_proxy/version_proxy.h"
#include "targets/discord/discord.h"

namespace
{
    HMODULE g_self = nullptr;

    std::wstring GetModuleDir(const HMODULE mod)
    {
        wchar_t buf[MAX_PATH];
        const DWORD name = GetModuleFileNameW(mod, buf, MAX_PATH);
        if (name == 0 || name >= MAX_PATH) return L".\\";
        const std::wstring path(buf, name);
        const auto slash = path.find_last_of(L"\\/");
        if (slash == std::wstring::npos) return L".\\";
        return path.substr(0, slash + 1);
    }

    DWORD WINAPI ReplicateThread(LPVOID)
    {
        if (const auto& root = dp::platform::entry::Root(); root.IsDiscordProcess())
        {
            dp::targets::discord::ReplicateToSiblings(root.ModuleDir());
        }
        return 0;
    }
} // namespace

extern "C" BOOL WINAPI DllMain(const HINSTANCE hinst, const DWORD reason, LPVOID)
{
    switch (reason)
    {
    case DLL_PROCESS_ATTACH:
        {
            g_self = hinst;
            DisableThreadLibraryCalls(hinst);
            try
            {
                dp::platform::version_proxy::LoadOriginal();

                if (!dp::platform::entry::Root().Initialize(GetModuleDir(g_self)))
                {
                    return FALSE;
                }
            }
            catch (...)
            {
                return FALSE;
            }
            if (const HANDLE t = CreateThread(nullptr, 0, ReplicateThread, nullptr, 0, nullptr)) CloseHandle(t);
            break;
        }
    case DLL_PROCESS_DETACH:
        {
            dp::platform::entry::Root().Shutdown();
            break;
        }
    default: break;
    }
    return TRUE;
}
