#pragma once

#include <cstdint>
#include <string>
#include <vector>

namespace dpi
{
    enum class PacketPreset
    {
        Builtin = 0,
        GoogleQuic, // quic_initial_www_google_com.bin
        DbankQuic, // quic_initial_dbankcloud_ru.bin
        Stun, // stun.bin
    };

    struct Settings
    {
        std::string proxyUrl;
        std::string udpMode = "auto";
        uint32_t resendIntervalSec = 0;
        PacketPreset packet = PacketPreset::Builtin;
        bool verboseLog = false;
    };

    struct InstallResult
    {
        int touched = 0;
        int failed = 0;
        std::wstring summary;
    };

    std::vector<std::wstring> DetectAppDirs();
    InstallResult Install(const Settings& s);
    InstallResult Uninstall();

    struct RunningProc
    {
        uint32_t pid;
        std::wstring name;
    };

    std::vector<RunningProc> FindRunningDiscord();

    bool ForceCloseDiscord();
} // namespace dpi
