#pragma once

#include <windows.h>

#include "domain/proxy/proxy_endpoint.h"

// Reports the configured proxy as the current user's Windows system proxy,
// without touching the real registry. The registry accepts only HTTP proxies,
// so a SOCKS5 proxy is shown as HTTP too and its CONNECT request is converted
// on the first TCP send.
namespace dp::platform::hooks::internet_settings
{
    // true for ProxyEnable / ProxyServer of HKCU\...\Internet Settings
    bool IsProxyValue(HKEY key, LPCWSTR subKey, LPCWSTR valueName);

    // answers like RegQueryValueExW; allowedTypes is RRF_RT_* mask, 0 = any
    LSTATUS QueryProxyValue(const domain::ProxyEndpoint& proxy, LPCWSTR valueName, DWORD allowedTypes,
                            LPDWORD type, void* data, LPDWORD size);
} // namespace dp::platform::hooks::internet_settings
