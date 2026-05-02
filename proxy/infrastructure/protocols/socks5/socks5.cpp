#include "infrastructure/protocols/socks5/socks5.h"

#include <winsock2.h>
#include <ws2tcpip.h>

#include <cstdint>
#include <string>

#include "infrastructure/logging/log.h"

namespace dp::infrastructure::socks5
{
    namespace
    {
        bool LooksLikeHttpConnect(const char* buf, const int len)
        {
            return len >= 8 && std::memcmp(buf, "CONNECT ", 8) == 0;
        }

        bool ParseConnectTarget(const char* buf, const int len, std::string& host, uint16_t& port)
        {
            if (!LooksLikeHttpConnect(buf, len)) return false;

            int end = 8;
            while (end < len && buf[end] != ' ' && buf[end] != '\r' && buf[end] != '\n') ++end;

            const std::string token(buf + 8, buf + end);
            const auto colon = token.rfind(':');
            if (colon == std::string::npos) return false;
            host = token.substr(0, colon);
            const int p = std::atoi(token.c_str() + colon + 1);
            if (p <= 0 || p > 65535) return false;
            port = static_cast<uint16_t>(p);
            return !host.empty();
        }

        bool SendAll(const SOCKET s, const void* data, const int len)
        {
            auto* p = static_cast<const char*>(data);
            int sent = 0;
            while (sent < len)
            {
                const int n = send(s, p + sent, len - sent, 0);
                if (n <= 0) return false;
                sent += n;
            }
            return true;
        }

        bool RecvExact(const SOCKET socket, void* data, const int len, const int timeoutSec = 10)
        {
            auto* p = static_cast<char*>(data);
            int got = 0;
            while (got < len)
            {
                fd_set rfds;
                FD_ZERO(&rfds);
                FD_SET(socket, &rfds);
                timeval tv{timeoutSec, 0};
                if (const int sel = select(0, &rfds, nullptr, nullptr, &tv); sel <= 0) return false;
                const int n = recv(socket, p + got, len - got, 0);
                if (n <= 0) return false;
                got += n;
            }
            return true;
        }
    } // namespace

    bool TryConnectViaSocks5(const domain::SocketHandle sockHandle,
                             const char* buf, const int len,
                             const domain::ProxyEndpoint& proxy,
                             application::ILogger& log)
    {
        if (!proxy.IsSet() || !proxy.IsSocks5()) return false;

        std::string host;
        uint16_t port = 0;
        if (!ParseConnectTarget(buf, len, host, port)) return false;
        if (host.size() > 255)
        {
            log.Error(logging::Vformat("socks5: hostname too long: %zu", host.size()));
            return false;
        }

        const SOCKET socket = sockHandle;

        uint8_t greeting[4];
        int greetLen = 0;
        greeting[greetLen++] = 0x05;
        if (proxy.HasAuth())
        {
            greeting[greetLen++] = 0x02;
            greeting[greetLen++] = 0x00; // NOAUTH
            greeting[greetLen++] = 0x02; // USERPASS
        }
        else
        {
            greeting[greetLen++] = 0x01;
            greeting[greetLen++] = 0x00; // NOAUTH
        }
        if (!SendAll(socket, greeting, greetLen)) return false;

        uint8_t reply[2];
        if (!RecvExact(socket, reply, 2)) return false;
        if (reply[0] != 0x05) return false;

        if (reply[1] == 0x02 && proxy.HasAuth())
        {
            std::string sub;
            sub.push_back('\x01');
            if (proxy.user.size() > 255 || proxy.pass.size() > 255) return false;
            sub.push_back(static_cast<char>(proxy.user.size()));
            sub.append(proxy.user);
            sub.push_back(static_cast<char>(proxy.pass.size()));
            sub.append(proxy.pass);
            if (!SendAll(socket, sub.data(), static_cast<int>(sub.size()))) return false;

            uint8_t authReply[2];
            if (!RecvExact(socket, authReply, 2)) return false;
            if (authReply[0] != 0x01 || authReply[1] != 0x00)
            {
                log.Error(logging::Vformat("socks5: auth rejected (status=0x%02x)", authReply[1]));
                return false;
            }
        }
        else if (reply[1] != 0x00)
        {
            log.Error(logging::Vformat("socks5: server rejected methods (resp=0x%02x)", reply[1]));
            return false;
        }

        std::string req;
        req.append("\x05\x01\x00\x03", 4);
        req.push_back(static_cast<char>(host.size()));
        req.append(host);
        req.push_back(static_cast<char>((port >> 8) & 0xff));
        req.push_back(static_cast<char>(port & 0xff));
        if (!SendAll(socket, req.data(), static_cast<int>(req.size()))) return false;

        log.Info(logging::Vformat("socks5: CONNECT %s:%u sent", host.c_str(), port));
        return true;
    }

    bool TryReplaceSocks5ReplyWithHttp200(char* buf, const int recvedLen, const int bufCapacity, int& outLen)
    {
        if (recvedLen < 10) return false;
        auto* b = reinterpret_cast<unsigned char*>(buf);
        if (b[0] != 0x05 || b[1] != 0x00 || b[2] != 0x00) return false;

        static constexpr char kOk[] = "HTTP/1.1 200 Connection Established\r\n\r\n";
        constexpr int kOkLen = sizeof(kOk) - 1;
        if (kOkLen > bufCapacity) return false;

        std::memcpy(buf, kOk, kOkLen);
        outLen = kOkLen;
        return true;
    }
} // namespace dp::infrastructure::socks5
