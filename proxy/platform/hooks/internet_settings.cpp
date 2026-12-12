#include "platform/hooks/internet_settings.h"

#include <cstring>
#include <string>
#include <string_view>

namespace dp::platform::hooks::internet_settings
{
    namespace
    {
        constexpr std::wstring_view kUserPrefix = L"\\REGISTRY\\USER\\";
        constexpr std::wstring_view kSettingsSuffix =
            L"\\Software\\Microsoft\\Windows\\CurrentVersion\\Internet Settings";
        constexpr int kKeyNameInformation = 3;

        using NtQueryKeyFn = LONG (NTAPI*)(HANDLE, int, PVOID, ULONG, PULONG);

        std::wstring KeyPath(const HKEY key)
        {
            // predefined handle, NtQueryKey does not accept it
            if (key == HKEY_CURRENT_USER) return std::wstring(kUserPrefix) + L"CurrentUser";

            static const auto ntQueryKey = reinterpret_cast<NtQueryKeyFn>(
                reinterpret_cast<void*>(GetProcAddress(GetModuleHandleW(L"ntdll.dll"), "NtQueryKey")));
            if (!ntQueryKey) return {};

            struct
            {
                ULONG nameBytes;
                wchar_t name[512];
            } info{};
            ULONG resultLength = 0;
            if (ntQueryKey(key, kKeyNameInformation, &info, sizeof(info), &resultLength) != 0) return {};
            if (info.nameBytes > sizeof(info.name)) return {};
            return std::wstring(info.name, info.nameBytes / sizeof(wchar_t));
        }

        bool IEquals(const std::wstring_view a, const std::wstring_view b)
        {
            return a.size() == b.size() && _wcsnicmp(a.data(), b.data(), a.size()) == 0;
        }
    } // namespace

    bool IsProxyValue(const HKEY key, const LPCWSTR subKey, const LPCWSTR valueName)
    {
        // cheap name check first: these hooks see every registry read in the process
        if (!valueName) return false;
        if (_wcsicmp(valueName, L"ProxyEnable") != 0 && _wcsicmp(valueName, L"ProxyServer") != 0) return false;

        std::wstring path = KeyPath(key);
        if (path.empty()) return false;
        if (subKey && *subKey) path.append(L"\\").append(subKey);
        if (path.back() == L'\\') path.pop_back();

        const std::wstring_view view = path;
        return view.size() > kUserPrefix.size() + kSettingsSuffix.size() &&
            IEquals(view.substr(0, kUserPrefix.size()), kUserPrefix) &&
            IEquals(view.substr(view.size() - kSettingsSuffix.size()), kSettingsSuffix);
    }

    LSTATUS QueryProxyValue(const domain::ProxyEndpoint& proxy, const LPCWSTR valueName, const DWORD allowedTypes,
                            const LPDWORD type, void* data, const LPDWORD size)
    {
        const DWORD enable = 1;
        std::wstring server(proxy.host.begin(), proxy.host.end());
        server.append(L":").append(std::to_wstring(proxy.port));

        const bool isEnable = _wcsicmp(valueName, L"ProxyEnable") == 0;
        const DWORD valueType = isEnable ? REG_DWORD : REG_SZ;
        const void* src = isEnable ? static_cast<const void*>(&enable) : server.c_str();
        const DWORD required = isEnable
                                   ? static_cast<DWORD>(sizeof(enable))
                                   : static_cast<DWORD>((server.size() + 1) * sizeof(wchar_t));

        if (allowedTypes != 0 && (allowedTypes & (isEnable ? RRF_RT_REG_DWORD : RRF_RT_REG_SZ)) == 0)
            return ERROR_UNSUPPORTED_TYPE;

        if (type) *type = valueType;

        if (!data)
        {
            if (size) *size = required;
            return ERROR_SUCCESS;
        }
        if (!size || *size < required)
        {
            if (size) *size = required;
            return ERROR_MORE_DATA;
        }
        std::memcpy(data, src, required);
        *size = required;
        return ERROR_SUCCESS;
    }
} // namespace dp::platform::hooks::internet_settings
