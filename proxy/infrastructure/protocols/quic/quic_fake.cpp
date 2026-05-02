#include "infrastructure/protocols/quic/quic_fake.h"

#include <windows.h>
#include <bcrypt.h>

#pragma comment(lib, "bcrypt.lib")

namespace dp::infrastructure::quic
{
    namespace
    {
        constexpr size_t kPacketSize = 1200;
        constexpr uint8_t kQuicVersion[4] = {0x00, 0x00, 0x00, 0x01};

        void FillRandom(uint8_t* data, const size_t len)
        {
            if (BCryptGenRandom(nullptr, data, static_cast<ULONG>(len),
                                BCRYPT_USE_SYSTEM_PREFERRED_RNG) != 0)
            {
                for (size_t i = 0; i < len; ++i) data[i] = static_cast<uint8_t>(GetTickCount() ^ i);
            }
        }

        size_t WriteVarint(uint8_t* p, const uint64_t value)
        {
            if (value < 0x40ULL)
            {
                p[0] = static_cast<uint8_t>(value);
                return 1;
            }
            if (value < 0x4000ULL)
            {
                p[0] = static_cast<uint8_t>(0x40 | (value >> 8));
                p[1] = static_cast<uint8_t>(value & 0xff);
                return 2;
            }
            if (value < 0x40000000ULL)
            {
                p[0] = static_cast<uint8_t>(0x80 | (value >> 24));
                p[1] = static_cast<uint8_t>((value >> 16) & 0xff);
                p[2] = static_cast<uint8_t>((value >> 8) & 0xff);
                p[3] = static_cast<uint8_t>(value & 0xff);
                return 4;
            }
            p[0] = static_cast<uint8_t>(0xC0 | (value >> 56));
            for (int i = 1; i < 8; ++i) p[i] = static_cast<uint8_t>(value >> ((7 - i) * 8));
            return 8;
        }
    } // namespace

    std::vector<uint8_t> BuildFakeInitial()
    {
        std::vector<uint8_t> pkt(kPacketSize, 0);
        size_t off = 0;

        pkt[off++] = 0xC3;

        std::memcpy(pkt.data() + off, kQuicVersion, 4);
        off += 4;

        pkt[off++] = 0x08; // DCID len
        FillRandom(pkt.data() + off, 8);
        off += 8;

        pkt[off++] = 0x08; // SCID len
        FillRandom(pkt.data() + off, 8);
        off += 8;

        off += WriteVarint(pkt.data() + off, 0); // token length

        const size_t lengthFieldOffset = off;
        off += 2;

        pkt[off++] = 0x00;
        pkt[off++] = 0x00;
        pkt[off++] = 0x00;
        pkt[off++] = 0x00;

        const size_t payloadLen = kPacketSize - off;
        FillRandom(pkt.data() + off, payloadLen);
        off += payloadLen;

        uint64_t coveredLen = 4 + payloadLen;
        if (coveredLen > 0x3FFFULL) coveredLen = 0x3FFFULL;
        pkt[lengthFieldOffset] = static_cast<uint8_t>(0x40 | (coveredLen >> 8));
        pkt[lengthFieldOffset + 1] = static_cast<uint8_t>(coveredLen & 0xff);

        pkt.resize(kPacketSize);
        return pkt;
    }
} // namespace dp::infrastructure::quic
