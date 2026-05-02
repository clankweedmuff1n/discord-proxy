#pragma once

#include <string>
#include <vector>

namespace dp::targets::discord
{
    bool IsDiscordExecutable(const std::wstring& filename);
    bool DirHasDiscordExecutable(const std::wstring& dir);

    std::vector<std::wstring> FindSiblingAppDirs(const std::wstring& moduleDir);

    void ReplicateToSiblings(const std::wstring& moduleDir);
} // namespace dp::targets::discord
