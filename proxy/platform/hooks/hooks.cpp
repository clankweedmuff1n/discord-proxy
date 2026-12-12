#include "platform/hooks/hooks.h"

#include <winsock2.h>
#include <ws2tcpip.h>
#include <windows.h>

#include <MinHook.h>

#include <string>

#include "infrastructure/logging/log.h"
#include "platform/hooks/internet_settings.h"
#include "targets/discord/discord.h"

namespace dp::platform::hooks
{
    namespace
    {
        HookContext* g_ctx = nullptr;

        using SocketFn = SOCKET (WSAAPI*)(int, int, int);
        using WSASocketWFn = SOCKET (WSAAPI*)(int, int, int, LPWSAPROTOCOL_INFOW, GROUP, DWORD);
        using WSASocketAFn = SOCKET (WSAAPI*)(int, int, int, LPWSAPROTOCOL_INFOA, GROUP, DWORD);
        using WSASendFn = int (WSAAPI*)(SOCKET, LPWSABUF, DWORD, LPDWORD, DWORD,
                                        LPWSAOVERLAPPED, LPWSAOVERLAPPED_COMPLETION_ROUTINE);
        using WSASendToFn = int (WSAAPI*)(SOCKET, LPWSABUF, DWORD, LPDWORD, DWORD,
                                          const sockaddr*, int,
                                          LPWSAOVERLAPPED, LPWSAOVERLAPPED_COMPLETION_ROUTINE);
        using SendFn = int (WSAAPI*)(SOCKET, const char*, int, int);
        using RecvFn = int (WSAAPI*)(SOCKET, char*, int, int);
        using CloseSocketFn = int (WSAAPI*)(SOCKET);
        using CreateProcessWFn = BOOL (WINAPI*)(LPCWSTR, LPWSTR, LPSECURITY_ATTRIBUTES,
                                                LPSECURITY_ATTRIBUTES, BOOL, DWORD, LPVOID,
                                                LPCWSTR, LPSTARTUPINFOW, LPPROCESS_INFORMATION);
        using GetEnvVarWFn = DWORD (WINAPI*)(LPCWSTR, LPWSTR, DWORD);
        using GetCommandLineWFn = LPWSTR (WINAPI*)();
        using RegQueryValueExWFn = LSTATUS (WINAPI*)(HKEY, LPCWSTR, LPDWORD, LPDWORD, LPBYTE, LPDWORD);
        using RegGetValueWFn = LSTATUS (WINAPI*)(HKEY, LPCWSTR, LPCWSTR, DWORD, LPDWORD, PVOID, LPDWORD);

        SocketFn orig_socket = nullptr;
        WSASocketWFn orig_WSASocketW = nullptr;
        WSASocketAFn orig_WSASocketA = nullptr;
        WSASendFn orig_WSASend = nullptr;
        WSASendToFn orig_WSASendTo = nullptr;
        SendFn orig_send = nullptr;
        RecvFn orig_recv = nullptr;
        CloseSocketFn orig_closesocket = nullptr;
        CreateProcessWFn orig_CreateProcessW = nullptr;
        GetEnvVarWFn orig_GetEnvVarW = nullptr;
        GetCommandLineWFn orig_GetCommandLineW = nullptr;
        RegQueryValueExWFn orig_RegQueryValueExW = nullptr;
        RegGetValueWFn orig_RegGetValueW = nullptr;

        domain::TransportProtocol Classify(const int type, const int proto)
        {
            if (type == SOCK_STREAM && (proto == IPPROTO_TCP || proto == 0)) return domain::TransportProtocol::Tcp;
            if (type == SOCK_DGRAM && (proto == IPPROTO_UDP || proto == 0)) return domain::TransportProtocol::Udp;
            return domain::TransportProtocol::Unknown;
        }

        SOCKET WSAAPI Hook_socket(const int af, const int type, const int proto)
        {
            const SOCKET socket = orig_socket(af, type, proto);
            if (socket != INVALID_SOCKET && g_ctx)
            {
                g_ctx->proxy->RegisterSocket(socket, Classify(type, proto));
            }
            return socket;
        }

        SOCKET WSAAPI Hook_WSASocketW(const int af, const int type, const int proto, LPWSAPROTOCOL_INFOW info,
                                      const GROUP g, const DWORD flags)
        {
            const SOCKET socket = orig_WSASocketW(af, type, proto, info, g, flags);
            if (socket != INVALID_SOCKET && g_ctx)
            {
                g_ctx->proxy->RegisterSocket(socket, Classify(type, proto));
            }
            return socket;
        }

        SOCKET WSAAPI Hook_WSASocketA(const int af, const int type, const int proto, LPWSAPROTOCOL_INFOA info,
                                      const GROUP g, const DWORD flags)
        {
            const SOCKET socket = orig_WSASocketA(af, type, proto, info, g, flags);
            if (socket != INVALID_SOCKET && g_ctx)
            {
                g_ctx->proxy->RegisterSocket(socket, Classify(type, proto));
            }
            return socket;
        }

