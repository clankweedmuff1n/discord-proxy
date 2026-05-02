#pragma once

#include "application/interfaces/i_config_provider.h"
#include "application/interfaces/i_logger.h"
#include "domain/socket/socket_state.h"

namespace dp::application
{
    class ProxyService
    {
    public:
        ProxyService(IConfigProvider& cfg, ILogger& log) noexcept;

        void RegisterSocket(domain::SocketHandle sock, domain::TransportProtocol t);
        void UnregisterSocket(domain::SocketHandle sock);

        // used when wrote SOCKS5 handshake
        bool OnFirstTcpSend(domain::SocketHandle sock, char* buf, int len);

        // returns true and overwrites buf with HTTP/1.1 200 if SOCKS5 reply
        bool MaskIncomingTcp(domain::SocketHandle sock,
                             char* buf, int recvedLen, int bufCapacity, int& outLen);

        domain::SocketStateMap& Sockets() noexcept { return sockets_; }

    private:
        IConfigProvider& cfg_;
        ILogger& log_;
        domain::SocketStateMap sockets_;
    };
} // namespace dp::application
