#include "infrastructure/protocols/socks5/http_auth.h"

#include <windows.h>
#include <wincrypt.h>

#include <string>
#include <string_view>

namespace dp::infrastructure::http_auth
{
    namespace
    {
        std::string Base64(std::string_view input)
        {
            DWORD outLen = 0;
            if (!CryptBinaryToStringA(reinterpret_cast<const BYTE*>(input.data()),
                                      static_cast<DWORD>(input.size()),
                                      CRYPT_STRING_BASE64 | CRYPT_STRING_NOCRLF,
                                      nullptr, &outLen) ||
                outLen == 0)
                return {};
            std::string out(outLen, '\0');
            if (!CryptBinaryToStringA(reinterpret_cast<const BYTE*>(input.data()),
                                      static_cast<DWORD>(input.size()),
                                      CRYPT_STRING_BASE64 | CRYPT_STRING_NOCRLF,
                                      out.data(), &outLen))
                return {};
            out.resize(outLen);
            return out;
        }

        const char* MemFind(const char* hay, int hayLen, const char* needle, const int needleLen, const int from = 0)
        {
            if (from < 0 || needleLen <= 0 || hayLen < needleLen) return nullptr;
            const char* end = hay + hayLen - needleLen + 1;
            for (const char* p = hay + from; p < end; ++p)
            {
                if (std::memcmp(p, needle, static_cast<size_t>(needleLen)) == 0) return p;
            }
            return nullptr;
        }
    } // namespace

    bool InjectAuthorization(const char* buf, const int len, const domain::ProxyEndpoint& proxy)
    {
        if (!proxy.IsSet() || !proxy.IsHttp() || !proxy.HasAuth()) return false;
        if (!buf || len < 16) return false;

        if (MemFind(buf, len, "\r\nProxy-Authorization:", 22) != nullptr) return false;

        const char* uaStart = MemFind(buf, len, "User-Agent:", 11);
        if (!uaStart) return false;
        const char* uaEnd = MemFind(buf, len, "\r\n", 2, static_cast<int>(uaStart - buf));
        if (!uaEnd) return false;

        int uaLen = static_cast<int>(uaEnd - uaStart);

        std::string credentials = proxy.user;
        credentials.push_back(':');
        credentials.append(proxy.pass);
        std::string injected = "Proxy-Authorization: Basic " + Base64(credentials);

        int fillerLen = uaLen - static_cast<int>(injected.size());
        if (fillerLen < 6) return false;

        injected.append("\r\nX: ");
        injected.append(static_cast<size_t>(fillerLen - 5), 'X');
        if (static_cast<int>(injected.size()) != uaLen) return false;

        std::memcpy(const_cast<char*>(uaStart), injected.data(), static_cast<size_t>(uaLen));
        return true;
    }
} // namespace dp::infrastructure::http_auth
