#include "infrastructure/logging/log.h"

#include <windows.h>

#include <cstdarg>
#include <cstdio>
#include <mutex>

namespace dp::infrastructure::logging
{
    namespace
    {
        std::mutex g_mu;

        const char* LevelTag(const Level l)
        {
            switch (l)
            {
            case Level::Error: return "ERR";
            case Level::Info: return "INF";
            case Level::Debug: return "DBG";
            default: return "";
            }
        }
    } // namespace

    void FileLogger::Reset(const Level level, const std::wstring& filePath)
    {
        std::lock_guard lk(g_mu);
        level_ = level;
        if (file_)
        {
            CloseHandle(file_);
            file_ = nullptr;
        }
        if (level != Level::Off && !filePath.empty())
        {
            const HANDLE handle = CreateFileW(filePath.c_str(), FILE_APPEND_DATA, FILE_SHARE_READ,
                                   nullptr, OPEN_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
            if (handle != INVALID_HANDLE_VALUE) file_ = handle;
        }
    }

    FileLogger::~FileLogger()
    {
        if (file_) CloseHandle(file_);
    }

    void FileLogger::WriteLine(const Level lvl, const std::string_view msg) const
    {
        if (lvl > level_ || level_ == Level::Off) return;

        SYSTEMTIME st;
        GetLocalTime(&st);
        char header[64];
        int hn = std::snprintf(header, sizeof(header),
                               "[%02u:%02u:%02u.%03u][%s] ",
                               st.wHour, st.wMinute, st.wSecond, st.wMilliseconds,
                               LevelTag(lvl));
        if (hn < 0) hn = 0;

        std::lock_guard lk(g_mu);
        if (file_)
        {
            DWORD w = 0;
            SetFilePointer(file_, 0, nullptr, FILE_END);
            WriteFile(file_, header, static_cast<DWORD>(hn), &w, nullptr);
            WriteFile(file_, msg.data(), static_cast<DWORD>(msg.size()), &w, nullptr);
            constexpr char nl = '\n';
            WriteFile(file_, &nl, 1, &w, nullptr);
        }
        OutputDebugStringA(header);
        OutputDebugStringA(std::string(msg).c_str());
        OutputDebugStringA("\n");
    }

    void FileLogger::Error(const std::string_view msg) { WriteLine(Level::Error, msg); }
    void FileLogger::Info(const std::string_view msg) { WriteLine(Level::Info, msg); }
    void FileLogger::Debug(const std::string_view msg) { WriteLine(Level::Debug, msg); }

    std::string Vformat(const char* fmt, ...)
    {
        va_list ap;
        va_start(ap, fmt);
        va_list ap2;
        va_copy(ap2, ap);
        const int needed = std::vsnprintf(nullptr, 0, fmt, ap);
        va_end(ap);
        if (needed < 0)
        {
            va_end(ap2);
            return {};
        }
        std::string out(static_cast<size_t>(needed), '\0');
        std::vsnprintf(out.data(), out.size() + 1, fmt, ap2);
        va_end(ap2);
        return out;
    }
} // namespace dp::infrastructure::logging
