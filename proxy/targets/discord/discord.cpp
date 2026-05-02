#include "targets/discord/discord.h"

#include <algorithm>
#include <windows.h>
#include <array>

#include "infrastructure/logging/log.h"

namespace dp::targets::discord
{
    namespace
    {
        constexpr std::array<const wchar_t*, 3> kDiscordExeNames = {
            L"Discord.exe",
            L"DiscordPTB.exe",
            L"DiscordCanary.exe",
        };

        constexpr std::array<const wchar_t*, 3> kReplicatedFiles = {
            L"version.dll",
            L"discord-proxy.ini",
            L"discord-proxy-packet.bin", // optional
        };

        bool IEquals(const std::wstring& a, const std::wstring& b)
        {
            return a.size() == b.size() && _wcsicmp(a.c_str(), b.c_str()) == 0;
        }

        std::wstring TrimTrailingSlash(const std::wstring& s)
        {
            if (!s.empty() && (s.back() == L'\\' || s.back() == L'/')) return s.substr(0, s.size() - 1);
            return s;
        }

        std::wstring WithSlash(std::wstring s)
        {
            if (!s.empty() && s.back() != L'\\' && s.back() != L'/') s.push_back(L'\\');
            return s;
        }
    } // namespace

    bool IsDiscordExecutable(const std::wstring& filename)
    {
        for (auto* name : kDiscordExeNames)
        {
            if (IEquals(filename, name)) return true;
        }
        return false;
    }

    bool DirHasDiscordExecutable(const std::wstring& dir)
    {
        const std::wstring base = WithSlash(dir);
        for (auto* name : kDiscordExeNames)
        {
            if (GetFileAttributesW((base + name).c_str()) != INVALID_FILE_ATTRIBUTES) return true;
        }
        return false;
    }

    std::vector<std::wstring> FindSiblingAppDirs(const std::wstring& moduleDir)
    {
        std::vector<std::wstring> result;

        const std::wstring trimmed = TrimTrailingSlash(moduleDir);
        const size_t slash = trimmed.find_last_of(L"\\/");
        if (slash == std::wstring::npos) return result;
        const std::wstring parent = trimmed.substr(0, slash);

        const std::wstring search = parent + L"\\app-*";
        WIN32_FIND_DATAW fd{};
        const HANDLE h = FindFirstFileW(search.c_str(), &fd);
        if (h == INVALID_HANDLE_VALUE) return result;
        do
        {
            if (!(fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY)) continue;
            std::wstring name = fd.cFileName;
            if (name == L"." || name == L"..") continue;
            if (std::wstring full = parent + L"\\" + name + L"\\"; DirHasDiscordExecutable(full)) result.push_back(full);
        }
        while (FindNextFileW(h, &fd));
        FindClose(h);
        return result;
    }

    void ReplicateToSiblings(const std::wstring& moduleDir)
    {
        const std::wstring src = WithSlash(moduleDir);
        const auto siblings = FindSiblingAppDirs(moduleDir);

        for (const auto& dst : siblings)
        {
            std::wstring dstDll = dst + L"version.dll";
            if (GetFileAttributesW(dstDll.c_str()) != INVALID_FILE_ATTRIBUTES) continue;

            for (auto* file : kReplicatedFiles)
            {
                std::wstring s = src + file;
                if (GetFileAttributesW(s.c_str()) == INVALID_FILE_ATTRIBUTES) continue;
                std::wstring d = dst + file;
                CopyFileW(s.c_str(), d.c_str(), FALSE);
            }
        }
    }
} // namespace dp::targets::discord
