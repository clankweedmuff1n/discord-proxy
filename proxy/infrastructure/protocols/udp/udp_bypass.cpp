#include "infrastructure/protocols/udp/udp_bypass.h"

#include <winsock2.h>
#include <windows.h>

#include <fstream>
#include <vector>

#include "infrastructure/logging/log.h"
#include "infrastructure/protocols/quic/quic_fake.h"

namespace dp::infrastructure::udp_bypass
{
    namespace
    {
        bool FileExists(const std::wstring& path)
        {
            if (path.empty()) return false;
            const DWORD a = GetFileAttributesW(path.c_str());
            return a != INVALID_FILE_ATTRIBUTES && !(a & FILE_ATTRIBUTE_DIRECTORY);
        }

        std::vector<uint8_t> ReadAllBytes(const std::wstring& path)
        {
            std::ifstream f(path, std::ios::binary);
            if (!f) return {};
            f.seekg(0, std::ios::end);
            auto sz = f.tellg();
            if (sz <= 0) return {};
            f.seekg(0, std::ios::beg);
            std::vector<uint8_t> out(sz);
            f.read(reinterpret_cast<char*>(out.data()), sz);
            if (!f) out.clear();
            return out;
        }

        bool SendBytes(const SOCKET socket, const sockaddr* to, const int toLen, const uint8_t* data, const int len,
                       application::ILogger& log)
        {
            if (const int n = sendto(socket, reinterpret_cast<const char*>(data), len, 0, to, toLen); n != len)
            {
                log.Error(logging::Vformat("udp_bypass: sendto failed (n=%d, err=%d)", n, WSAGetLastError()));
                return false;
            }
            return true;
        }

        bool SendLegacyGarbage(const SOCKET socket, const sockaddr* to, const int toLen, application::ILogger& log)
        {
            uint8_t b = 0;
            if (!SendBytes(socket, to, toLen, &b, 1, log)) return false;
            b = 1;
            if (!SendBytes(socket, to, toLen, &b, 1, log)) return false;
            Sleep(50);
            return true;
        }

        bool SendFromFile(const SOCKET socket, const sockaddr* to, const int toLen, const std::wstring& path,
                          application::ILogger& log)
        {
            const auto bytes = ReadAllBytes(path);
            if (bytes.empty()) return false;
            return SendBytes(socket, to, toLen, bytes.data(), static_cast<int>(bytes.size()), log);
        }

        bool SendFakeQuic(const SOCKET socket, const sockaddr* to, const int toLen, application::ILogger& log)
        {
            const auto pkt = quic::BuildFakeInitial();
            if (pkt.empty()) return false;
            return SendBytes(socket, to, toLen, pkt.data(), static_cast<int>(pkt.size()), log);
        }
    } // namespace

    bool SendFakePayload(const domain::SocketHandle sock,
                         const sockaddr* to, const int toLen,
                         const application::UdpSettings& udp,
                         application::ILogger& log)
    {
        if (udp.mode == application::UdpMode::Off) return false;

        application::UdpMode mode = udp.mode;
        if (mode == application::UdpMode::Auto)
        {
            mode = FileExists(udp.packetFilePath)
                       ? application::UdpMode::File
                       : application::UdpMode::Quic;
        }

        const auto socket = static_cast<SOCKET>(sock);
        switch (mode)
        {
        case application::UdpMode::Legacy:
            return SendLegacyGarbage(socket, to, toLen, log);
        case application::UdpMode::File:
            if (FileExists(udp.packetFilePath))
            {
                return SendFromFile(socket, to, toLen, udp.packetFilePath, log);
            }
            log.Info(logging::Vformat("udp_bypass: file mode but %ls missing, falling back to QUIC",
                                      udp.packetFilePath.c_str()));
            return SendFakeQuic(socket, to, toLen, log);
        case application::UdpMode::Quic:
            return SendFakeQuic(socket, to, toLen, log);
        default:
            return false;
        }
    }
} // namespace dp::infrastructure::udp_bypass
