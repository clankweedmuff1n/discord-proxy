#pragma once

#include <string>

#include "application/interfaces/i_logger.h"

namespace dp::infrastructure::logging
{
    enum class Level
    {
        Off = 0,
        Error = 1,
        Info = 2,
        Debug = 3,
    };

    class FileLogger : public application::ILogger
    {
    public:
        void Reset(Level level, const std::wstring& filePath);
        ~FileLogger() override;

        void Error(std::string_view msg) override;
        void Info(std::string_view msg) override;
        void Debug(std::string_view msg) override;

    private:
        void WriteLine(Level lvl, std::string_view msg) const;

        Level level_ = Level::Off;
        void* file_ = nullptr;
    };

    std::string Vformat(const char* fmt, ...);
} // namespace dp::infrastructure::logging