        int WSAAPI Hook_closesocket(const SOCKET scoket)
        {
            if (g_ctx) g_ctx->proxy->UnregisterSocket(scoket);
            return orig_closesocket(scoket);
        }

        int WSAAPI Hook_send(const SOCKET socket, const char* buf, const int len, const int flags)
        {
            if (g_ctx && g_ctx->proxy->OnFirstTcpSend(socket,
                                                      const_cast<char*>(buf), len))
            {
                return len;
            }
            return orig_send(socket, buf, len, flags);
        }

        int WSAAPI Hook_recv(const SOCKET socket, char* buf, const int len, const int flags)
        {
            const int n = orig_recv(socket, buf, len, flags);
            if (n > 0 && g_ctx)
            {
                if (int newLen = 0; g_ctx->proxy->MaskIncomingTcp(socket,
                                                                  buf, n, len, newLen))
                    return newLen;
            }
            return n;
        }

        int WSAAPI Hook_WSASend(const SOCKET socket, LPWSABUF buffers, DWORD count, LPDWORD sent,
                                DWORD flags, LPWSAOVERLAPPED ov,
                                LPWSAOVERLAPPED_COMPLETION_ROUTINE cr)
        {
            if (g_ctx && buffers && count == 1 && buffers[0].buf && buffers[0].len > 0)
            {
                if (g_ctx->proxy->OnFirstTcpSend(socket,
                                                 buffers[0].buf, static_cast<int>(buffers[0].len)))
                {
                    if (sent) *sent = buffers[0].len;
                    return 0;
                }
            }
            return orig_WSASend(socket, buffers, count, sent, flags, ov, cr);
        }

        int WSAAPI Hook_WSASendTo(const SOCKET socket, LPWSABUF buffers, DWORD count, LPDWORD sent,
                                  DWORD flags, const sockaddr* to, int toLen,
                                  LPWSAOVERLAPPED ov, LPWSAOVERLAPPED_COMPLETION_ROUTINE cr)
        {
            if (g_ctx && buffers && count > 0)
            {
                domain::SocketInfo info{};
                const bool firstSend = g_ctx->proxy->Sockets().ClaimFirstSend(
                    socket, info, GetTickCount64());
                if (firstSend && info.id.IsUdp())
                {
                    g_ctx->udp->OnFirstUdpSend(socket,
                                               to, toLen, static_cast<int>(buffers[0].len));
                }
                else if (info.id.IsUdp())
                {
                    g_ctx->udp->MaybeResend(socket, to, toLen);
                }
            }
            return orig_WSASendTo(socket, buffers, count, sent, flags, to, toLen, ov, cr);
        }

        void ReplicateOnDiscordLaunch(const LPCWSTR appName)
        {
            if (!appName || !g_ctx) return;
            const std::wstring name = appName;
            const size_t slash = name.find_last_of(L"\\/");
            const std::wstring basename = slash == std::wstring::npos ? name : name.substr(slash + 1);
            if (targets::discord::IsDiscordExecutable(basename) ||
                _wcsicmp(basename.c_str(), L"reg.exe") == 0)
            {
                targets::discord::ReplicateToSiblings(g_ctx->moduleDir);
            }
        }

        BOOL WINAPI Hook_CreateProcessW(LPCWSTR appName, LPWSTR cmdLine,
                                        LPSECURITY_ATTRIBUTES procAttr, LPSECURITY_ATTRIBUTES thrAttr,
                                        BOOL inherit, DWORD flags, LPVOID env, LPCWSTR cwd,
                                        LPSTARTUPINFOW startup, LPPROCESS_INFORMATION procInfo)
        {
            ReplicateOnDiscordLaunch(appName);
            return orig_CreateProcessW(appName, cmdLine, procAttr, thrAttr, inherit, flags, env, cwd,
                                       startup, procInfo);
        }

        DWORD WINAPI Hook_GetEnvVarW(LPCWSTR name, LPWSTR buffer, DWORD size)
        {
            if (g_ctx && g_ctx->cfg->Proxy().IsSet() && name)
            {
                const bool isHttpProxy = _wcsicmp(name, L"http_proxy") == 0;
                if (const bool isHttpsProxy = _wcsicmp(name, L"https_proxy") == 0; isHttpProxy || isHttpsProxy)
                {
                    const auto v = g_ctx->cfg->Proxy().ToHttpEnv();
                    if (const DWORD required = static_cast<DWORD>(v.size()) + 1; !buffer || size < required) return required;
                    std::wmemcpy(buffer, v.c_str(), v.size());
                    buffer[v.size()] = L'\0';
                    return static_cast<DWORD>(v.size());
                }
            }
            return orig_GetEnvVarW(name, buffer, size);
        }

        LPWSTR WINAPI Hook_GetCommandLineW()
        {
            if (g_ctx && !g_ctx->commandLineCache.empty())
            {
                return const_cast<LPWSTR>(g_ctx->commandLineCache.c_str());
            }
            return orig_GetCommandLineW();
        }

