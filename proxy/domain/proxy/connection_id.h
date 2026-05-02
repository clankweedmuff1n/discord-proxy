#pragma once

#include <cstdint>

namespace dp::domain
{
    // socket ident, safe cast to WinSock SOCKET
    using SocketHandle = uintptr_t;

    inline constexpr SocketHandle kInvalidSocket = ~uintptr_t{0};

    enum class TransportProtocol
    {
        Unknown,
        Tcp,
        Udp,
    };

    struct ConnectionId
    {
        SocketHandle sock = kInvalidSocket;
        TransportProtocol transport = TransportProtocol::Unknown;

        [[nodiscard]] bool IsTcp() const noexcept { return transport == TransportProtocol::Tcp; }
        [[nodiscard]] bool IsUdp() const noexcept { return transport == TransportProtocol::Udp; }
    };
} // namespace dp::domain
