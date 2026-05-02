#include "domain/socket/socket_state.h"

namespace dp::domain
{
    namespace
    {
        constexpr uint64_t kGcEveryMs = 30'000;
        constexpr uint64_t kEntryMaxAge = 5 * 60 * 1000;
    } // namespace

    void SocketStateMap::GarbageCollectLocked(const uint64_t nowMs)
    {
        if (nowMs - lastGcTickMs_ < kGcEveryMs) return;
        lastGcTickMs_ = nowMs;
        for (auto it = map_.begin(); it != map_.end();)
        {
            if (nowMs - it->second.createdTickMs > kEntryMaxAge) it = map_.erase(it);
            else ++it;
        }
    }

    void SocketStateMap::Add(const SocketHandle sock, const TransportProtocol transport, const uint64_t nowMs)
    {
        if (sock == kInvalidSocket) return;

        SocketInfo info;
        info.id.sock = sock;
        info.id.transport = transport;
        info.createdTickMs = nowMs;

        std::lock_guard lk(mu_);
        GarbageCollectLocked(nowMs);
        map_[sock] = info;
    }

    void SocketStateMap::Remove(const SocketHandle sock)
    {
        std::lock_guard lk(mu_);
        map_.erase(sock);
    }

    bool SocketStateMap::ClaimFirstSend(const SocketHandle sock, SocketInfo& out, uint64_t /*nowMs*/)
    {
        std::lock_guard lk(mu_);
        const auto it = map_.find(sock);
        if (it == map_.end() || it->second.firstSendDone) return false;
        out = it->second;
        it->second.firstSendDone = true;
        return true;
    }

    bool SocketStateMap::Lookup(const SocketHandle sock, SocketInfo& out) const
    {
        std::lock_guard lk(mu_);
        auto it = map_.find(sock);
        if (it == map_.end()) return false;
        out = it->second;
        return true;
    }

    void SocketStateMap::SetFakeHttpProxyPending(const SocketHandle sock)
    {
        std::lock_guard lk(mu_);
        if (const auto it = map_.find(sock); it != map_.end()) it->second.fakeHttpProxyPending = true;
    }

    bool SocketStateMap::TakeFakeHttpProxyPending(const SocketHandle sock)
    {
        std::lock_guard lk(mu_);
        const auto it = map_.find(sock);
        if (it == map_.end() || !it->second.fakeHttpProxyPending) return false;
        it->second.fakeHttpProxyPending = false;
        return true;
    }

    void SocketStateMap::TouchFakeSent(const SocketHandle sock, const uint64_t nowMs)
    {
        std::lock_guard lk(mu_);
        if (const auto it = map_.find(sock); it != map_.end()) it->second.lastFakeSentTickMs = nowMs;
    }

    bool SocketStateMap::ShouldResendFake(const SocketHandle sock, const uint64_t nowMs, const uint32_t intervalMs)
    {
        if (intervalMs == 0) return false;
        std::lock_guard lk(mu_);
        const auto it = map_.find(sock);
        if (it == map_.end()) return false;
        if (it->second.lastFakeSentTickMs == 0) return false;
        if (nowMs - it->second.lastFakeSentTickMs < intervalMs) return false;
        it->second.lastFakeSentTickMs = nowMs;
        return true;
    }
} // namespace dp::domain