        LSTATUS WINAPI Hook_RegQueryValueExW(HKEY key, LPCWSTR valueName, LPDWORD reserved, LPDWORD type,
                                             LPBYTE data, LPDWORD size)
        {
            if (g_ctx && internet_settings::IsProxyValue(key, nullptr, valueName))
            {
                return internet_settings::QueryProxyValue(g_ctx->cfg->Proxy(), valueName, 0,
                                                          type, data, size);
            }
            return orig_RegQueryValueExW(key, valueName, reserved, type, data, size);
        }

        LSTATUS WINAPI Hook_RegGetValueW(HKEY key, LPCWSTR subKey, LPCWSTR valueName, DWORD flags,
                                         LPDWORD type, PVOID data, LPDWORD size)
        {
            if (g_ctx && internet_settings::IsProxyValue(key, subKey, valueName))
            {
                return internet_settings::QueryProxyValue(g_ctx->cfg->Proxy(), valueName,
                                                          flags & RRF_RT_ANY, type, data, size);
            }
            return orig_RegGetValueW(key, subKey, valueName, flags, type, data, size);
        }

        template <class Fn>
        bool InstallOne(application::ILogger& log, const wchar_t* mod, const char* fn, Fn det, Fn& orig)
        {
            const HMODULE module = GetModuleHandleW(mod);
            if (!module)
            {
                log.Error(infrastructure::logging::Vformat("hook: module not loaded: %ls", mod));
                return false;
            }
            const auto target = reinterpret_cast<void*>(GetProcAddress(module, fn));
            if (!target)
            {
                log.Error(infrastructure::logging::Vformat("hook: %s not found in %ls", fn, mod));
                return false;
            }
            void* trampoline = nullptr;
            if (MH_CreateHook(target, reinterpret_cast<void*>(det), &trampoline) != MH_OK)
            {
                log.Error(infrastructure::logging::Vformat("hook: MH_CreateHook(%s) failed", fn));
                return false;
            }
            if (MH_EnableHook(target) != MH_OK)
            {
                log.Error(infrastructure::logging::Vformat("hook: MH_EnableHook(%s) failed", fn));
                return false;
            }
            orig = reinterpret_cast<Fn>(trampoline);
            log.Debug(infrastructure::logging::Vformat("hook installed: %s", fn));
            return true;
        }
    } // namespace

    void SetContext(HookContext* ctx) { g_ctx = ctx; }
    HookContext* GetContext() { return g_ctx; }

    WinsockHookManager::WinsockHookManager(application::IConfigProvider&,
                                           application::ILogger&,
                                           application::ProxyService&,
                                           application::UdpRelayService&)
    {
    }

    bool WinsockHookManager::Install()
    {
        if (!g_ctx) return false;
        auto& log = *g_ctx->log;

        if (MH_Initialize() != MH_OK)
        {
            log.Error("MinHook init failed");
            return false;
        }

        InstallOne(log, L"ws2_32.dll", "socket", Hook_socket, orig_socket);
        InstallOne(log, L"ws2_32.dll", "WSASocketW", Hook_WSASocketW, orig_WSASocketW);
        InstallOne(log, L"ws2_32.dll", "WSASocketA", Hook_WSASocketA, orig_WSASocketA);
        InstallOne(log, L"ws2_32.dll", "WSASend", Hook_WSASend, orig_WSASend);
        InstallOne(log, L"ws2_32.dll", "WSASendTo", Hook_WSASendTo, orig_WSASendTo);
        InstallOne(log, L"ws2_32.dll", "send", Hook_send, orig_send);
        InstallOne(log, L"ws2_32.dll", "recv", Hook_recv, orig_recv);
        InstallOne(log, L"ws2_32.dll", "closesocket", Hook_closesocket, orig_closesocket);
        InstallOne(log, L"kernel32.dll", "CreateProcessW", Hook_CreateProcessW, orig_CreateProcessW);
        InstallOne(log, L"kernel32.dll", "GetEnvironmentVariableW", Hook_GetEnvVarW, orig_GetEnvVarW);
        InstallOne(log, L"kernel32.dll", "GetCommandLineW", Hook_GetCommandLineW, orig_GetCommandLineW);

        // Discord 1.0.9273+ updater takes its proxy only from Internet Settings in the registry.
        // Hook kernelbase, not advapi32: advapi32 only forwards there, and callers that import
        // the api-ms-win-core-registry set would skip an advapi32 hook.
        if (g_ctx->cfg->Proxy().IsSet())
        {
            InstallOne(log, L"kernelbase.dll", "RegQueryValueExW", Hook_RegQueryValueExW, orig_RegQueryValueExW);
            InstallOne(log, L"kernelbase.dll", "RegGetValueW", Hook_RegGetValueW, orig_RegGetValueW);
        }
        return true;
    }

    void WinsockHookManager::Uninstall()
    {
        MH_DisableHook(MH_ALL_HOOKS);
        MH_Uninitialize();
    }
} // namespace dp::platform::hooks
