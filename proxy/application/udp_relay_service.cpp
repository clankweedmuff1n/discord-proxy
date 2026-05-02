#include "application/udp_relay_service.h"

#include "infrastructure/protocols/udp/udp_bypass.h"

#include <windows.h>

namespace dp::application
{
    namespace
    {
        constexpr int kDiscordVoiceProbeLen = 74;
        uint64_t NowMs() { return GetTickCount64(); }
    }

    UdpRelayService::UdpRelayService(IConfigProvider& cfg, ILogger& log, ProxyService& proxy) noexcept
        : cfg_(cfg), log_(log), proxy_(proxy)
    {
    }

    bool UdpRelayService::OnFirstUdpSend(const domain::SocketHandle sock,
                                         const sockaddr* to, const int toLen, const int probeLen) const
    {
        if (probeLen != kDiscordVoiceProbeLen) return false;

        const bool sent = infrastructure::udp_bypass::SendFakePayload(sock, to, toLen, cfg_.Udp(), log_);
        if (sent) proxy_.Sockets().TouchFakeSent(sock, NowMs());
        return sent;
    }

    void UdpRelayService::MaybeResend(const domain::SocketHandle sock,
                                      const sockaddr* to, const int toLen) const
    {
        if (!proxy_.Sockets().ShouldResendFake(sock, NowMs(), cfg_.Udp().resendIntervalMs)) return;
        infrastructure::udp_bypass::SendFakePayload(sock, to, toLen, cfg_.Udp(), log_);
    }
} // namespace dp::application
