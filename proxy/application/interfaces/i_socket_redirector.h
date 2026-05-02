#pragma once

#include "domain/proxy/connection_id.h"

struct sockaddr;

namespace dp::application
{
    class ISocketRedirector
    {
    public:
        virtual ~ISocketRedirector() = default;

        // call on first tcp
        virtual bool OnFirstTcpSend(domain::SocketHandle sock, char* buf, int len) = 0;

        // call on every recv
        // if buf contains SOCKS5 reply masks into "HTTP/1.1 200 Connection Established" and writes new len into outLen
        virtual bool TransformIncomingTcp(domain::SocketHandle sock,
                                          char* buf, int recvedLen, int bufCapacity,
                                          int& outLen) = 0;

        // call of first udp socket send
        virtual bool OnFirstUdpSend(domain::SocketHandle sock,
                                    const sockaddr* to, int toLen, int probeLen) = 0;

        // periodic resend tick
        // may invoke this on every udp send
        virtual void MaybeResendUdpFake(domain::SocketHandle sock,
                                        const sockaddr* to, int toLen) = 0;
    };
} // namespace dp::application
