#include "platform/entry/bootstrap.h"

#include <windows.h>

#include "targets/discord/discord.h"

namespace dp::platform::entry
{
    namespace
    {
        Bootstrap g_root;

        std::wstring GetExePath()
        {
            wchar_t buf[MAX_PATH];
            const DWORD name = GetModuleFileNameW(nullptr, buf, MAX_PATH);
            if (name == 0 || name >= MAX_PATH) return {};
            return std::wstring(buf, name);
        }

        std::wstring BaseName(const std::wstring& p)
        {
            const auto slash = p.find_last_of(L"\\/");
            return slash == std::wstring::npos ? p : p.substr(slash + 1);
        }
    } // namespace

    Bootstrap& Root() { return g_root; }

    void Bootstrap::BuildCommandLineCache()
    {
        const LPWSTR cmdLine = GetCommandLineW();
        if (!cmdLine) return;
        commandLineCache_ = cmdLine;
        if (config_.Proxy().IsSet() && isDiscordProcess_)
        {
            commandLineCache_.append(L" --proxy-server=");
            commandLineCache_.append(config_.Proxy().ToChromeProxy());
            commandLineCache_.append(L" --disable-quic");
        }
    }

    bool Bootstrap::Initialize(const std::wstring& moduleDir)
    {
        moduleDir_ = moduleDir;
        const std::wstring exeBase = BaseName(GetExePath());
        isDiscordProcess_ = targets::discord::IsDiscordExecutable(exeBase);

        config_.Load(moduleDir_ + L"discord-proxy.ini", moduleDir_);
        log_.Reset(config_.LogLevel(), config_.LogFile());

        log_.Info(infrastructure::logging::Vformat(
            "discord-proxy loaded into %ls (proxy=%s, udp=%d)",
            exeBase.c_str(),
            config_.Proxy().IsSet() ? "yes" : "no",
            static_cast<int>(config_.Udp().mode)));

        BuildCommandLineCache();

        proxy_ = std::make_unique<application::ProxyService>(config_, log_);
        udp_ = std::make_unique<application::UdpRelayService>(config_, log_, *proxy_);

        hookCtx_.cfg = &config_;
        hookCtx_.log = &log_;
        hookCtx_.proxy = proxy_.get();
        hookCtx_.udp = udp_.get();
        hookCtx_.moduleDir = moduleDir_;
        hookCtx_.commandLineCache = commandLineCache_;
        hookCtx_.isDiscordProcess = isDiscordProcess_;
        hooks::SetContext(&hookCtx_);

        hooks_ = std::make_unique<hooks::WinsockHookManager>(config_, log_, *proxy_, *udp_);
        if (!hooks_->Install())
        {
            log_.Error("failed to install hooks");
            return false;
        }
        return true;
    }

    void Bootstrap::Shutdown()
    {
        if (hooks_)
        {
            hooks_->Uninstall();
            hooks_.reset();
        }
        hooks::SetContext(nullptr);
        udp_.reset();
        proxy_.reset();
    }
} // namespace dp::platform::entry
