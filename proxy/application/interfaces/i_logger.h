#pragma once

#include <string_view>

namespace dp::application
{
    class ILogger
    {
    public:
        virtual ~ILogger() = default;

        virtual void Error(std::string_view msg) = 0;
        virtual void Info(std::string_view msg) = 0;
        virtual void Debug(std::string_view msg) = 0;
    };
} // namespace dp::application
