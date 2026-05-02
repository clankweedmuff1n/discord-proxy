#pragma once

#include <memory>

#include "application/interfaces/i_config_provider.h"
#include "application/interfaces/i_hook_manager.h"
#include "application/interfaces/i_logger.h"
#include "application/proxy_service.h"
#include "application/udp_relay_service.h"

namespace dp::platform::hooks
{
    class WinsockHookManager : public application::IHookManager
    {
    public:
        WinsockHookManager(application::IConfigProvider& cfg,
                           application::ILogger& log,
                           application::ProxyService& proxy,
                           application::UdpRelayService& udp);

        bool Install() override;
        void Uninstall() override;
    };

    struct HookContext
    {
        application::IConfigProvider* cfg = nullptr;
        application::ILogger* log = nullptr;
        application::ProxyService* proxy = nullptr;
        application::UdpRelayService* udp = nullptr;

        std::wstring moduleDir;
        std::wstring commandLineCache;
        bool isDiscordProcess = false;
    };

    void SetContext(HookContext* ctx);
    HookContext* GetContext();
} // namespace dp::platform::hooks
