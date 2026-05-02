#include "domain/proxy/proxy_endpoint.h"

namespace dp::domain
{
    namespace
    {
        std::wstring Utf8ToWide(const std::string& s)
        {
            return {s.begin(), s.end()};
        }
    } // namespace

    std::wstring ProxyEndpoint::ToChromeProxy() const
    {
        if (!IsSet()) return {};
        std::string s;
        s.append(IsHttp() ? "http" : "socks5");
        s.append("://").append(host).append(":").append(std::to_string(port));
        return Utf8ToWide(s);
    }

    std::wstring ProxyEndpoint::ToHttpEnv() const
    {
        if (!IsSet()) return {};
        std::string s = "http://";
        if (HasAuth())
        {
            s.append(user).append(":").append(pass).append("@");
        }
        s.append(host).append(":").append(std::to_string(port));
        return Utf8ToWide(s);
    }
} // namespace dp::domain
