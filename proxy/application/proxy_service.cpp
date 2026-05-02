#include "application/proxy_service.h"

#include "infrastructure/protocols/socks5/http_auth.h"
#include "infrastructure/protocols/socks5/socks5.h"

#include <windows.h>

namespace dp::application
{
    namespace
    {
        uint64_t NowMs() { return ::GetTickCount64(); }
    }

    ProxyService::ProxyService(IConfigProvider& cfg, ILogger& log) noexcept
        : cfg_(cfg), log_(log)
    {
    }

    void ProxyService::RegisterSocket(domain::SocketHandle sock, domain::TransportProtocol t)
    {
        sockets_.Add(sock, t, NowMs());
    }

    void ProxyService::UnregisterSocket(domain::SocketHandle sock)
    {
        sockets_.Remove(sock);
    }

    bool ProxyService::OnFirstTcpSend(domain::SocketHandle sock, char* buf, int len)
    {
        domain::SocketInfo info{};
        if (!sockets_.ClaimFirstSend(sock, info, NowMs())) return false;
        if (!info.id.IsTcp()) return false;

        const auto& proxy = cfg_.Proxy();
        if (infrastructure::socks5::TryConnectViaSocks5(sock, buf, len, proxy, log_))
        {
            sockets_.SetFakeHttpProxyPending(sock);
            return true; // suppress the original send
        }
        infrastructure::http_auth::InjectAuthorization(buf, len, proxy);
        return false;
    }

    bool ProxyService::MaskIncomingTcp(const domain::SocketHandle sock,
                                       char* buf, const int recvedLen, const int bufCapacity, int& outLen)
    {
        if (!sockets_.TakeFakeHttpProxyPending(sock)) return false;
        return infrastructure::socks5::TryReplaceSocks5ReplyWithHttp200(
            buf, recvedLen, bufCapacity, outLen);
    }
} // namespace dp::application
