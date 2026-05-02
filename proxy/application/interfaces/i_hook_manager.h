#pragma once

namespace dp::application
{
    class IHookManager
    {
    public:
        virtual ~IHookManager() = default;

        virtual bool Install() = 0;
        virtual void Uninstall() = 0;
    };
} // namespace dp::application
