#pragma once

#include "application/interfaces/i_config_provider.h"
#include "application/interfaces/i_logger.h"
#include "application/proxy_service.h"

struct sockaddr;

namespace dp::application
{
    // detects Discord 74 byte voice probe emits fake payload
    class UdpRelayService
    {
    public:
        UdpRelayService(IConfigProvider& cfg, ILogger& log, ProxyService& proxy) noexcept;

        bool OnFirstUdpSend(domain::SocketHandle sock,
                            const sockaddr* to, int toLen, int probeLen) const;

        void MaybeResend(domain::SocketHandle sock, const sockaddr* to, int toLen) const;

    private:
        IConfigProvider& cfg_;
        ILogger& log_;
        ProxyService& proxy_; // for shared SocketStateMap timestamps
    };
} // namespace dp::application
