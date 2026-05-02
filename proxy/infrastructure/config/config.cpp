#include "infrastructure/config/config.h"

#include <windows.h>

#include <algorithm>
#include <cstdlib>
#include <regex>

namespace dp::infrastructure::config
{
    namespace
    {
        std::string ToLowerAscii(std::string s)
        {
            std::transform(s.begin(), s.end(), s.begin(),
                           [](const unsigned char c) { return static_cast<char>(std::tolower(c)); });
            return s;
        }

        std::wstring Utf8ToWide(const std::string_view s)
        {
            if (s.empty()) return {};
            const int n = MultiByteToWideChar(CP_UTF8, 0, s.data(), static_cast<int>(s.size()), nullptr, 0);
            std::wstring out(static_cast<size_t>(n), L'\0');
            MultiByteToWideChar(CP_UTF8, 0, s.data(), static_cast<int>(s.size()), out.data(), n);
            return out;
        }

        std::string TrimAscii(std::string_view s)
        {
            size_t a = 0, b = s.size();
            while (a < b && std::isspace(static_cast<unsigned char>(s[a]))) ++a;
            while (b > a && std::isspace(static_cast<unsigned char>(s[b - 1]))) --b;
            return std::string(s.substr(a, b - a));
        }

        std::string ReadIniA(const std::wstring& path, const wchar_t* section, const wchar_t* key,
                             const std::string& def)
        {
            wchar_t buf[1024]{};
            GetPrivateProfileStringW(section, key, L"", buf, 1024, path.c_str());
            if (buf[0] == 0) return def;
            const int n = WideCharToMultiByte(CP_UTF8, 0, buf, -1, nullptr, 0, nullptr, nullptr);
            if (n <= 1) return def;
            std::string out(static_cast<size_t>(n - 1), '\0');
            WideCharToMultiByte(CP_UTF8, 0, buf, -1, out.data(), n, nullptr, nullptr);
            return TrimAscii(out);
        }

        application::UdpMode ParseUdpMode(const std::string_view raw)
        {
            const std::string s = ToLowerAscii(TrimAscii(raw));
            if (s == "off") return application::UdpMode::Off;
            if (s == "legacy") return application::UdpMode::Legacy;
            if (s == "quic") return application::UdpMode::Quic;
            if (s == "file") return application::UdpMode::File;
            return application::UdpMode::Auto;
        }

        logging::Level ParseLogLevel(const std::string_view raw)
        {
            const std::string s = ToLowerAscii(TrimAscii(raw));
            if (s == "error") return logging::Level::Error;
            if (s == "info") return logging::Level::Info;
            if (s == "debug") return logging::Level::Debug;
            return logging::Level::Off;
        }

        std::wstring ResolvePath(const std::wstring& base, const std::string_view value)
        {
            if (value.empty()) return {};
            std::wstring w = Utf8ToWide(value);
            if (w.size() >= 2 && (w[1] == L':' || (w[0] == L'\\' && w[1] == L'\\'))) return w;
            return base + w;
        }
    } // namespace

    bool ParseProxyUrl(const std::string_view url, domain::ProxyEndpoint& out)
    {
        out = {};
        const std::string s = TrimAscii(url);
        if (s.empty()) return false;

        static const std::regex re(
            R"(^(?:([A-Za-z][A-Za-z0-9+.\-]*)://)?(?:([^:@/]+):([^@/]*)@)?([^:/?#]+):(\d{1,5})$)");
        std::smatch m;
        if (!std::regex_match(s, m, re)) return false;

        if (const std::string scheme = ToLowerAscii(m[1].str()); scheme.empty() || scheme == "http" || scheme == "https")
        {
            out.scheme = domain::ProxyScheme::Http;
        }
        else if (scheme == "socks5" || scheme == "socks5h" || scheme == "socks")
        {
            out.scheme = domain::ProxyScheme::Socks5;
        }
        else
        {
            return false;
        }

        out.user = m[2].str();
        out.pass = m[3].str();
        out.host = m[4].str();
        const int port = std::atoi(m[5].str().c_str());
        if (port <= 0 || port > 65535) return false;
        out.port = static_cast<uint16_t>(port);
        return true;
    }

    void IniConfigProvider::Load(const std::wstring& iniPath, const std::wstring& moduleDir)
    {
        proxy_ = {};
        udp_ = {};
        logLevel_ = logging::Level::Off;
        logFile_.clear();

        ParseProxyUrl(ReadIniA(iniPath, L"proxy", L"url", ""), proxy_);

        udp_.mode = ParseUdpMode(ReadIniA(iniPath, L"udp", L"mode", "auto"));
        udp_.packetFilePath = ResolvePath(
            moduleDir, ReadIniA(iniPath, L"udp", L"packet_file", "discord-proxy-packet.bin"));

        const int resend = std::atoi(ReadIniA(iniPath, L"udp", L"resend_interval_sec", "0").c_str());
        udp_.resendIntervalMs = resend < 0 ? 0u : static_cast<uint32_t>(resend) * 1000u;

        logLevel_ = ParseLogLevel(ReadIniA(iniPath, L"log", L"level", "off"));
        logFile_ = ResolvePath(moduleDir, ReadIniA(iniPath, L"log", L"file", ""));
    }
} // namespace dp::infrastructure::config
