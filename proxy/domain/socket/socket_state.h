#pragma once

#include <cstdint>
#include <mutex>
#include <unordered_map>

#include "domain/proxy/connection_id.h"

namespace dp::domain
{
    struct SocketInfo
    {
        ConnectionId id;
        bool firstSendDone = false;
        bool fakeHttpProxyPending = false;
        uint64_t createdTickMs = 0;
        uint64_t lastFakeSentTickMs = 0;
    };

    class SocketStateMap
    {
    public:
        void Add(SocketHandle sock, TransportProtocol transport, uint64_t nowMs);
        void Remove(SocketHandle sock);

        bool ClaimFirstSend(SocketHandle sock, SocketInfo& out, uint64_t nowMs);

        bool Lookup(SocketHandle sock, SocketInfo& out) const;

        void SetFakeHttpProxyPending(SocketHandle sock);
        bool TakeFakeHttpProxyPending(SocketHandle sock);

        void TouchFakeSent(SocketHandle sock, uint64_t nowMs);
        bool ShouldResendFake(SocketHandle sock, uint64_t nowMs, uint32_t intervalMs);

    private:
        void GarbageCollectLocked(uint64_t nowMs);

        mutable std::mutex mu_;
        std::unordered_map<SocketHandle, SocketInfo> map_;
        uint64_t lastGcTickMs_ = 0;
    };
} // namespace dp::domain
