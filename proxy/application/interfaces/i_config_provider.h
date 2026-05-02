#pragma once

#include <cstdint>
#include <string>

#include "domain/proxy/proxy_endpoint.h"

namespace dp::application
{
    enum class UdpMode
    {
        Off,
        Legacy,
        Quic,
        File,
        Auto, // file if present else built in QUIC
    };

    struct UdpSettings
    {
        UdpMode mode = UdpMode::Auto;
        std::wstring packetFilePath; // already resolved against module dir
        uint32_t resendIntervalMs = 0;
    };

    class IConfigProvider
    {
    public:
        virtual ~IConfigProvider() = default;

        [[nodiscard]] virtual const domain::ProxyEndpoint& Proxy() const = 0;
        [[nodiscard]] virtual const UdpSettings& Udp() const = 0;
    };
} // namespace dp::application
