#pragma once

#include <memory>
#include <string>

#include "application/interfaces/i_config_provider.h"
#include "application/interfaces/i_hook_manager.h"
#include "application/interfaces/i_logger.h"
#include "application/proxy_service.h"
#include "application/udp_relay_service.h"
#include "infrastructure/config/config.h"
#include "infrastructure/logging/log.h"
#include "platform/hooks/hooks.h"

namespace dp::platform::entry
{
    class Bootstrap
    {
    public:
        bool Initialize(const std::wstring& moduleDir);
        void Shutdown();

        application::IConfigProvider& Config() { return config_; }
        application::ILogger& Log() { return log_; }
        [[nodiscard]] application::ProxyService& Proxy() const { return *proxy_; }
        [[nodiscard]] application::UdpRelayService& Udp() const { return *udp_; }

        [[nodiscard]] const std::wstring& ModuleDir() const { return moduleDir_; }
        [[nodiscard]] const std::wstring& CommandLineCache() const { return commandLineCache_; }
        [[nodiscard]] bool IsDiscordProcess() const { return isDiscordProcess_; }

    private:
        void BuildCommandLineCache();

        std::wstring moduleDir_;
        std::wstring commandLineCache_;
        bool isDiscordProcess_ = false;

        infrastructure::config::IniConfigProvider config_;
        infrastructure::logging::FileLogger log_;
        std::unique_ptr<application::ProxyService> proxy_;
        std::unique_ptr<application::UdpRelayService> udp_;
        std::unique_ptr<application::IHookManager> hooks_;
        hooks::HookContext hookCtx_;
    };

    Bootstrap& Root();
} // namespace dp::platform::entry
