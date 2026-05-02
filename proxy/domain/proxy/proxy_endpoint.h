#pragma once

#include <cstdint>
#include <string>

namespace dp::domain
{
    enum class ProxyScheme
    {
        None,
        Http, // also covers https://
        Socks5,
    };

    // knows how to format itself in Chromium strings
    struct ProxyEndpoint
    {
        ProxyScheme scheme = ProxyScheme::None;
        std::string user;
        std::string pass;
        std::string host;
        uint16_t port = 0;

        [[nodiscard]] bool IsSet() const noexcept { return scheme != ProxyScheme::None && !host.empty() && port != 0; }
        [[nodiscard]] bool IsHttp() const noexcept { return scheme == ProxyScheme::Http; }
        [[nodiscard]] bool IsSocks5() const noexcept { return scheme == ProxyScheme::Socks5; }
        [[nodiscard]] bool HasAuth() const noexcept { return !user.empty(); }

        // --proxy-server
        [[nodiscard]] std::wstring ToChromeProxy() const;
        // http_proxy / https_proxy env
        [[nodiscard]] std::wstring ToHttpEnv() const;
    };
} // namespace dp::domain
