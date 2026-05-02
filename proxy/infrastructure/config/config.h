#pragma once

#include <string>

#include "application/interfaces/i_config_provider.h"
#include "infrastructure/logging/log.h"

namespace dp::infrastructure::config
{
    class IniConfigProvider : public application::IConfigProvider
    {
    public:
        void Load(const std::wstring& iniPath, const std::wstring& moduleDir);

        [[nodiscard]] const domain::ProxyEndpoint& Proxy() const override { return proxy_; }
        [[nodiscard]] const application::UdpSettings& Udp() const override { return udp_; }

        [[nodiscard]] logging::Level LogLevel() const noexcept { return logLevel_; }
        [[nodiscard]] const std::wstring& LogFile() const noexcept { return logFile_; }

    private:
        domain::ProxyEndpoint proxy_;
        application::UdpSettings udp_;
        logging::Level logLevel_ = logging::Level::Off;
        std::wstring logFile_;
    };

    bool ParseProxyUrl(std::string_view url, domain::ProxyEndpoint& out);
} // namespace dp::infrastructure::config
